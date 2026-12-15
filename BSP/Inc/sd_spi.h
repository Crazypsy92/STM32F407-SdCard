/**
 * @file    sd_spi.h
 * @brief   SD/TF 卡 GPIO 模拟 SPI 驱动（STM32F407ZGT6）
 * @details 引脚完全按 LXB407ZG-P1 核心板 TF 卡座接线：
 *          SCK=PC12(SDIO_CLK), MOSI=PD2(SDIO_CMD),
 *          MISO=PC8(SDIO_D0), CS=PC11(SDIO_D3)。
 *          PC9/PC10(SDIO_D1/D2) 配置为上拉输入，SPI 模式下不使用。
 */
#ifndef __SD_SPI_H__
#define __SD_SPI_H__

#include "main.h"
#include <stdint.h>

typedef enum {
    SD_OK = 0,
    SD_ERR_TIMEOUT,
    SD_ERR_CMD,
    SD_ERR_RESPONSE,
    SD_ERR_CRC,
    SD_ERR_PARAM,
    SD_ERR_NOT_READY
} sd_status_t;

typedef enum {
    SD_TYPE_MMC = 0,
    SD_TYPE_V1 = 1,
    SD_TYPE_V2 = 2,
    SD_TYPE_V2HC = 4
} sd_card_type_t;

void SD_SPI_Init(void);
sd_status_t SD_Init(void);
void SD_SPI_SetSpeed(uint8_t fast);
sd_card_type_t SD_GetType(void);
uint32_t SD_GetSectorCount(void);
sd_status_t SD_ReadBlock(uint8_t *buf, uint32_t sector);
sd_status_t SD_WriteBlock(const uint8_t *buf, uint32_t sector);
sd_status_t SD_ReadBlocks(uint8_t *buf, uint32_t sector, uint32_t count);
sd_status_t SD_WriteBlocks(const uint8_t *buf, uint32_t sector, uint32_t count);

#endif /* __SD_SPI_H__ */
