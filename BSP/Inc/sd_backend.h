/**
 * @file    sd_backend.h
 * @brief   编译期选择 SD 卡后端（SD_USE_SDIO=1 硬件 SDIO，0 软件 SPI）
 * @details 因 TF 卡座直连 3V3 无供电开关，SPI 模式后不断电无法切回 SDIO，
 *          所以两种后端只做编译期切换，不做运行期热切。
 */
#ifndef __SD_BACKEND_H__
#define __SD_BACKEND_H__

#ifndef SD_USE_SDIO
#define SD_USE_SDIO 1
#endif

#if SD_USE_SDIO
#include "sd_sdio.h"
#define SD_BACKEND_ID          1U
#define SD_BACKEND_LABEL       "SDIO 4-bit"
#define SD_BACKEND_BUS_WIDTH() SD_GetBusWidth()
#define SD_BACKEND_CLOCK_HZ()  SD_GetClockHz()
#else
#include "sd_spi.h"
#define SD_BACKEND_ID          0U
#define SD_BACKEND_LABEL       "Soft-SPI"
#define SD_BACKEND_BUS_WIDTH() 1U
#define SD_BACKEND_CLOCK_HZ()  0U
#endif

#endif /* __SD_BACKEND_H__ */
