#ifndef __FATFS_SYSTEM_H
#define __FATFS_SYSTEM_H

#include "ff.h"
#include "MyApplication.h"

const char* Get_FatFS_Error_Message(FRESULT res);

// SD卡状态检测
uint8_t SD_Card_Detected(void);
uint8_t SD_Card_Init(void);
void Check_Disk_Status(void);

// 文件系统管理
void FatFs_Init(void);
FRESULT FatFs_Mount(void);
FRESULT FatFs_Format(void);
void FatFs_Unmount(void);

// 文件操作
FRESULT File_CreateDir(const char *path);
FRESULT File_Delete(const char *path);
FRESULT File_Write(const char *path, const char *content, uint8_t mode);
FRESULT File_Read(const char *path, char *buffer, uint16_t buffer_size);
FRESULT File_GetInfo(const char *path, FILINFO *fno);
void Debug_File_Read(const char *path);

// 目录操作
FRESULT Dir_List(const char *path);
FRESULT Dir_Create(const char *path);
FRESULT Dir_Delete(const char *path);

// 工具函数
uint32_t Get_FreeSpace(void);
uint8_t File_Exists(const char *path);
void CleanCommand(char *command);
void ParseCommand(char *input, char *command, char *arg1, char *arg2);

// 测试函数
void SD_Card_Test_Basic(void);
void SD_Card_Test_FileOps(void);
void SD_Caer_Test_All(void);
void USART_Echo_Test(void);
void Improved_Interactive_Test(void);

void UART_RX_Queue_Init(void);
uint8_t UART_RX_DataAvailable(void);
int UART_RX_GetByte(void);
void UART_RX_PutByte(uint8_t data);
void UART_RX_ClearQueue(void);
uint8_t USART2_ReceiveCommand(char *buffer, uint16_t buffer_size, uint32_t timeout_ms);

#endif
