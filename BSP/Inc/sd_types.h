/**
 * @file    sd_types.h
 * @brief   SD 卡后端公共类型（Soft-SPI / 硬件 SDIO 共用）
 */
#ifndef __SD_TYPES_H__
#define __SD_TYPES_H__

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

#endif /* __SD_TYPES_H__ */
