/**
 * @file    sd_spi.c
 * @brief   SD/TF 卡 GPIO 模拟 SPI 驱动（STM32F407ZGT6）
 * @details 软件 SPI Mode 0，命令/响应/单块读写/CSD 容量解析。
 *          初始化阶段使用约 400kHz，初始化完成后切换到高速（无额外延时）。
 */
#include "sd_spi.h"
#include "delay.h"
#include <string.h>

/* ==================== 引脚定义（核心板 TF 卡座） ==================== */
#define SD_SCK_PORT     GPIOC
#define SD_SCK_PIN      LL_GPIO_PIN_12
#define SD_MOSI_PORT    GPIOD
#define SD_MOSI_PIN     LL_GPIO_PIN_2
#define SD_MISO_PORT    GPIOC
#define SD_MISO_PIN     LL_GPIO_PIN_8
#define SD_CS_PORT      GPIOC
#define SD_CS_PIN       LL_GPIO_PIN_11
#define SD_DAT1_PORT    GPIOC
#define SD_DAT1_PIN     LL_GPIO_PIN_9
#define SD_DAT2_PORT    GPIOC
#define SD_DAT2_PIN     LL_GPIO_PIN_10

#define SD_CS_LOW()     LL_GPIO_ResetOutputPin(SD_CS_PORT, SD_CS_PIN)
#define SD_CS_HIGH()    LL_GPIO_SetOutputPin(SD_CS_PORT, SD_CS_PIN)
#define SD_SCK_LOW()    LL_GPIO_ResetOutputPin(SD_SCK_PORT, SD_SCK_PIN)
#define SD_SCK_HIGH()   LL_GPIO_SetOutputPin(SD_SCK_PORT, SD_SCK_PIN)
#define SD_MOSI_LOW()   LL_GPIO_ResetOutputPin(SD_MOSI_PORT, SD_MOSI_PIN)
#define SD_MOSI_HIGH()  LL_GPIO_SetOutputPin(SD_MOSI_PORT, SD_MOSI_PIN)
#define SD_MISO_READ()  LL_GPIO_IsInputPinSet(SD_MISO_PORT, SD_MISO_PIN)
#define SD_MOSI_WRITE(b) do { if (b) SD_MOSI_HIGH(); else SD_MOSI_LOW(); } while (0)

/* ==================== SD 命令 ==================== */
#define CMD0    0
#define CMD1    1
#define CMD8    8
#define CMD9    9
#define CMD12   12
#define CMD16   16
#define CMD17   17
#define CMD24   24
#define CMD55   55
#define CMD58   58
#define ACMD41  41

#define SD_R1_NO_ERROR       0x00
#define SD_R1_IDLE           0x01
#define SD_R1_ILLEGAL_CMD    0x04
#define SD_R1_CRC_ERROR      0x08
#define SD_R1_ERASE_SEQ_ERR  0x10
#define SD_R1_ADDR_ERR       0x20
#define SD_R1_PARAM_ERR      0x40
#define SD_START_BLOCK       0xFE
#define SD_DUMMY             0xFF
#define SD_TIMEOUT_MS        500U

static sd_card_type_t s_type = SD_TYPE_MMC;
static uint32_t s_sector_count = 0U;
static uint8_t s_ready = 0U;
static uint8_t s_fast = 0U;

/* ==================== 底层软件 SPI ==================== */
static void sd_hw_delay(void)
{
    if (!s_fast) {
        Delay_us(2);   /* 约 250 kHz，满足 SD 初始化 ≤400kHz 要求 */
    }
}

static uint8_t sd_spi_xfer(uint8_t tx)
{
    uint8_t rx = 0U;

    for (uint8_t i = 0U; i < 8U; i++) {
        SD_MOSI_WRITE((tx & 0x80U) != 0U);
        sd_hw_delay();
        SD_SCK_HIGH();
        sd_hw_delay();
        rx = (uint8_t)((rx << 1) | (SD_MISO_READ() ? 1U : 0U));
        SD_SCK_LOW();
        tx = (uint8_t)(tx << 1);
    }
    return rx;
}

static void sd_spi_send_dummy(uint8_t n)
{
    while (n-- > 0U) {
        (void)sd_spi_xfer(SD_DUMMY);
    }
}

void SD_SPI_Init(void)
{
    LL_GPIO_InitTypeDef init = {0};

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOD);

    /* SCK / MOSI / CS 推挽输出，空闲：SCK=低、MOSI=高、CS=高 */
    init.Mode       = LL_GPIO_MODE_OUTPUT;
    init.Speed      = LL_GPIO_SPEED_FREQ_VERY_HIGH;
    init.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    init.Pull       = LL_GPIO_PULL_NO;

    init.Pin = SD_SCK_PIN;
    LL_GPIO_Init(SD_SCK_PORT, &init);
    init.Pin = SD_MOSI_PIN;
    LL_GPIO_Init(SD_MOSI_PORT, &init);
    init.Pin = SD_CS_PIN;
    LL_GPIO_Init(SD_CS_PORT, &init);

    /* MISO 输入上拉；DAT1/DAT2 上拉输入，SPI 模式不用 */
    init.Mode = LL_GPIO_MODE_INPUT;
    init.Pull = LL_GPIO_PULL_UP;
    init.Pin = SD_MISO_PIN;
    LL_GPIO_Init(SD_MISO_PORT, &init);
    init.Pin = SD_DAT1_PIN | SD_DAT2_PIN;
    LL_GPIO_Init(SD_DAT1_PORT, &init);

    SD_CS_HIGH();
    SD_SCK_LOW();
    SD_MOSI_HIGH();
    s_fast = 0U;
    s_ready = 0U;
}

void SD_SPI_SetSpeed(uint8_t fast)
{
    s_fast = (fast != 0U) ? 1U : 0U;
}

sd_card_type_t SD_GetType(void)
{
    return s_type;
}

uint32_t SD_GetSectorCount(void)
{
    return s_sector_count;
}

/* 选中卡并发送一条命令，返回 R1（CS 保持低，由调用者决定何时释放） */
static uint8_t sd_send_cmd(uint8_t cmd, uint32_t arg, uint8_t crc)
{
    uint8_t r1 = 0xFFU;

    SD_CS_LOW();
    (void)sd_spi_xfer(SD_DUMMY);            /* 额外 8 个时钟 */
    (void)sd_spi_xfer((uint8_t)(0x40U | cmd));
    (void)sd_spi_xfer((uint8_t)(arg >> 24));
    (void)sd_spi_xfer((uint8_t)(arg >> 16));
    (void)sd_spi_xfer((uint8_t)(arg >> 8));
    (void)sd_spi_xfer((uint8_t)arg);
    (void)sd_spi_xfer(crc);

    for (uint32_t i = 0U; i < 100U; i++) {
        r1 = sd_spi_xfer(SD_DUMMY);
        if ((r1 & 0x80U) == 0U) {
            break;
        }
    }
    return r1;
}

static void sd_end_cmd(void)
{
    SD_CS_HIGH();
    (void)sd_spi_xfer(SD_DUMMY);
}

static uint8_t sd_send_acmd(uint8_t cmd, uint32_t arg)
{
    uint8_t r1 = sd_send_cmd(CMD55, 0U, SD_DUMMY);
    sd_end_cmd();
    if (r1 > SD_R1_IDLE) {
        return r1;
    }
    return sd_send_cmd(cmd, arg, SD_DUMMY);
}

static uint8_t sd_wait_token(uint8_t token, uint32_t timeout_ms)
{
    uint32_t start = GetTick_ms();
    uint8_t r;

    do {
        r = sd_spi_xfer(SD_DUMMY);
        if (r == token) {
            return 0U;
        }
        if (r != 0xFFU) {
            return 1U;
        }
    } while ((GetTick_ms() - start) < timeout_ms);
    return 1U;
}

static uint8_t sd_wait_ready(uint32_t timeout_ms)
{
    uint32_t start = GetTick_ms();

    while (sd_spi_xfer(SD_DUMMY) != 0xFFU) {
        if ((GetTick_ms() - start) >= timeout_ms) {
            return 1U;
        }
    }
    return 0U;
}

/* 读取 CSD 并计算容量（512 字节扇区数） */
static uint8_t sd_read_csd(uint32_t *sectors)
{
    uint8_t csd[16];
    uint8_t r1 = sd_send_cmd(CMD9, 0U, SD_DUMMY);
    if (r1 != SD_R1_NO_ERROR) {
        sd_end_cmd();
        return 1U;
    }
    if (sd_wait_token(SD_START_BLOCK, SD_TIMEOUT_MS) != 0U) {
        sd_end_cmd();
        return 1U;
    }
    for (uint8_t i = 0U; i < 16U; i++) {
        csd[i] = sd_spi_xfer(SD_DUMMY);
    }
    (void)sd_spi_xfer(SD_DUMMY);
    (void)sd_spi_xfer(SD_DUMMY);   /* CRC */
    sd_end_cmd();

    if ((csd[0] >> 6) == 1U) {
        /* CSD v2：C_SIZE[69:48] */
        uint32_t c_size = ((uint32_t)(csd[7] & 0x3FU) << 16) |
                          ((uint32_t)csd[8] << 8) | (uint32_t)csd[9];
        *sectors = (c_size + 1U) * 1024U;
    } else {
        /* CSD v1：C_SIZE / C_SIZE_MULT / READ_BL_LEN */
        uint32_t c_size = ((uint32_t)(csd[6] & 0x03U) << 10) |
                          ((uint32_t)csd[7] << 2) |
                          ((uint32_t)csd[8] >> 6);
        uint32_t c_mult = ((uint32_t)(csd[9] & 0x03U) << 1) |
                          ((uint32_t)csd[10] >> 7);
        uint32_t bl_len = csd[5] & 0x0FU;
        if (bl_len > 12U) {
            bl_len = 9U;
        }
        uint32_t bytes = (c_size + 1U) * (1UL << (c_mult + 2U)) * (1UL << bl_len);
        *sectors = bytes / 512U;
    }
    return 0U;
}

sd_status_t SD_Init(void)
{
    uint8_t r1;
    uint8_t ocr[4];
    uint8_t is_sdhc = 0U;
    uint8_t is_v2 = 0U;

    SD_SPI_Init();
    SD_SPI_SetSpeed(0U);
    s_type = SD_TYPE_MMC;
    s_sector_count = 0U;
    s_ready = 0U;

    SD_CS_HIGH();
    Delay_ms(5);
    sd_spi_send_dummy(10);
    SD_CS_LOW();
    Delay_ms(2);
    sd_spi_send_dummy(2);

    /* CMD0：进入 idle 状态 */
    for (uint8_t retry = 0U; retry < 20U; retry++) {
        r1 = sd_send_cmd(CMD0, 0U, 0x95U);
        sd_end_cmd();
        if (r1 == SD_R1_IDLE) {
            break;
        }
        Delay_ms(2);
        if (retry == 19U) {
            return SD_ERR_TIMEOUT;
        }
    }

    /* CMD8：区分 v1 / v2，检查 2.7~3.6V 和 0xAA */
    r1 = sd_send_cmd(CMD8, 0x1AAU, 0x87U);
    if (r1 == SD_R1_IDLE) {
        for (uint8_t i = 0U; i < 4U; i++) {
            ocr[i] = sd_spi_xfer(SD_DUMMY);
        }
        sd_end_cmd();
        if ((ocr[2] & 0x0FU) != 0x01U || ocr[3] != 0xAAU) {
            return SD_ERR_RESPONSE;
        }
        is_v2 = 1U;
    } else {
        sd_end_cmd();
    }

    /* ACMD41：等待卡退出 idle */
    {
        uint32_t arg = (is_v2 != 0U) ? 0x40000000U : 0U;
        uint32_t start = GetTick_ms();
        do {
            r1 = sd_send_acmd(ACMD41, arg);
            sd_end_cmd();
            if (r1 == SD_R1_NO_ERROR) {
                break;
            }
            if (r1 != SD_R1_IDLE) {
                return SD_ERR_CMD;
            }
            Delay_ms(1);
        } while ((GetTick_ms() - start) < SD_TIMEOUT_MS);
        if (r1 != SD_R1_NO_ERROR) {
            return SD_ERR_TIMEOUT;
        }
    }

    if (is_v2 != 0U) {
        /* CMD58 读取 OCR，判断是否 SDHC/SDXC（CCS 位） */
        r1 = sd_send_cmd(CMD58, 0U, SD_DUMMY);
        if (r1 != SD_R1_NO_ERROR) {
            sd_end_cmd();
            return SD_ERR_CMD;
        }
        for (uint8_t i = 0U; i < 4U; i++) {
            ocr[i] = sd_spi_xfer(SD_DUMMY);
        }
        sd_end_cmd();
        is_sdhc = ((ocr[0] & 0x40U) != 0U) ? 1U : 0U;
        s_type = (is_sdhc != 0U) ? SD_TYPE_V2HC : SD_TYPE_V2;
    } else {
        /* 无 CMD8 响应：可能是 v1 SD 或 MMC */
        s_type = SD_TYPE_V1;
    }

    /* SDSC 强制块长 512 字节 */
    if (s_type != SD_TYPE_V2HC) {
        r1 = sd_send_cmd(CMD16, 512U, SD_DUMMY);
        sd_end_cmd();
        if (r1 != SD_R1_NO_ERROR) {
            return SD_ERR_CMD;
        }
    }

    if (sd_read_csd(&s_sector_count) != 0U) {
        s_sector_count = 0U;
    }

    SD_SPI_SetSpeed(1U);
    s_ready = 1U;
    return SD_OK;
}

sd_status_t SD_ReadBlock(uint8_t *buf, uint32_t sector)
{
    uint8_t r1;
    uint32_t addr;

    if (buf == NULL) {
        return SD_ERR_PARAM;
    }
    if (!s_ready) {
        return SD_ERR_NOT_READY;
    }

    addr = (s_type == SD_TYPE_V2HC) ? sector : (sector * 512U);
    r1 = sd_send_cmd(CMD17, addr, SD_DUMMY);
    if (r1 != SD_R1_NO_ERROR) {
        sd_end_cmd();
        return SD_ERR_CMD;
    }
    if (sd_wait_token(SD_START_BLOCK, SD_TIMEOUT_MS) != 0U) {
        sd_end_cmd();
        return SD_ERR_TIMEOUT;
    }
    for (uint32_t i = 0U; i < 512U; i++) {
        buf[i] = sd_spi_xfer(SD_DUMMY);
    }
    (void)sd_spi_xfer(SD_DUMMY);
    (void)sd_spi_xfer(SD_DUMMY);   /* CRC */
    sd_end_cmd();
    return SD_OK;
}

sd_status_t SD_WriteBlock(const uint8_t *buf, uint32_t sector)
{
    uint8_t r1;
    uint8_t resp;
    uint32_t addr;

    if (buf == NULL) {
        return SD_ERR_PARAM;
    }
    if (!s_ready) {
        return SD_ERR_NOT_READY;
    }

    addr = (s_type == SD_TYPE_V2HC) ? sector : (sector * 512U);
    r1 = sd_send_cmd(CMD24, addr, SD_DUMMY);
    if (r1 != SD_R1_NO_ERROR) {
        sd_end_cmd();
        return SD_ERR_CMD;
    }
    (void)sd_spi_xfer(SD_DUMMY);   /* R1 与数据令牌之间的一个字节 */
    (void)sd_spi_xfer(SD_START_BLOCK);
    for (uint32_t i = 0U; i < 512U; i++) {
        (void)sd_spi_xfer(buf[i]);
    }
    (void)sd_spi_xfer(SD_DUMMY);
    (void)sd_spi_xfer(SD_DUMMY);

    resp = sd_spi_xfer(SD_DUMMY);
    if ((resp & 0x1FU) != 0x05U) {
        sd_end_cmd();
        return SD_ERR_RESPONSE;
    }
    if (sd_wait_ready(SD_TIMEOUT_MS) != 0U) {
        sd_end_cmd();
        return SD_ERR_TIMEOUT;
    }
    sd_end_cmd();
    return SD_OK;
}

sd_status_t SD_ReadBlocks(uint8_t *buf, uint32_t sector, uint32_t count)
{
    uint32_t total = SD_GetSectorCount();

    if (!s_ready) {
        return SD_ERR_NOT_READY;
    }
    if (buf == NULL || count == 0U) {
        return SD_ERR_PARAM;
    }
    /* 多块范围校验用减法避免 sector + count 无符号溢出 */
    if (sector >= total || count > total - sector) {
        return SD_ERR_PARAM;
    }
    for (uint32_t i = 0U; i < count; i++) {
        sd_status_t st = SD_ReadBlock(buf + i * 512U, sector + i);
        if (st != SD_OK) {
            return st;
        }
    }
    return SD_OK;
}

sd_status_t SD_WriteBlocks(const uint8_t *buf, uint32_t sector, uint32_t count)
{
    uint32_t total = SD_GetSectorCount();

    if (!s_ready) {
        return SD_ERR_NOT_READY;
    }
    if (buf == NULL || count == 0U) {
        return SD_ERR_PARAM;
    }
    /* 多块范围校验用减法避免 sector + count 无符号溢出 */
    if (sector >= total || count > total - sector) {
        return SD_ERR_PARAM;
    }
    for (uint32_t i = 0U; i < count; i++) {
        sd_status_t st = SD_WriteBlock(buf + i * 512U, sector + i);
        if (st != SD_OK) {
            return st;
        }
    }
    return SD_OK;
}
