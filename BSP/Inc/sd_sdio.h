/**
 * @file    sd_sdio.h
 * @brief   SD/TF 卡硬件 SDIO 4-bit + DMA2 驱动（STM32F407ZGT6）
 * @details 引脚按 LXB407ZG-P1 核心板 TF 卡座接线（AF12）：
 *          D0~D3 = PC8~PC11，CLK = PC12，CMD = PD2，全部内部上拉。
 *          与 sd_spi.h 暴露同一套 SD_* 接口，供 diskio.c 编译期二选一。
 */
#ifndef __SD_SDIO_H__
#define __SD_SDIO_H__

#include "main.h"
#include "sd_types.h"

/** @brief 仅初始化 GPIO/SDIO 外设（不访问卡） */
void SD_SDIO_Init(void);

/** @brief 当前数据时钟频率（Hz），初始化完成前为 0 */
uint32_t SD_GetClockHz(void);

/** @brief 当前总线宽度（1 或 4），初始化完成前为 0 */
uint32_t SD_GetBusWidth(void);

/** @brief 完整初始化：CMD0/CMD8/ACMD41/CMD2/CMD3/CMD9/CMD7/CMD16/ACMD6 */
sd_status_t SD_Init(void);

sd_card_type_t SD_GetType(void);
uint32_t SD_GetSectorCount(void);
sd_status_t SD_ReadBlock(uint8_t *buf, uint32_t sector);
sd_status_t SD_WriteBlock(const uint8_t *buf, uint32_t sector);
sd_status_t SD_ReadBlocks(uint8_t *buf, uint32_t sector, uint32_t count);
sd_status_t SD_WriteBlocks(const uint8_t *buf, uint32_t sector, uint32_t count);

#endif /* __SD_SDIO_H__ */
