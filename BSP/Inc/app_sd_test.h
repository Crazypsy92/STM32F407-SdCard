/**
 * @file    app_sd_test.h
 * @brief   SD 卡（GPIO 模拟 SPI）+ ST7789（硬件 SPI3）测试程序
 */
#ifndef __APP_SD_TEST_H__
#define __APP_SD_TEST_H__

/** @brief 初始化 TFT 并执行一次 SD 卡文件读写测试 */
void App_SD_Test_Init(void);

/** @brief 主循环任务：短按 KEY1(PA15) 重新执行测试 */
void App_SD_Test_Task(void);

/** @brief 单独执行一次测试并刷新屏幕 */
void App_SD_Test_Run(void);

/** @brief 长按 KEY1 触发：格式化 SD 卡后再执行测试 */
void App_SD_Test_FormatAndRun(void);

#endif /* __APP_SD_TEST_H__ */
