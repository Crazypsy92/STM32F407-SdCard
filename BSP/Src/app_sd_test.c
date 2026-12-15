/**
 * @file    app_sd_test.c
 * @brief   SD 卡（GPIO 模拟 SPI）+ ST7789（硬件 SPI3）测试程序
 * @details 通过 FatFS 挂载 SD 卡，写入并读回 SDTEST.TXT，结果实时显示在 TFT 上。
 *          短按 KEY1(PA15) 可重新执行测试。
 */
#include "app_sd_test.h"
#include "st7789_port.h"
#include "sd_spi.h"
#include "diskio.h"
#include "ff.h"
#include "delay.h"
#include "key_port.h"
#include <stdio.h>
#include <string.h>

static FATFS s_fs;
static FIL   s_file;
static char  s_read_buf[128];

static const char *const k_test_msg = "STM32F407 SD soft-SPI FatFS test OK\r\n";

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

static void draw_result_lines(int sd_ok, DSTATUS dstat,
                              int mount_ok, const char *mount_msg,
                              int write_ok, const char *write_msg,
                              int read_ok, const char *read_msg)
{
    char line[40];
    uint16_t y = 30U;
    const uint16_t ok_color = GREEN;
    const uint16_t err_color = RED;

    LCD_Clear(&g_lcd, BLACK);

    /* 顶部标题栏 */
    LCD_Fill(&g_lcd, 0U, 0U, LCD_W, 24U, DARKBLUE);
    LCD_ShowString(&g_lcd, 6U, 4U, "SD Card Test", &ASCII_Font16, WHITE, DARKBLUE);

    snprintf(line, sizeof(line), "SD SPI:%s", sd_ok ? "INIT OK" : "INIT FAIL");
    show_line(y, line, sd_ok ? ok_color : err_color);
    y += 18U;

    if (sd_ok) {
        snprintf(line, sizeof(line), "Type:%s", sd_type_str(SD_GetType()));
        show_line(y, line, WHITE);
        y += 18U;

        snprintf(line, sizeof(line), "Size:%lu MB",
                 (unsigned long)(SD_GetSectorCount() / 2048U));
        show_line(y, line, WHITE);
        y += 18U;
    } else {
        snprintf(line, sizeof(line), "dstat:0x%02X", (unsigned)dstat);
        show_line(y, line, err_color);
        y += 18U;
    }

    snprintf(line, sizeof(line), "Mount:%s", mount_msg);
    show_line(y, line, mount_ok ? ok_color : err_color);
    y += 18U;

    snprintf(line, sizeof(line), "Write:%s", write_msg);
    show_line(y, line, write_ok ? ok_color : err_color);
    y += 18U;

    snprintf(line, sizeof(line), "Read :%s", read_msg);
    show_line(y, line, read_ok ? ok_color : err_color);
    y += 22U;

    if (sd_ok && mount_ok && write_ok && read_ok) {
        show_line(y, "RESULT: PASS", GREEN);
    } else {
        show_line(y, "RESULT: FAIL", RED);
    }
    y += 22U;
    show_line(y, "KEY1: short=test long=format", CYAN);
}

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
    uint16_t y = 30U;

    LCD_Clear(&g_lcd, BLACK);
    LCD_Fill(&g_lcd, 0U, 0U, LCD_W, 24U, DARKBLUE);
    LCD_ShowString(&g_lcd, 6U, 4U, "SD Card Format", &ASCII_Font16, WHITE, DARKBLUE);

    snprintf(line, sizeof(line), "Format:%s", fatfs_str(res));
    show_line(y, line, RED);
    y += 22U;
    show_line(y, "Check card / write protect", RED);
    y += 22U;
    show_line(y, "KEY1 short: retest", CYAN);
}

void App_SD_Test_FormatAndRun(void)
{
    FRESULT res = format_card();
    if (res == FR_OK) {
        App_SD_Test_Run();
    } else {
        draw_format_failure(res);
    }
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

    /*
     * f_mount() 内部会调用 disk_initialize() 完成 SD 卡初始化（模拟 SPI）。
     * 只调用一次，避免重复初始化 SD 卡；再通过 disk_status() 取回初始化状态
     * 用于显示 SD SPI 一行的结果。
     */
    mount_res = f_mount(&s_fs, "0:", 1);
    dstat = disk_status(0U);
    sd_ok = (dstat == 0U) ? 1 : 0;
    mount_ok = (mount_res == FR_OK) ? 1 : 0;
    mount_msg = mount_ok ? "OK" : fatfs_str(mount_res);

    if (mount_ok) {
        const UINT expected = (UINT)strlen(k_test_msg);
        UINT bw = 0U;
        UINT br = 0U;
        FRESULT close_res;

        write_res = f_open(&s_file, "0:/SDTEST.TXT", FA_CREATE_ALWAYS | FA_WRITE);
        if (write_res == FR_OK) {
            write_res = f_write(&s_file, k_test_msg, expected, &bw);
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
                } else if (memcmp(s_read_buf, k_test_msg, expected) != 0) {
                    read_msg = "MISMATCH";
                } else {
                    read_ok = 1;
                    read_msg = "OK";
                }
            } else {
                read_msg = fatfs_str(read_res);
            }
        }

        /* 让测试循环可以重新挂载 */
        (void)f_unmount("0:");
    }

    draw_result_lines(sd_ok, dstat, mount_ok, mount_msg,
                      write_ok, write_msg, read_ok, read_msg);
}

void App_SD_Test_Init(void)
{
    if (ST7789_PortInit() != LCD_OK) {
        return;
    }
    App_SD_Test_Run();
}

void App_SD_Test_Task(void)
{
    key_event_t ev = KEY_GetEvent();

    if (ev == KEY_EVENT_SHORT) {
        App_SD_Test_Run();
    } else if (ev == KEY_EVENT_LONG) {
        App_SD_Test_FormatAndRun();
    }
}
