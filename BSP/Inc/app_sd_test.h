/**
 * @file    app_sd_test.h
 * @brief   SD 卡（硬件 SDIO 4-bit / GPIO 模拟 SPI 编译期二选一）+ ST7789 测试程序
 */
#ifndef __APP_SD_TEST_H__
#define __APP_SD_TEST_H__

#include <stdint.h>

#define SD_BENCH_MAGIC  0x53444232UL   /* "SDB2" */

/**
 * @brief 基础测试 + 吞吐测速的统一观测结构体（供调试器一次只读抓取）
 * @note  backend_id: 0=Soft-SPI, 1=SDIO 4-bit；cycle 字段为 DWT->CYCCNT 差值
 */
typedef struct {
    uint32_t magic;
    uint32_t backend_id;
    uint32_t bus_width;          /* 4=SDIO 4-bit；1=Soft-SPI 单线 */
    uint32_t clock_hz;           /* 当前数据时钟（Soft-SPI 记 0） */
    uint32_t sd_init_res;        /* SD_Init 返回码（SD_OK=0） */
    uint32_t dstat;              /* disk_initialize 的 DSTATUS */
    uint32_t card_type;
    uint32_t sector_count;
    uint32_t init_cycles;
    uint32_t init_ms;
    uint32_t mount_res;          /* FRESULT */
    uint32_t write_res;          /* FRESULT */
    uint32_t read_res;           /* FRESULT */
    uint32_t write_ok;
    uint32_t read_ok;
    uint32_t result_pass;
    uint32_t page;               /* 当前页面：1=基础，2=测速 */
    uint32_t run_count;
    uint32_t format_count;
    uint32_t format_res;
    uint32_t key_events;

    uint32_t bench_valid;        /* 写/读阶段均完成，吞吐数值有效 */
    uint32_t bench_mount_ok;
    uint32_t bench_mount_res;
    uint32_t bench_write_ok;
    uint32_t bench_read_ok;
    uint32_t bench_verify_ok;
    uint32_t bench_result_pass;
    uint32_t bench_file_bytes;
    uint32_t bench_write_cycles;
    uint32_t bench_read_cycles;
    uint32_t bench_write_ms;
    uint32_t bench_read_ms;
    uint32_t bench_write_kbps;
    uint32_t bench_read_kbps;
    uint32_t bench_run_count;
    uint32_t key_single_count;   /* 已消费 KEY_EVENT_SHORT 次数（切页） */
    uint32_t key_double_count;   /* 已消费 KEY_EVENT_DOUBLE 次数（当前页重跑，400ms 窗口） */
} sd_bench_report_t;

extern sd_bench_report_t g_sd_bench_report;

/**
 * @brief 调试器事件请求（写 RAM 标志 + resume 触发，禁止 gdb call 调阻塞函数）
 *        1=重跑基础测试，2=重跑 64KB 测速，3=格式化后重跑基础测试
 */
extern volatile uint32_t g_sd_bench_request;

/** @brief 初始化 TFT 并执行一次基础读写测试 */
void App_SD_Test_Init(void);

/** @brief 主循环任务：KEY1 短按切页 / 双击重跑当前页 / 长按格式化 */
void App_SD_Test_Task(void);

/** @brief 单独执行一次基础测试并刷新屏幕（页面 1） */
void App_SD_Test_Run(void);

/** @brief 执行一次 64KB 顺序写/读吞吐测速并刷新屏幕（页面 2） */
void App_SD_Test_RunBench(void);

/** @brief 长按 KEY1 触发：格式化 SD 卡后再执行基础测试 */
void App_SD_Test_FormatAndRun(void);

#endif /* __APP_SD_TEST_H__ */
