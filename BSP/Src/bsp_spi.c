/**
 * @file    bsp_spi.c
 * @brief   板级硬件 SPI 实现（STM32F407ZGT6 + LL）
 * @details 唯一硬件 SPI 为 SPI3，专用于 ST7789 TFT：
 *          SCK=PB3, MOSI=PB5, AF6；片选/DC/背光由 st7789_port.c 管理。
 *          SD 卡走 GPIO 模拟 SPI（sd_spi.c），与这里完全独立。
 */
#include "bsp_spi.h"
#include "spi_stm32_ll.h"
#include "main.h"
#include <string.h>

/* SPI3 在 APB1，PCLK1 = 42 MHz */
#define BSP_SPI3_PERIPH      SPI3
#define BSP_SPI3_PCLK_HZ     42000000U
#define BSP_SPI3_AF          LL_GPIO_AF_6

#define BSP_SPI3_SCK_PORT    GPIOB
#define BSP_SPI3_SCK_PIN     LL_GPIO_PIN_3
#define BSP_SPI3_MISO_PORT   GPIOB
#define BSP_SPI3_MISO_PIN    LL_GPIO_PIN_4
#define BSP_SPI3_MOSI_PORT   GPIOB
#define BSP_SPI3_MOSI_PIN    LL_GPIO_PIN_5

static const spi_stm32_ll_hw_t s_spi3_hw = {
    .periph         = BSP_SPI3_PERIPH,
    .pclk_hz        = BSP_SPI3_PCLK_HZ,
    .sck_port       = BSP_SPI3_SCK_PORT,
    .sck_pin        = BSP_SPI3_SCK_PIN,
    .miso_port      = BSP_SPI3_MISO_PORT,
    .miso_pin       = BSP_SPI3_MISO_PIN,
    .mosi_port      = BSP_SPI3_MOSI_PORT,
    .mosi_pin       = BSP_SPI3_MOSI_PIN,
    .gpio_af        = BSP_SPI3_AF,
    .dma            = NULL,   /* TFT 轮询发送即可，避免额外 DMA Stream 配置 */
    .dma_tx_stream  = 0U,
    .dma_rx_stream  = 0U,
    .dma_channel    = 0U,
};

static spi_stm32_ll_t s_spi3_instance;
static uint8_t s_spi3_inited = 0U;

uint8_t BSP_SPI_IsBusActive(bsp_spi_id_t id)
{
    return (id == BSP_SPI_BUS_3) ? s_spi3_inited : 0U;
}

spi_bus_t *BSP_SPI_GetBus(bsp_spi_id_t id)
{
    if (id != BSP_SPI_BUS_3) {
        return NULL;
    }
    if (!s_spi3_inited) {
        spi_stm32_ll_init(&s_spi3_instance, &s_spi3_hw);
        s_spi3_inited = 1U;
    }
    return spi_stm32_ll_bus(&s_spi3_instance);
}

spi_bus_t *BSP_SPI3_GetBus(void)
{
    return BSP_SPI_GetBus(BSP_SPI_BUS_3);
}

int BSP_SPI_RecoverBus(spi_bus_t *bus)
{
    if (bus == NULL || !s_spi3_inited) {
        return SPI_BUS_ERR_PARAM;
    }
    if (bus != spi_stm32_ll_bus(&s_spi3_instance)) {
        return SPI_BUS_ERR_PARAM;
    }
    return spi_stm32_ll_recover(&s_spi3_instance);
}

void BSP_SPI_ResetBuses(void)
{
    s_spi3_inited = 0U;
    memset(&s_spi3_instance, 0, sizeof(s_spi3_instance));
}

int BSP_SPI3_Recover(void)
{
    return BSP_SPI_RecoverBus(BSP_SPI3_GetBus());
}
