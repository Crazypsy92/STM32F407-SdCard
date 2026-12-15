#ifndef _DISKIO_DEFINED
#define _DISKIO_DEFINED

#ifdef __cplusplus
extern "C" {
#endif

#include "ff.h"

/* Status of Disk Functions */
typedef BYTE	DSTATUS;

/* Results of Disk Functions */
typedef enum {
	RES_OK = 0,		/* 0: Successful */
	RES_ERROR,		/* 1: R/W Error */
	RES_WRPRT,		/* 2: Write Protected */
	RES_NOTRDY,		/* 3: Not Ready */
	RES_PARERR		/* 4: Invalid Parameter */
} DRESULT;

/* 定义物理驱动器编号 */
#define DEV_SD		0	/* SD卡映射到物理驱动器0 */

/* Disk Status Bits (DSTATUS) */
#define STA_NOINIT		0x01	/* 驱动器未初始化 */
#define STA_NODISK		0x02	/* 驱动器中无介质 */
#define STA_PROTECT		0x04	/* 写保护 */

/* Command code for disk_ioctrl function */
#define CTRL_SYNC			0	/* 完成挂起的写入过程 */
#define GET_SECTOR_COUNT	1	/* 获取介质大小 */
#define GET_SECTOR_SIZE		2	/* 获取扇区大小 */
#define GET_BLOCK_SIZE		3	/* 获取擦除块大小 */
#define CTRL_TRIM			4	/* 通知设备不再使用扇区块上的数据 */

/* 函数声明 */
DSTATUS disk_initialize (BYTE pdrv);
void disk_reset_status (void);
extern volatile int32_t g_sd_last_init_status;
DSTATUS disk_status (BYTE pdrv);
DRESULT disk_read (BYTE pdrv, BYTE* buff, LBA_t sector, UINT count);
DRESULT disk_write (BYTE pdrv, const BYTE* buff, LBA_t sector, UINT count);
DRESULT disk_ioctl (BYTE pdrv, BYTE cmd, void* buff);

DWORD get_fattime (void);

#ifdef __cplusplus
}
#endif

#endif
