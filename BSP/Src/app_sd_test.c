/**
 * @file    app_sd_test.c
 * @brief   SD 卡（SDIO 4-bit / 软 SPI 编译期二选一）+ ST7789 测试与测速程序
 * @details 页面 1：Init/Type/Size/Mount/Write/Read/RESULT
 *          页面 2：初始耗时 + 64KB 顺序写/读 KB/s + 校验
 *          KEY1：短按切页，双击重跑当前页，长按（约 1s）格式化 FAT32 后重测
 */
#include "app_sd_test.h"
#include "st7789_port.h"
#include "sd_backend.h"
#include "diskio.h"
#include "ff.h"
#include "delay.h"
#include "key_port.h"
#include <stdio.h>
#include <string.h>

#define APP_DWT_CYCCNT      (*(volatile uint32_t *)0xE0001004U)
#define SD_BENCH_TOTAL      (64U * 1024U)
#define SD_BENCH_CHUNK      (4U * 1024U)
#define SD_BENCH_CHUNK_N    (SD_BENCH_TOTAL / SD_BENCH_CHUNK)
#define SD_BENCH_FILE       "0:/SDBENCH.BIN"

extern uint32_t SystemCoreClock;

sd_bench_report_t g_sd_bench_report;
volatile uint32_t g_sd_bench_request = 0U;

static FATFS s_fs;
static FIL   s_file;
static char  s_read_buf[128];
static uint8_t s_bench_buf[SD_BENCH_CHUNK] __attribute__((aligned(16)));

static uint32_t s_page = 1U;
static const char *s_mount_msg = "SKIP";
static const char *s_write_msg = "SKIP";
static const char *s_read_msg = "SKIP";

#define SD_TEST_MSG "STM32F407 SD " SD_BACKEND_LABEL " FatFS test OK\r\n"

/* ============================ 工具 ============================ */
static uint32_t cycles_now(void)
{
    return APP_DWT_CYCCNT;
}

static uint32_t cycles_to_ms(uint32_t cycles)
{
    uint32_t cyc_per_ms = SystemCoreClock / 1000U;
    if (cyc_per_ms == 0U) {
        return 0U;
    }
    return (cycles + (cyc_per_ms / 2U)) / cyc_per_ms;
}

static uint32_t cycles_to_kbps(uint32_t bytes, uint32_t cycles)
{
    if (cycles == 0U) {
        return 0U;
    }
    return (uint32_t)(((uint64_t)bytes * (uint64_t)SystemCoreClock) /
                      ((uint64_t)1024U * (uint64_t)cycles));
}

static void show_line(uint16_t y, const char *text, uint16_t color)
{
    LCD_ShowString(&g_lcd, 6U, y, text, &ASCII_Font16, color, BLACK);
}

static const char *sd_type_str(sd_card_type_t type)
{
    switch (type) {
        case SD_TYPE_V2HC: return "V2HC/SDHC";
        case SD_TYPE_V2:   return "V2/SDSC";
        case SD_TYPE_V1:   return "V1/SDSC";
        case SD_TYPE_MMC:  return "MMC";
        default:           return "UNKNOWN";
    }
}

static const char *fatfs_str(FRESULT res)
{
    switch (res) {
        case FR_OK:                  return "OK";
        case FR_DISK_ERR:            return "DISK_ERR";
        case FR_INT_ERR:             return "INT_ERR";
        case FR_NOT_READY:           return "NOT_READY";
        case FR_NO_FILE:             return "NO_FILE";
        case FR_NO_PATH:             return "NO_PATH";
        case FR_INVALID_NAME:        return "INVALID_NAME";
        case FR_DENIED:              return "DENIED";
        case FR_EXIST:               return "EXIST";
        case FR_INVALID_OBJECT:      return "INVALID_OBJECT";
        case FR_WRITE_PROTECTED:     return "WRITE_PROTECTED";
        case FR_INVALID_DRIVE:       return "INVALID_DRIVE";
        case FR_NOT_ENABLED:         return "NOT_ENABLED";
        case FR_NO_FILESYSTEM:       return "NO_FILESYSTEM";
        case FR_MKFS_ABORTED:        return "MKFS_ABORTED";
        case FR_TIMEOUT:             return "TIMEOUT";
        case FR_LOCKED:              return "LOCKED";
        case FR_NOT_ENOUGH_CORE:     return "NOT_ENOUGH_CORE";
        case FR_TOO_MANY_OPEN_FILES: return "TOO_MANY_FILES";
        case FR_INVALID_PARAMETER:   return "INVALID_PARAMETER";
        default:                     return "UNKNOWN";
    }
}

static void report_backend_fields(void)
{
    g_sd_bench_report.magic = SD_BENCH_MAGIC;
    g_sd_bench_report.backend_id = SD_BACKEND_ID;
    g_sd_bench_report.bus_width = SD_BACKEND_BUS_WIDTH();
    g_sd_bench_report.clock_hz = SD_BACKEND_CLOCK_HZ();
}

static void draw_title(const char *text)
{
    LCD_Clear(&g_lcd, BLACK);
    LCD_Fill(&g_lcd, 0U, 0U, LCD_W, 24U, DARKBLUE);
    LCD_ShowString(&g_lcd, 6U, 4U, text, &ASCII_Font16, WHITE, DARKBLUE);
}

/* ============================ 页面 1 ============================ */
static void draw_basic_page(void)
{
    char line[40];
    uint16_t y = 30U;
    const uint16_t ok_color = GREEN;
    const uint16_t err_color = RED;
    int sd_ok = (g_sd_bench_report.dstat == 0U) ? 1 : 0;
    int mount_ok = (g_sd_bench_report.mount_res == (uint32_t)FR_OK) ? 1 : 0;
    int write_ok = (g_sd_bench_report.write_ok != 0U) ? 1 : 0;
    int read_ok = (g_sd_bench_report.read_ok != 0U) ? 1 : 0;

    draw_title(SD_BACKEND_LABEL " Test");

    snprintf(line, sizeof(line), "Init:%s %lu ms", sd_ok ? "OK" : "FAIL",
             (unsigned long)g_sd_bench_report.init_ms);
    show_line(y, line, sd_ok ? ok_color : err_color);
    y += 18U;

    snprintf(line, sizeof(line), "Type:%s",
             sd_ok ? sd_type_str((sd_card_type_t)g_sd_bench_report.card_type) : "-");
    show_line(y, line, WHITE);
    y += 18U;

    snprintf(line, sizeof(line), "Size:%lu MB",
             sd_ok ? (unsigned long)(g_sd_bench_report.sector_count / 2048U) : 0UL);
    show_line(y, line, WHITE);
    y += 18U;

    snprintf(line, sizeof(line), "Mount:%s", s_mount_msg);
    show_line(y, line, mount_ok ? ok_color : err_color);
    y += 18U;

    snprintf(line, sizeof(line), "Write:%s", s_write_msg);
    show_line(y, line, write_ok ? ok_color : err_color);
    y += 18U;

    snprintf(line, sizeof(line), "Read :%s", s_read_msg);
    show_line(y, line, read_ok ? ok_color : err_color);
    y += 22U;

    snprintf(line, sizeof(line), "RESULT:%s",
             g_sd_bench_report.result_pass ? "PASS" : "FAIL");
    show_line(y, line, g_sd_bench_report.result_pass ? ok_color : err_color);

    show_line(210U, "KEY:1=Page 2=Rerun L:Fmt", CYAN);
}

/* ============================ 页面 2 ============================ */
static void draw_bench_page(void)
{
    char line[40];
    char title[28];
    uint16_t y = 30U;
    const uint16_t ok_color = GREEN;
    const uint16_t err_color = RED;
    int valid = (g_sd_bench_report.bench_valid != 0U) ? 1 : 0;

    snprintf(title, sizeof(title), "%s Bench", SD_BACKEND_LABEL);
    draw_title(title);

    snprintf(line, sizeof(line), "Init:%lu ms",
             (unsigned long)g_sd_bench_report.init_ms);
    show_line(y, line, WHITE);
    y += 18U;

    snprintf(line, sizeof(line), "File:%lu KB",
             (unsigned long)(g_sd_bench_report.bench_file_bytes / 1024U));
    show_line(y, line, WHITE);
    y += 18U;

    if (valid) {
        snprintf(line, sizeof(line), "Write:%lu KB/s",
                 (unsigned long)g_sd_bench_report.bench_write_kbps);
    } else {
        snprintf(line, sizeof(line), "Write:-- KB/s");
    }
    show_line(y, line, (valid && g_sd_bench_report.bench_write_ok) ? ok_color : err_color);
    y += 18U;

    if (valid) {
        snprintf(line, sizeof(line), "Read :%lu KB/s",
                 (unsigned long)g_sd_bench_report.bench_read_kbps);
    } else {
        snprintf(line, sizeof(line), "Read :-- KB/s");
    }
    show_line(y, line, (valid && g_sd_bench_report.bench_read_ok) ? ok_color : err_color);
    y += 18U;

    if (valid) {
        snprintf(line, sizeof(line), "Verify:%s",
                 g_sd_bench_report.bench_verify_ok ? "OK" : "FAIL");
        show_line(y, line, g_sd_bench_report.bench_verify_ok ? ok_color : err_color);
    } else {
        show_line(y, "Verify:SKIP", err_color);
    }
    y += 22U;

    if (valid) {
        snprintf(line, sizeof(line), "RESULT:%s",
                 g_sd_bench_report.bench_result_pass ? "PASS" : "FAIL");
        show_line(y, line, g_sd_bench_report.bench_result_pass ? ok_color : err_color);
    } else {
        show_line(y, "RESULT:NOT RUN", err_color);
    }

    show_line(210U, "KEY:1=Back 2=Rerun L:Fmt", CYAN);
}

/* ============================ 基础测试 ============================ */
static void fill_bench_pattern(uint32_t chunk_idx)
{
    uint32_t *buf = (uint32_t *)(uintptr_t)s_bench_buf;
    for (uint32_t i = 0U; i < (SD_BENCH_CHUNK / 4U); i++) {
        buf[i] = 0xA5000000U ^ (chunk_idx << 16) ^ i;
    }
}

static int verify_bench_pattern(uint32_t chunk_idx)
{
    const uint32_t *buf = (const uint32_t *)(const void *)s_bench_buf;
    for (uint32_t i = 0U; i < (SD_BENCH_CHUNK / 4U); i++) {
        uint32_t expected = 0xA5000000U ^ (chunk_idx << 16) ^ i;
        if (buf[i] != expected) {
            return 0;
        }
    }
    return 1;
}

void App_SD_Test_Run(void)
{
    DSTATUS dstat = STA_NOINIT;
    FRESULT mount_res = FR_NOT_READY;
    FRESULT write_res = FR_OK;
    FRESULT read_res = FR_OK;
    int sd_ok = 0;
    int mount_ok = 0;
    int write_ok = 0;
    int read_ok = 0;
    const char *mount_msg = "SKIP";
    const char *write_msg = "SKIP";
    const char *read_msg = "SKIP";
    uint32_t c0, c1;

    s_page = 1U;
    g_sd_bench_report.page = 1U;

    /*
     * 强制重新初始化并单独计时：先清 diskio 缓存状态，再 disk_initialize；
     * 之后 f_mount 触发的 disk_initialize 会直接命中缓存，不重复初始化。
     */
    disk_reset_status();
    c0 = cycles_now();
    dstat = disk_initialize(0U);
    c1 = cycles_now();
    g_sd_bench_report.init_cycles = c1 - c0;
    g_sd_bench_report.init_ms = cycles_to_ms(c1 - c0);
    g_sd_bench_report.sd_init_res = (uint32_t)g_sd_last_init_status;
    g_sd_bench_report.dstat = (uint32_t)dstat;
    sd_ok = (dstat == 0U) ? 1 : 0;
    g_sd_bench_report.card_type = sd_ok ? (uint32_t)SD_GetType() : 0U;
    g_sd_bench_report.sector_count = sd_ok ? SD_GetSectorCount() : 0U;
    report_backend_fields();

    if (sd_ok) {
        mount_res = f_mount(&s_fs, "0:", 1U);
        mount_ok = (mount_res == FR_OK) ? 1 : 0;
        mount_msg = mount_ok ? "OK" : fatfs_str(mount_res);
    }

    if (mount_ok) {
        const UINT expected = (UINT)strlen(SD_TEST_MSG);
        UINT bw = 0U;
        UINT br = 0U;
        FRESULT close_res;

        write_res = f_open(&s_file, "0:/SDTEST.TXT", FA_CREATE_ALWAYS | FA_WRITE);
        if (write_res == FR_OK) {
            write_res = f_write(&s_file, SD_TEST_MSG, expected, &bw);
            close_res = f_close(&s_file);
            if (write_res == FR_OK) {
                write_res = close_res;
            }
            if (write_res != FR_OK) {
                write_msg = fatfs_str(write_res);
            } else if (bw != expected) {
                write_msg = "SHORT_WRITE";
            } else {
                write_ok = 1;
                write_msg = "OK";
            }
        } else {
            write_msg = fatfs_str(write_res);
        }

        /* 只有写入成功后才读回校验，避免读到旧文件造成误判 */
        if (write_ok) {
            read_res = f_open(&s_file, "0:/SDTEST.TXT", FA_READ);
            if (read_res == FR_OK) {
                read_res = f_read(&s_file, s_read_buf, sizeof(s_read_buf) - 1U, &br);
                close_res = f_close(&s_file);
                if (read_res == FR_OK) {
                    read_res = close_res;
                }
                s_read_buf[br] = '\0';
                if (read_res != FR_OK) {
                    read_msg = fatfs_str(read_res);
                } else if (br != expected) {
                    read_msg = "SHORT_READ";
                } else if (memcmp(s_read_buf, SD_TEST_MSG, expected) != 0) {
                    read_msg = "MISMATCH";
                } else {
                    read_ok = 1;
                    read_msg = "OK";
                }
            } else {
                read_msg = fatfs_str(read_res);
            }
        }

        (void)f_unmount("0:");
    }

    s_mount_msg = mount_msg;
    s_write_msg = write_msg;
    s_read_msg = read_msg;

    g_sd_bench_report.mount_res = (uint32_t)mount_res;
    g_sd_bench_report.write_res = (uint32_t)write_res;
    g_sd_bench_report.read_res = (uint32_t)read_res;
    g_sd_bench_report.write_ok = (uint32_t)write_ok;
    g_sd_bench_report.read_ok = (uint32_t)read_ok;
    g_sd_bench_report.result_pass = (uint32_t)(sd_ok && mount_ok && write_ok && read_ok);
    g_sd_bench_report.run_count++;

    draw_basic_page();
}

/* ============================ 测速 ============================ */
void App_SD_Test_RunBench(void)
{
    FRESULT mount_res = FR_NOT_READY;
    FRESULT open_res;
    FRESULT write_res = FR_OK;
    FRESULT read_res = FR_OK;
    int mount_ok = 0;
    int write_ok = 1;
    int read_ok = 1;
    int verify_ok = 1;
    uint32_t write_cycles = 0U;
    uint32_t read_cycles = 0U;
    UINT bw = 0U;
    UINT br = 0U;

    s_page = 2U;
    g_sd_bench_report.page = 2U;
    g_sd_bench_report.bench_valid = 0U;
    g_sd_bench_report.bench_file_bytes = SD_BENCH_TOTAL;
    g_sd_bench_report.bench_mount_ok = 0U;
    g_sd_bench_report.bench_write_ok = 0U;
    g_sd_bench_report.bench_read_ok = 0U;
    g_sd_bench_report.bench_verify_ok = 0U;
    g_sd_bench_report.bench_result_pass = 0U;

    mount_res = f_mount(&s_fs, "0:", 1U);
    mount_ok = (mount_res == FR_OK) ? 1 : 0;

    if (mount_ok) {
        open_res = f_open(&s_file, SD_BENCH_FILE, FA_CREATE_ALWAYS | FA_WRITE);
        if (open_res == FR_OK) {
            for (uint32_t i = 0U; i < SD_BENCH_CHUNK_N; i++) {
                uint32_t c0;
                fill_bench_pattern(i);
                bw = 0U;
                c0 = cycles_now();
                write_res = f_write(&s_file, s_bench_buf, SD_BENCH_CHUNK, &bw);
                write_cycles += cycles_now() - c0;
                if (write_res != FR_OK || bw != SD_BENCH_CHUNK) {
                    write_ok = 0;
                    break;
                }
            }
            {
                FRESULT close_res = f_close(&s_file);
                if (write_res == FR_OK) {
                    write_res = close_res;
                }
                if (write_ok && close_res != FR_OK) {
                    write_ok = 0;
                }
            }
        } else {
            write_res = open_res;
            write_ok = 0;
        }

        if (write_ok) {
            open_res = f_open(&s_file, SD_BENCH_FILE, FA_READ);
            if (open_res == FR_OK) {
                for (uint32_t i = 0U; i < SD_BENCH_CHUNK_N; i++) {
                    uint32_t c0;
                    br = 0U;
                    c0 = cycles_now();
                    read_res = f_read(&s_file, s_bench_buf, SD_BENCH_CHUNK, &br);
                    read_cycles += cycles_now() - c0;
                    if (read_res != FR_OK || br != SD_BENCH_CHUNK) {
                        read_ok = 0;
                        break;
                    }
                    if (verify_bench_pattern(i) == 0) {
                        verify_ok = 0;
                        read_ok = 0;
                        break;
                    }
                }
                {
                    FRESULT close_res = f_close(&s_file);
                    if (read_res == FR_OK) {
                        read_res = close_res;
                    }
                    if (read_ok && close_res != FR_OK) {
                        read_ok = 0;
                    }
                }
            } else {
                read_res = open_res;
                read_ok = 0;
            }
        } else {
            read_ok = 0;
            verify_ok = 0;
        }
        (void)f_unmount("0:");
    } else {
        write_ok = 0;
        read_ok = 0;
        verify_ok = 0;
    }

    g_sd_bench_report.bench_mount_ok = (uint32_t)mount_ok;
    g_sd_bench_report.bench_mount_res = (uint32_t)mount_res;
    g_sd_bench_report.bench_write_ok = (uint32_t)write_ok;
    g_sd_bench_report.bench_read_ok = (uint32_t)read_ok;
    g_sd_bench_report.bench_verify_ok = (uint32_t)(verify_ok && read_ok);
    g_sd_bench_report.bench_write_cycles = write_cycles;
    g_sd_bench_report.bench_read_cycles = read_cycles;
    g_sd_bench_report.bench_write_ms = cycles_to_ms(write_cycles);
    g_sd_bench_report.bench_read_ms = cycles_to_ms(read_cycles);
    g_sd_bench_report.bench_valid = (uint32_t)(mount_ok && write_ok && read_ok);
    if (g_sd_bench_report.bench_valid != 0U) {
        g_sd_bench_report.bench_write_kbps = cycles_to_kbps(SD_BENCH_TOTAL, write_cycles);
        g_sd_bench_report.bench_read_kbps = cycles_to_kbps(SD_BENCH_TOTAL, read_cycles);
    } else {
        g_sd_bench_report.bench_write_kbps = 0U;
        g_sd_bench_report.bench_read_kbps = 0U;
    }
    g_sd_bench_report.bench_result_pass =
        (uint32_t)(g_sd_bench_report.bench_valid && verify_ok);
    g_sd_bench_report.bench_run_count++;
    report_backend_fields();

    draw_bench_page();
}

/* ============================ 格式化 ============================ */
static FRESULT format_card(void)
{
    BYTE work[FF_MAX_SS];
    MKFS_PARM opt;

    memset(&opt, 0, sizeof(opt));
    opt.fmt = FM_FAT32 | FM_SFD;   /* 整卡单分区 FAT32，无 MBR */
    opt.n_fat = 1U;
    (void)f_unmount("0:");
    return f_mkfs("0:", &opt, work, sizeof(work));
}

static void draw_format_failure(FRESULT res)
{
    char line[40];

    draw_title("SD Card Format");
    snprintf(line, sizeof(line), "Format:%s", fatfs_str(res));
    show_line(30U, line, RED);
    show_line(52U, "Check card / write protect", RED);
    show_line(210U, "KEY:1=Page 2=Rerun L:Fmt", CYAN);
}

static void draw_formatting(void)
{
    draw_title("SD Card Format");
    show_line(30U, "Formatting FAT32...", YELLOW);
    show_line(210U, "Do NOT power off", RED);
}

void App_SD_Test_FormatAndRun(void)
{
    FRESULT res;

    draw_formatting();
    res = format_card();
    g_sd_bench_report.format_res = (uint32_t)res;
    g_sd_bench_report.format_count++;
    s_page = 1U;
    g_sd_bench_report.page = 1U;
    if (res == FR_OK) {
        App_SD_Test_Run();
    } else {
        draw_format_failure(res);
    }
}

/* ============================ 任务与按键 ============================ */
void App_SD_Test_Init(void)
{
    g_sd_bench_report.magic = SD_BENCH_MAGIC;
    report_backend_fields();
    if (ST7789_PortInit() != LCD_OK) {
        return;
    }
    App_SD_Test_Run();
}

void App_SD_Test_Task(void)
{
    uint32_t req = g_sd_bench_request;
    key_event_t ev;

    if (req != 0U) {
        g_sd_bench_request = 0U;
        if (req == 1U) {
            App_SD_Test_Run();
        } else if (req == 2U) {
            App_SD_Test_RunBench();
        } else if (req == 3U) {
            App_SD_Test_FormatAndRun();
        }
    }

    ev = KEY_GetEvent();
    if (ev == KEY_EVENT_NONE) {
        return;
    }
    g_sd_bench_report.key_events++;

    if (ev == KEY_EVENT_SHORT) {
        g_sd_bench_report.key_single_count++;
        if (s_page == 1U) {
            s_page = 2U;
            g_sd_bench_report.page = 2U;
            if (g_sd_bench_report.bench_valid == 0U) {
                App_SD_Test_RunBench();
            } else {
                draw_bench_page();
            }
        } else {
            s_page = 1U;
            g_sd_bench_report.page = 1U;
            draw_basic_page();
        }
    } else if (ev == KEY_EVENT_DOUBLE) {
        g_sd_bench_report.key_double_count++;
        if (s_page == 1U) {
            App_SD_Test_Run();
        } else {
            App_SD_Test_RunBench();
        }
    } else if (ev == KEY_EVENT_LONG) {
        App_SD_Test_FormatAndRun();
    }
}
