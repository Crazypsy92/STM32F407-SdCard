/**
 * @file    diskio.c
 * @brief   FatFS 磁盘接口，经 sd_backend.h 编译期绑定 SDIO 4-bit 或 GPIO 模拟 SPI 驱动
 */
#include "ff.h"
#include "diskio.h"
#include "sd_backend.h"
#include "delay.h"
#include <stddef.h>

static DSTATUS s_disk_status = STA_NOINIT;

/* 最近一次 SD_Init 的细粒度状态码（SD_OK=0），供上层观测 */
volatile int32_t g_sd_last_init_status = -1;

void disk_reset_status(void)
{
    s_disk_status = STA_NOINIT;
}

DSTATUS disk_status(BYTE pdrv)
{
    if (pdrv != 0U) {
        return STA_NOINIT;
    }
    return s_disk_status;
}

DSTATUS disk_initialize(BYTE pdrv)
{
    if (pdrv != 0U) {
        return STA_NOINIT;
    }
    if (s_disk_status == 0U) {
        return 0U;   /* 已初始化，避免 FatFs 每次挂载重复跑完整卡初始化 */
    }
    sd_status_t st = SD_Init();
    g_sd_last_init_status = (int32_t)st;
    if (st == SD_OK) {
        s_disk_status = 0U;
    } else {
        s_disk_status = STA_NOINIT;
    }
    return s_disk_status;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    if (pdrv != 0U) {
        return RES_PARERR;
    }
    if (buff == NULL || count == 0U) {
        return RES_PARERR;
    }
    if (s_disk_status & STA_NOINIT) {
        return RES_NOTRDY;
    }
    return (SD_ReadBlocks(buff, (uint32_t)sector, (uint32_t)count) == SD_OK) ? RES_OK : RES_ERROR;
}

#if FF_FS_READONLY == 0
DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
    if (pdrv != 0U) {
        return RES_PARERR;
    }
    if (buff == NULL || count == 0U) {
        return RES_PARERR;
    }
    if (s_disk_status & STA_NOINIT) {
        return RES_NOTRDY;
    }
    return (SD_WriteBlocks(buff, (uint32_t)sector, (uint32_t)count) == SD_OK) ? RES_OK : RES_ERROR;
}
#endif

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    if (pdrv != 0U) {
        return RES_PARERR;
    }
    if (s_disk_status & STA_NOINIT) {
        return RES_NOTRDY;
    }

    switch (cmd) {
        case CTRL_SYNC:
            return RES_OK;

        case GET_SECTOR_COUNT:
            if (buff == NULL) {
                return RES_PARERR;
            }
            *(DWORD *)buff = (DWORD)SD_GetSectorCount();
            return RES_OK;

        case GET_SECTOR_SIZE:
            if (buff == NULL) {
                return RES_PARERR;
            }
            *(WORD *)buff = 512U;
            return RES_OK;

        case GET_BLOCK_SIZE:
            if (buff == NULL) {
                return RES_PARERR;
            }
            *(DWORD *)buff = 1U;
            return RES_OK;

        default:
            return RES_PARERR;
    }
}

DWORD get_fattime(void)
{
    /* 固定时间：2025-01-01 00:00:00 */
    return ((DWORD)(2025U - 1980U) << 25) |
           ((DWORD)1U << 21) |
           ((DWORD)1U << 16);
}
