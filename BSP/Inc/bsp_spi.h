/**
 * @file    bsp_spi.h
 * @brief   板级硬件 SPI 总线接口（STM32F407ZGT6）
 * @details 当前工程只使用一条硬件 SPI：SPI3 驱动 ST7789 TFT。
 *          SD 卡使用独立的 GPIO 模拟 SPI（见 sd_spi.h），不占用硬件 SPI。
 */
#ifndef __BSP_SPI_H__
#define __BSP_SPI_H__

#include "spi_bus.h"

/** @brief 板级硬件 SPI 总线标识 */
typedef enum {
    BSP_SPI_BUS_3 = 0,   /* 唯一硬件 SPI：SPI3 -> ST7789 TFT */
    BSP_SPI_BUS_MAX
} bsp_spi_id_t;

/** @brief 获取指定 ID 的 SPI 抽象总线（按需惰性初始化对应硬件） */
spi_bus_t *BSP_SPI_GetBus(bsp_spi_id_t id);

/** @brief 获取硬件 SPI3 抽象总线（SCK=PB3, MOSI=PB5, AF6, 软件 NSS） */
spi_bus_t *BSP_SPI3_GetBus(void);

/** @brief 查询指定 SPI 总线是否已完成硬件初始化并处于就绪态 */
uint8_t BSP_SPI_IsBusActive(bsp_spi_id_t id);

/** @brief 重置板级 SPI 总线单例状态 */
void BSP_SPI_ResetBuses(void);

/** @brief 对指定总线执行硬件级异常恢复 */
int BSP_SPI_RecoverBus(spi_bus_t *bus);

/** @brief 板级 SPI3 恢复入口 */
int BSP_SPI3_Recover(void);

#endif /* __BSP_SPI_H__ */
