/**
 * @file    sd_sdio.c
 * @brief   STM32F407 硬件 SDIO 4-bit + DMA2 驱动（寄存器级，无 HAL 依赖）
 * @details - 引脚：D0~D3=PC8~PC11，CLK=PC12，CMD=PD2，AF12，全部内部上拉
 *          - 时钟：SDIOCLK = PLL48CLK = 48 MHz；初始化 400 kHz，数据默认 24 MHz
 *            （SDIO_CK = 48 MHz / (CLKDIV + 2)，CLKDIV=118 -> 400 kHz，
 *              CLKDIV=0 -> 24 MHz 默认，CLKDIV=2 -> 12 MHz 回退）
 *          - 数据：DMA2 Stream3(CH4) 读、Stream6(CH4) 写，阻塞轮询完成标志
 *          - 仅支持 512 B 块，CMD17/18/24/25，多块用 CMD12 收尾
 */
#include "sd_sdio.h"
#include "delay.h"
#include <stddef.h>
#include <string.h>

/* ============================ 配置 ============================ */
#define SDIO_INIT_CLK_DIV       118U    /* 48 MHz / 120 = 400 kHz */
#ifndef SD_SDIO_CLK_DIV
#define SD_SDIO_CLK_DIV         0U      /* 0 -> 24 MHz 默认；2 -> 12 MHz 回退 */
#endif
#define SDIO_SDIOCLK_HZ         48000000U
#define SD_TIMEOUT_MS           1000U
#define SD_INIT_TIMEOUT_MS      2000U
#define SD_DMA_CHUNK_BLOCKS     256U    /* 128 KB，DMA NDTR=32768 (<=65535) */
#define SDIO_DATATIMEOUT        0x00FFFFFFU

#define SDIO_CMD_RESP_NONE      0U
#define SDIO_CMD_RESP_SHORT     1U
#define SDIO_CMD_RESP_LONG      3U

#define SDIO_CMD_ICR_FLAGS      (SDIO_ICR_CCRCFAILC | SDIO_ICR_CTIMEOUTC | \
                                 SDIO_ICR_CMDRENDC | SDIO_ICR_CMDSENTC)
#define SDIO_DATA_ICR_FLAGS     (SDIO_ICR_DCRCFAILC | SDIO_ICR_DTIMEOUTC | \
                                 SDIO_ICR_TXUNDERRC | SDIO_ICR_RXOVERRC | \
                                 SDIO_ICR_STBITERRC | SDIO_ICR_DATAENDC | \
                                 SDIO_ICR_DBCKENDC)
#define SDIO_DATA_ERR_FLAGS     (SDIO_STA_DCRCFAIL | SDIO_STA_DTIMEOUT | \
                                 SDIO_STA_TXUNDERR | SDIO_STA_RXOVERR | \
                                 SDIO_STA_STBITERR)
#define SDIO_R1_ERROR_MASK      0xFFF80008U

#define SDIO_DMA_STREAM_RX      LL_DMA_STREAM_3   /* SDIO_RX = DMA2 Stream3 CH4 */
#define SDIO_DMA_STREAM_TX      LL_DMA_STREAM_6   /* SDIO_TX = DMA2 Stream6 CH4 */

#define SDIO_DMA_FLAG_TC        (1UL << 5)
#define SDIO_DMA_FLAG_TE        (1UL << 3)
#define SDIO_DMA_FLAG_DME       (1UL << 2)

/* ============================ 状态 ============================ */
static sd_card_type_t s_type = SD_TYPE_MMC;
static uint32_t s_sector_count;
static uint32_t s_rca;
static uint8_t  s_is_sdhc;
static uint8_t  s_initialized;
static uint32_t s_bus_clk_hz;
static uint32_t s_bus_width;
static uint32_t s_resp[4];
static uint32_t s_bounce[128] __attribute__((aligned(16)));


/* ============================ 基础工具 ============================ */
static uint8_t sdio_r1_error(uint32_t r1)
{
    return ((r1 & SDIO_R1_ERROR_MASK) != 0U) ? 1U : 0U;
}

static void sdio_gpio_init(void)
{
    LL_GPIO_InitTypeDef init = {0};

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOD);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA2);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SDIO);

    LL_APB2_GRP1_ForceReset(LL_APB2_GRP1_PERIPH_SDIO);
    LL_APB2_GRP1_ReleaseReset(LL_APB2_GRP1_PERIPH_SDIO);

    /* PC8~PC11 = D0~D3，PC12 = CLK：AF12，推挽，内部上拉，高速 */
    init.Pin = LL_GPIO_PIN_8 | LL_GPIO_PIN_9 | LL_GPIO_PIN_10 |
               LL_GPIO_PIN_11 | LL_GPIO_PIN_12;
    init.Mode = LL_GPIO_MODE_ALTERNATE;
    init.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    init.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    init.Pull = LL_GPIO_PULL_UP;
    init.Alternate = LL_GPIO_AF_12;
    LL_GPIO_Init(GPIOC, &init);

    /* PD2 = CMD：AF12，推挽，内部上拉 */
    init.Pin = LL_GPIO_PIN_2;
    LL_GPIO_Init(GPIOD, &init);
}

static void sdio_clock_init(void)
{
    /* 先给 400 kHz 时钟并上电，提供 >74 个时钟让卡进入 idle */
    SDIO->POWER = SDIO_POWER_PWRCTRL;
    SDIO->CLKCR = (SDIO_INIT_CLK_DIV & 0xFFU) | SDIO_CLKCR_CLKEN;
    SDIO->ICR = SDIO_CMD_ICR_FLAGS | SDIO_DATA_ICR_FLAGS;
    Delay_ms(5);
}

static void sdio_bus_width4(void)
{
    SDIO->CLKCR = (SDIO->CLKCR &
                   ~(SDIO_CLKCR_WIDBUS_Msk | SDIO_CLKCR_CLKDIV_Msk)) |
                  SDIO_CLKCR_CLKEN |
                  ((uint32_t)SD_SDIO_CLK_DIV & SDIO_CLKCR_CLKDIV_Msk) |
                  (1UL << 11); /* WIDBUS = 01：4-bit */
    Delay_ms(1);
}

/* 读取 DAT0（PC8，AF 模式下 IDR 仍可读）电平，等待卡释放忙信号 */
static sd_status_t sdio_wait_dat0_high(uint32_t timeout_ms)
{
    uint32_t start = GetTick_ms();
    while ((GPIOC->IDR & LL_GPIO_PIN_8) == 0U) {
        if ((GetTick_ms() - start) >= timeout_ms) {
            return SD_ERR_TIMEOUT;
        }
    }
    return SD_OK;
}

/* ============================ 命令通路 ============================ */
static sd_status_t sdio_cmd(uint8_t idx, uint32_t arg, uint32_t resp,
                            uint8_t accept_crc_fail, uint32_t timeout_ms)
{
    uint32_t start;
    sd_status_t st = SD_ERR_TIMEOUT;

    SDIO->ICR = SDIO_CMD_ICR_FLAGS;
    SDIO->ARG = arg;
    /* F4 SDIO 的 CMD 寄存器没有独立 CRC 使能位：硬件固定校验响应 CRC。
     * R3(ACMD41) 无有效 CRC，硬件会置 CCRCFAIL，由 accept_crc_fail 放行。 */
    SDIO->CMD = ((uint32_t)idx & 0x3FU) | ((resp & 0x3U) << 6) | SDIO_CMD_CPSMEN;

    start = GetTick_ms();
    for (;;) {
        uint32_t sta = SDIO->STA;
        if ((sta & SDIO_STA_CMDACT) == 0U) {
            if ((sta & SDIO_STA_CTIMEOUT) != 0U) {
                st = SD_ERR_TIMEOUT;
                break;
            }
            if ((resp == SDIO_CMD_RESP_NONE) &&
                ((sta & SDIO_STA_CMDSENT) != 0U)) {
                st = SD_OK;
                break;
            }
            if ((sta & SDIO_STA_CMDREND) != 0U) {
                st = SD_OK;
                break;
            }
            if ((sta & SDIO_STA_CCRCFAIL) != 0U) {
                st = (accept_crc_fail != 0U) ? SD_OK : SD_ERR_CRC;
                break;
            }
        }
        if ((GetTick_ms() - start) >= timeout_ms) {
            st = SD_ERR_TIMEOUT;
            break;
        }
    }

    if ((st == SD_OK) && (resp != SDIO_CMD_RESP_NONE)) {
        s_resp[0] = SDIO->RESP1;
        if (resp == SDIO_CMD_RESP_LONG) {
            s_resp[1] = SDIO->RESP2;
            s_resp[2] = SDIO->RESP3;
            s_resp[3] = SDIO->RESP4;
        }
    }
    SDIO->ICR = SDIO_CMD_ICR_FLAGS;
    return st;
}

/* ============================ DMA ============================ */
static void sdio_dma_clear(uint32_t stream)
{
    if (stream == SDIO_DMA_STREAM_RX) {
        LL_DMA_ClearFlag_FE3(DMA2);
        LL_DMA_ClearFlag_DME3(DMA2);
        LL_DMA_ClearFlag_TE3(DMA2);
        LL_DMA_ClearFlag_HT3(DMA2);
        LL_DMA_ClearFlag_TC3(DMA2);
    } else {
        LL_DMA_ClearFlag_FE6(DMA2);
        LL_DMA_ClearFlag_DME6(DMA2);
        LL_DMA_ClearFlag_TE6(DMA2);
        LL_DMA_ClearFlag_HT6(DMA2);
        LL_DMA_ClearFlag_TC6(DMA2);
    }
}

static uint32_t sdio_dma_flags(uint32_t stream)
{
    if (stream == SDIO_DMA_STREAM_RX) {
        return (DMA2->LISR >> 22) & 0x3FU;   /* Stream3 在 LISR 的 bit22..27 */
    }
    return (DMA2->HISR >> 16) & 0x3FU;       /* Stream6 在 HISR 的 bit16..21 */
}

static void sdio_dma_config(uint32_t stream, uint32_t dir, uint32_t mem_addr,
                            uint32_t bytes)
{
    LL_DMA_DisableStream(DMA2, stream);
    while (LL_DMA_IsEnabledStream(DMA2, stream) != 0U) { }
    sdio_dma_clear(stream);

    LL_DMA_SetChannelSelection(DMA2, stream, LL_DMA_CHANNEL_4);
    LL_DMA_SetDataTransferDirection(DMA2, stream, dir);
    LL_DMA_SetMode(DMA2, stream, LL_DMA_MODE_PFCTRL);
    LL_DMA_SetPeriphIncMode(DMA2, stream, LL_DMA_PERIPH_NOINCREMENT);
    LL_DMA_SetMemoryIncMode(DMA2, stream, LL_DMA_MEMORY_INCREMENT);
    LL_DMA_SetPeriphSize(DMA2, stream, LL_DMA_PDATAALIGN_WORD);
    LL_DMA_SetMemorySize(DMA2, stream, LL_DMA_MDATAALIGN_WORD);
    LL_DMA_SetStreamPriorityLevel(DMA2, stream, LL_DMA_PRIORITY_VERYHIGH);
    LL_DMA_EnableFifoMode(DMA2, stream);
    LL_DMA_SetFIFOThreshold(DMA2, stream, LL_DMA_FIFOTHRESHOLD_FULL);
    LL_DMA_SetMemoryBurstxfer(DMA2, stream, LL_DMA_MBURST_INC4);
    LL_DMA_SetPeriphBurstxfer(DMA2, stream, LL_DMA_PBURST_INC4);

    if (dir == LL_DMA_DIRECTION_MEMORY_TO_PERIPH) {
        LL_DMA_ConfigAddresses(DMA2, stream, mem_addr,
                               (uint32_t)&SDIO->FIFO, dir);
    } else {
        LL_DMA_ConfigAddresses(DMA2, stream, (uint32_t)&SDIO->FIFO,
                               mem_addr, dir);
    }
    LL_DMA_SetDataLength(DMA2, stream, bytes / 4U);
}

/* ============================ 数据通路 ============================ */
/* mem_addr 必须 4 字节对齐，bytes 必须为 512 的整数倍 */
static sd_status_t sdio_transfer(uint8_t multi, uint8_t is_write,
                                 uint32_t mem_addr, uint32_t bytes,
                                 uint32_t cmd_arg, uint32_t timeout_ms)
{
    uint32_t stream = is_write ? SDIO_DMA_STREAM_TX : SDIO_DMA_STREAM_RX;
    uint32_t dir = is_write ? LL_DMA_DIRECTION_MEMORY_TO_PERIPH
                            : LL_DMA_DIRECTION_PERIPH_TO_MEMORY;
    uint8_t cmd_idx = is_write ? (multi ? 25U : 24U) : (multi ? 18U : 17U);
    /* DTDIR：0=控制器→卡（写），1=卡→控制器（读） */
    uint32_t dctrl = (is_write ? 0U : SDIO_DCTRL_DTDIR) |
                     SDIO_DCTRL_DMAEN |
                     (9UL << SDIO_DCTRL_DBLOCKSIZE_Pos);
    sd_status_t st;
    uint32_t start;
    uint32_t dma_flags;
    uint8_t dma_done = 0U;


    SDIO->ICR = SDIO_CMD_ICR_FLAGS | SDIO_DATA_ICR_FLAGS;
    SDIO->DCTRL = 0U;
    SDIO->DTIMER = SDIO_DATATIMEOUT;
    SDIO->DLEN = bytes;

    sdio_dma_config(stream, dir, mem_addr, bytes);

    if (is_write == 0U) {
        /* 读：DMA 与 DPSM(DTEN) 先就绪，再发命令等待卡发出数据起始位 */
        LL_DMA_EnableStream(DMA2, stream);
        SDIO->DCTRL = dctrl | SDIO_DCTRL_DTEN;
        st = sdio_cmd(cmd_idx, cmd_arg, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
        if ((st == SD_OK) && (sdio_r1_error(s_resp[0]) != 0U)) {
            st = SD_ERR_CMD;
        }
    } else {
        /* 写：DMA Stream 在命令阶段提前使能，保持 DPSM(DTEN) 关闭；
         * 命令响应成功后再一次性写入 DMAEN|DTEN。
         * 不能在使能 DMA 后立刻连写 DCTRL=DMAEN、DTEN：-Os 下 AHB(DMA) 与
         * APB(SDIO) 写序/生效延迟会让 DTEN 丢失并导致写超时（实测 Release）。 */
        LL_DMA_EnableStream(DMA2, stream);
        st = sdio_cmd(cmd_idx, cmd_arg, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
        if ((st == SD_OK) && (sdio_r1_error(s_resp[0]) != 0U)) {
            st = SD_ERR_CMD;
        }
        if (st == SD_OK) {
            SDIO->DCTRL = dctrl | SDIO_DCTRL_DTEN;
        }
    }

    if (st != SD_OK) {
        SDIO->DCTRL = 0U;
        LL_DMA_DisableStream(DMA2, stream);
        while (LL_DMA_IsEnabledStream(DMA2, stream) != 0U) { }
        sdio_dma_clear(stream);
        SDIO->ICR = SDIO_DATA_ICR_FLAGS;
        return st;
    }

    start = GetTick_ms();
    for (;;) {
        uint32_t sta = SDIO->STA;
        if ((sta & SDIO_DATA_ERR_FLAGS) != 0U) {
            st = SD_ERR_CMD;
            break;
        }
        dma_flags = sdio_dma_flags(stream);
        /* PFCTRL 模式下 SDIO 握手会置 FEIF；ST HAL 同样忽略该标志。
         * TE(传输错误)/DME(直接模式错误) 仍按致命错误处理。 */
        if ((dma_flags & (SDIO_DMA_FLAG_TE | SDIO_DMA_FLAG_DME)) != 0U) {
            st = SD_ERR_CMD;
            break;
        }
        if ((dma_flags & SDIO_DMA_FLAG_TC) != 0U) {
            dma_done = 1U;
        }
        /* 读：DMA TC + DATAEND（确保数据已写入内存，同 HAL 的 DMA TC 回调语义）
         * 写：DATAEND 即可（HAL 写 DMA 完成也以 SDIO DATAEND 为准） */
        if ((sta & SDIO_STA_DATAEND) != 0U) {
            if ((is_write != 0U) || (dma_done != 0U)) {
                st = SD_OK;
                break;
            }
        }
        if ((GetTick_ms() - start) >= timeout_ms) {
            st = SD_ERR_TIMEOUT;
            break;
        }
    }


    /* 停止 DMA 与 SDIO 数据通路 */
    SDIO->DCTRL &= ~SDIO_DCTRL_DTEN;
    LL_DMA_DisableStream(DMA2, stream);
    while (LL_DMA_IsEnabledStream(DMA2, stream) != 0U) { }
    sdio_dma_clear(stream);
    SDIO->ICR = SDIO_DATA_ICR_FLAGS;

    if (st != SD_OK) {
        return st;
    }

    if (multi != 0U) {
        st = sdio_cmd(12U, 0U, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
        if (st != SD_OK) {
            return st;
        }
        if (sdio_r1_error(s_resp[0]) != 0U) {
            return SD_ERR_CMD;
        }
    }

    if (is_write != 0U) {
        /* 写操作结束后卡会在 DAT0 拉低表示内部编程忙 */
        st = sdio_wait_dat0_high(SD_TIMEOUT_MS);
        if (st != SD_OK) {
            return st;
        }
    }
    return SD_OK;
}

/* ============================ 对外接口 ============================ */
void SD_SDIO_Init(void)
{
    sdio_gpio_init();
    s_initialized = 0U;
    s_bus_clk_hz = 0U;
    s_bus_width = 0U;
}

static void sdio_parse_csd(void)
{
    uint32_t r1 = s_resp[0];
    uint32_t r2 = s_resp[1];
    uint32_t r3 = s_resp[2];
    uint32_t csd_structure = (r1 >> 30) & 0x3U;

    if (csd_structure == 0U) {
        uint32_t read_bl_len = (r2 >> 16) & 0xFU;
        uint32_t c_size = ((r2 & 0x3FFU) << 2) | ((r3 >> 30) & 0x3U);
        uint32_t c_size_mult = (r3 >> 15) & 0x7U;
        uint64_t blocks = (uint64_t)(c_size + 1U) << (c_size_mult + 2U);
        uint64_t bytes = blocks << read_bl_len;
        s_sector_count = (uint32_t)(bytes / 512U);
    } else if (csd_structure == 1U) {
        uint32_t c_size = ((r2 & 0x3FU) << 16) | ((r3 >> 16) & 0xFFFFU);
        s_sector_count = (c_size + 1U) * 1024U;
    } else {
        s_sector_count = 0U;
    }
}

sd_status_t SD_Init(void)
{
    sd_status_t st;
    uint8_t is_v2 = 0U;
    uint32_t ocr = 0U;
    uint32_t start;

    s_initialized = 0U;
    s_type = SD_TYPE_MMC;
    s_sector_count = 0U;
    s_is_sdhc = 0U;
    s_bus_clk_hz = 0U;
    s_bus_width = 0U;

    sdio_gpio_init();
    sdio_clock_init();

    /* CMD0：无响应，保持 idle */
    st = sdio_cmd(0U, 0U, SDIO_CMD_RESP_NONE, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return SD_ERR_NOT_READY;
    }

    /* CMD8：v2 卡返回 R7；v1 卡会返回 illegal command（有响应） */
    st = sdio_cmd(8U, 0x1AAU, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
    if (st == SD_OK) {
        /* R7 不是 R1：低 12 位 = voltage accepted(4b) + check pattern(8b)，
         * 不能套用 R1 的 bit3(AKE_SEQ_ERROR) 错误掩码（0x1AA 的 bit3 为 1） */
        if ((s_resp[0] & 0xFFFU) == 0x1AAU) {
            is_v2 = 1U;
        } else {
            /* v1 卡对 CMD8 回 R1(illegal command) 或其它状态 */
            is_v2 = 0U;
        }
    } else if (st == SD_ERR_TIMEOUT) {
        /* 无响应：按 v1/MMC 继续尝试 ACMD41 */
        is_v2 = 0U;
    } else {
        return st;
    }
    SDIO->ICR = SDIO_CMD_ICR_FLAGS;

    /* ACMD41：等待卡完成上电 */
    start = GetTick_ms();
    for (;;) {
        st = sdio_cmd(55U, 0U, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
        if (st != SD_OK) {
            return st;
        }
        if (sdio_r1_error(s_resp[0]) != 0U) {
            return SD_ERR_CMD;
        }
        st = sdio_cmd(41U, is_v2 ? 0x40FF8000U : 0x00FF8000U,
                      SDIO_CMD_RESP_SHORT, 1U, SD_TIMEOUT_MS);
        if (st != SD_OK) {
            return st;
        }
        ocr = s_resp[0];
        if ((ocr & 0x80000000U) != 0U) {
            break;
        }
        if ((GetTick_ms() - start) >= SD_INIT_TIMEOUT_MS) {
            return SD_ERR_TIMEOUT;
        }
        Delay_ms(1);
    }
    s_is_sdhc = (is_v2 != 0U && (ocr & 0x40000000U) != 0U) ? 1U : 0U;
    s_type = is_v2 ? (s_is_sdhc ? SD_TYPE_V2HC : SD_TYPE_V2) : SD_TYPE_V1;

    /* CMD2：读取 CID */
    st = sdio_cmd(2U, 0U, SDIO_CMD_RESP_LONG, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }

    /* CMD3：获取 RCA */
    st = sdio_cmd(3U, 0U, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }
    s_rca = (s_resp[0] >> 16) & 0xFFFFU;
    if (s_rca == 0U || s_rca == 0xFFFFU) {
        return SD_ERR_RESPONSE;
    }

    /* CMD9：读取 CSD，解析容量 */
    st = sdio_cmd(9U, s_rca << 16, SDIO_CMD_RESP_LONG, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }
    sdio_parse_csd();

    /* CMD7：选中卡（RCA） */
    st = sdio_cmd(7U, s_rca << 16, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }
    if (sdio_r1_error(s_resp[0]) != 0U) {
        return SD_ERR_CMD;
    }
    st = sdio_wait_dat0_high(SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }

    /* CMD16：块长度 512 字节（SDSC 必需，SDHC 无副作用） */
    st = sdio_cmd(16U, 512U, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }
    if (sdio_r1_error(s_resp[0]) != 0U) {
        return SD_ERR_CMD;
    }

    /* ACMD6：切换 4-bit 总线 */
    st = sdio_cmd(55U, s_rca << 16, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }
    if (sdio_r1_error(s_resp[0]) != 0U) {
        return SD_ERR_CMD;
    }
    st = sdio_cmd(6U, 2U, SDIO_CMD_RESP_SHORT, 0U, SD_TIMEOUT_MS);
    if (st != SD_OK) {
        return st;
    }
    if (sdio_r1_error(s_resp[0]) != 0U) {
        return SD_ERR_CMD;
    }

    sdio_bus_width4();
    s_bus_clk_hz = SDIO_SDIOCLK_HZ / ((uint32_t)SD_SDIO_CLK_DIV + 2U);
    s_bus_width = 4U;
    s_initialized = 1U;
    return SD_OK;
}

sd_card_type_t SD_GetType(void)
{
    return s_type;
}

uint32_t SD_GetSectorCount(void)
{
    return s_sector_count;
}

uint32_t SD_GetClockHz(void)
{
    return s_bus_clk_hz;
}

uint32_t SD_GetBusWidth(void)
{
    return s_bus_width;
}

static sd_status_t sdio_xfer_checked(uint8_t is_write, uint8_t *buf,
                                     uint32_t sector, uint32_t count)
{
    uint32_t addr;
    uint32_t remaining = count;
    uint32_t total = SD_GetSectorCount();

    if (!s_initialized) {
        return SD_ERR_NOT_READY;
    }
    if (buf == NULL || count == 0U) {
        return SD_ERR_PARAM;
    }
    /* 多块范围校验用减法避免 sector + count 无符号溢出 */
    if (sector >= total || count > total - sector) {
        return SD_ERR_PARAM;
    }
    addr = s_is_sdhc ? sector : (sector * 512U);

    /* DMA FIFO+INCR4 要求 16 字节对齐缓冲；未对齐时走 bounce 逐扇区搬运 */
    if (((uintptr_t)buf & 0xFU) != 0U) {
        while (remaining > 0U) {
            sd_status_t st;
            if (is_write != 0U) {
                memcpy(s_bounce, buf, 512U);
                st = sdio_transfer(0U, 1U, (uint32_t)s_bounce, 512U, addr, SD_TIMEOUT_MS);
            } else {
                st = sdio_transfer(0U, 0U, (uint32_t)s_bounce, 512U, addr, SD_TIMEOUT_MS);
                if (st == SD_OK) {
                    memcpy(buf, s_bounce, 512U);
                }
            }
            if (st != SD_OK) {
                return st;
            }
            buf += 512U;
            addr += s_is_sdhc ? 1U : 512U;
            remaining--;
        }
        return SD_OK;
    }

    while (remaining > 0U) {
        uint32_t chunk = (remaining > SD_DMA_CHUNK_BLOCKS) ? SD_DMA_CHUNK_BLOCKS : remaining;
        uint32_t bytes = chunk * 512U;
        uint8_t multi = (chunk > 1U) ? 1U : 0U;
        sd_status_t st = sdio_transfer(multi, is_write, (uint32_t)buf, bytes,
                                       addr, SD_TIMEOUT_MS);
        if (st != SD_OK) {
            return st;
        }
        buf += bytes;
        addr += s_is_sdhc ? chunk : (chunk * 512U);
        remaining -= chunk;
    }
    return SD_OK;
}

sd_status_t SD_ReadBlocks(uint8_t *buf, uint32_t sector, uint32_t count)
{
    return sdio_xfer_checked(0U, buf, sector, count);
}

sd_status_t SD_WriteBlocks(const uint8_t *buf, uint32_t sector, uint32_t count)
{
    return sdio_xfer_checked(1U, (uint8_t *)(uintptr_t)buf, sector, count);
}

sd_status_t SD_ReadBlock(uint8_t *buf, uint32_t sector)
{
    return sdio_xfer_checked(0U, buf, sector, 1U);
}

sd_status_t SD_WriteBlock(const uint8_t *buf, uint32_t sector)
{
    return sdio_xfer_checked(1U, (uint8_t *)(uintptr_t)buf, sector, 1U);
}
