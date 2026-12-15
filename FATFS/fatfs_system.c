#include "MyApplication.h"

#include "ff.h"


static FATFS fs;  // 文件系统对象

// 在 fatfs_system.c 中添加错误信息函数
const char* Get_FatFS_Error_Message(FRESULT res)
{
    switch (res) {
        case FR_OK: return "OK";
        case FR_DISK_ERR: return "Disk error";
        case FR_INT_ERR: return "Internal error";
        case FR_NOT_READY: return "Drive not ready";
        case FR_NO_FILE: return "File not found";
        case FR_NO_PATH: return "Path not found";
        case FR_INVALID_NAME: return "Invalid file name";
        case FR_DENIED: return "Access denied";
        case FR_EXIST: return "File already exists";
        case FR_INVALID_OBJECT: return "Invalid object";
        case FR_WRITE_PROTECTED: return "Write protected";
        case FR_INVALID_DRIVE: return "Invalid drive";
        case FR_NOT_ENABLED: return "File system not mounted";
        case FR_NO_FILESYSTEM: return "No valid FAT volume";
        case FR_MKFS_ABORTED: return "MKFS aborted";
        case FR_TIMEOUT: return "Timeout";
        case FR_LOCKED: return "File locked";
        case FR_NOT_ENOUGH_CORE: return "Not enough memory";
        case FR_TOO_MANY_OPEN_FILES: return "Too many open files";
        case FR_INVALID_PARAMETER: return "Invalid parameter";
        default: return "Unknown error";
    }
}

// SD卡检测函数 - 简化实现，实际需要根据硬件修改
uint8_t SD_Card_Detected(void)
{
    // 这里需要根据你的硬件实现SD卡检测
    // 例如检查CD引脚电平
    return 1;  // 假设SD卡总是存在
}

// SD卡初始化
uint8_t SD_Card_Init(void)
{
    if (MSD_Init() == MSD_RESPONSE_NO_ERROR) {
        printf("SD Init OK\n");
        return 1;
    } else {
        printf("SD Init Failed\n");
        return 0;
    }
}

// FatFS初始化
void FatFs_Init(void)
{
    if (SD_Card_Detected()) {
        if (SD_Card_Init()) {
            FatFs_Mount();
        }
    }
}

// 挂载文件系统
FRESULT FatFs_Mount(void)
{
    FRESULT res = f_mount(&fs, "0:", 1);
    if (res == FR_OK) {
        printf("FatFS Mount OK\n");
    } else {
        printf("Mount Failed: %d\n", res);
    }
    return res;
}

// 格式化SD卡 - 修正版本
FRESULT FatFs_Format(void)
{
    BYTE work[FF_MAX_SS];
    FRESULT res;
    
    // 使用正确的 f_mkfs 参数格式
    // 参数说明: 路径, 选项, 分配单元大小, 工作缓冲区, 缓冲区大小
    // res = f_mkfs("0:", FM_ANY, 0, work, sizeof(work));
    res = f_mkfs("0:", NULL, work, sizeof(work));  /* NULL=使用默认参数 */
    
    if (res == FR_OK) {
        printf("Format OK\n");
    } else {
        printf("Format Failed: %d\n", res);
    }
    return res;
}

// 卸载文件系统
void FatFs_Unmount(void)
{
    f_mount(NULL, "0:", 0);
    printf("Unmounted\n");
}

// 检查磁盘状态
void Check_Disk_Status(void)
{
    DSTATUS status = disk_status(0);
    printf("Disk Status: 0x%02X\n", status);
    
    if (status & STA_NOINIT) {
        printf("⚠️ Disk not initialized\n");
    }
    if (status & STA_NODISK) {
        printf("⚠️ No disk in drive\n");
    }
    if (status & STA_PROTECT) {
        printf("⚠️ Disk write protected\n");
    }
    
    if (status == 0) {
        printf("✅ Disk status OK\n");
    }
}

// 改进的目录创建函数 如果有就不建了
FRESULT File_CreateDir(const char *path)
{
    FRESULT res = f_mkdir(path);
    
    switch (res) {
        case FR_OK:
            printf("✅ Dir Created: %s\n", path);
            break;
        case FR_EXIST:
            printf("⚠️ Dir Already Exists: %s\n", path);
            break;
        default:
            printf("❌ Create Dir Failed: %s, Error: %d\n", path, res);
            break;
    }
    
    return res;
}

// 改进的文件写入函数
FRESULT File_Write(const char *path, const char *content, uint8_t mode)
{
    FIL file;
    UINT bw;
    FRESULT res;
    
    if (mode == 0) {
        res = f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE);
    } else {
        res = f_open(&file, path, FA_WRITE | FA_OPEN_APPEND);
    }
    
    if (res == FR_OK) {
        res = f_write(&file, content, strlen(content), &bw);
        f_close(&file);
        
        if (res == FR_OK && bw == strlen(content)) {
            printf("Write OK: %s (%d bytes)\n", path, bw);
        } else {
            printf("❌ Write Failed: %s, Error: %d, Written: %d/%d bytes\n", 
                   path, res, bw, strlen(content));
        }
    } else {
        printf("❌ Open file failed: %s, Error: %d\n", path, res);
    }
    return res;
}

// 删除文件/目录
FRESULT File_Delete(const char *path)
{
    FRESULT res = f_unlink(path);
    if (res == FR_OK) {
        printf("Deleted: %s\n", path);
    }
    return res;
}

// 读取文件
// 修复的 File_Read 函数
FRESULT File_Read(const char *path, char *buffer, uint16_t buffer_size)
{
    // 输入验证
    if (path == NULL || buffer == NULL || buffer_size == 0) {
        printf("❌ Invalid parameters to File_Read\r\n");
        return FR_INVALID_PARAMETER;
    }
    
    printf("File_Read called with path: '%s'\r\n", path);
    
    // 检查磁盘状态，而不是重新挂载
    DSTATUS status = disk_status(0);
    if (status & STA_NOINIT) {
        printf("❌ Disk not initialized in File_Read\r\n");
        return FR_NOT_READY;
    }
    
    // 直接进行文件操作，假设文件系统已挂载
    FIL file;
    UINT bytes_read;
    
    printf("Attempting to open file...\r\n");
    FRESULT res = f_open(&file, path, FA_READ);
    
    if (res != FR_OK) {
        printf("❌ Cannot open file: %d (%s)\r\n", res, Get_FatFS_Error_Message(res));
        return res;
    }
    
    printf("✅ File opened successfully\r\n");
    
    // 读取文件内容
    res = f_read(&file, buffer, buffer_size - 1, &bytes_read);
    f_close(&file);
    
    if (res == FR_OK) {
        buffer[bytes_read] = '\0';
        printf("✅ Read successful: %d bytes\r\n", bytes_read);
        
        // 显示文件内容
        printf("\r\n📄 FILE CONTENT:\r\n");
        printf("═══════════════════════════════════════\r\n");
        printf("%s", buffer);
        if (bytes_read > 0 && buffer[bytes_read-1] != '\n') {
            printf("\r\n");
        }
        printf("═══════════════════════════════════════\r\n");
    } else {
        printf("❌ Read error: %d (%s)\r\n", res, Get_FatFS_Error_Message(res));
    }
    
    return res;
}


// 获取文件信息
FRESULT File_GetInfo(const char *path, FILINFO *fno)
{
    return f_stat(path, fno);
}

// 列出目录内容
FRESULT Dir_List(const char *path)
{
    DIR dir;
    FILINFO fno;
    FRESULT res = f_opendir(&dir, path);
    
    if (res == FR_OK) {
        printf("Directory: %s\n", path);
        printf("-------------------\n");
        
        while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0]) {
            if (fno.fattrib & AM_DIR) {
                printf("[DIR]  %s\n", fno.fname);
            } else {
                printf("[FILE] %s (%lu bytes)\n", fno.fname, fno.fsize);
            }
        }
        f_closedir(&dir);
        printf("-------------------\n");
    } else {
        printf("List Failed: %s\n", path);
    }
    return res;
}

// 创建目录
FRESULT Dir_Create(const char *path)
{
    return File_CreateDir(path);
}

// 删除目录
FRESULT Dir_Delete(const char *path)
{
    return File_Delete(path);
}

// 获取剩余空间
uint32_t Get_FreeSpace(void)
{
    FATFS *fs_ptr;
    DWORD free_clusters;
    FRESULT res = f_getfree("0:", &free_clusters, &fs_ptr);
    
    if (res == FR_OK) {
        uint32_t free_space = free_clusters * fs_ptr->csize * 512;  // 转换为字节
        printf("Free Space: %lu KB\n", free_space / 1024);
        return free_space;
    }
    return 0;
}

// 检查文件是否存在
uint8_t File_Exists(const char *path)
{
    FILINFO fno;
    return (f_stat(path, &fno) == FR_OK);
}

// SD卡基础测试
void SD_Card_Test_Basic(void)
{
    printf("=== SD Basic Test ===\n");
    
    if (!SD_Card_Detected()) {
        printf("SD Card not detected\n");
        return;
    }
    
    if (!SD_Card_Init()) {
        printf("SD Init failed\n");
        return;
    }
    
    if (FatFs_Mount() == FR_OK) {
        Get_FreeSpace();
        FatFs_Unmount();
    }
}

// 修复的文件读取函数
// 修复的文件读取函数
void Debug_File_Read(const char *path)
{
    printf("\r\n🔍 Attempting to read: %s\r\n", path);
    
    // 检查文件系统是否挂载 - 修改变量名避免冲突
    DSTATUS disk_status_value = disk_status(0);  // 修改变量名
    if (disk_status_value & STA_NOINIT) {
        printf("❌ Disk not initialized! Mounting filesystem...\r\n");
        if (FatFs_Mount() != FR_OK) {
            printf("❌ Mount failed!\r\n");
            return;
        }
    }
    
    FIL file;
    FRESULT res = f_open(&file, path, FA_READ);
    
    if (res != FR_OK) {
        printf("❌ Error opening file: %d (%s)\r\n", res, Get_FatFS_Error_Message(res));
        
        // 如果是无效文件名，检查文件名问题
        if (res == FR_INVALID_NAME) {
            printf("💡 File name issues:\r\n");
            printf("   - Check if path starts with '0:'\r\n");
            printf("   - Check for invalid characters\r\n");
            printf("   - Try short 8.3 format names\r\n");
            
            // 显示当前目录内容，帮助用户找到正确的文件名
            printf("\r\n📂 Current directory contents:\r\n");
            Dir_List("0:/");
        }
        
        return;
    }
    
    // 获取文件大小
    FSIZE_t file_size = f_size(&file);
    printf("✅ File opened successfully! Size: %lu bytes\r\n", file_size);
    
    // 读取文件内容
    char buffer[512];
    UINT bytes_read;
    
    res = f_read(&file, buffer, sizeof(buffer) - 1, &bytes_read);
    
    if (res == FR_OK) {
        buffer[bytes_read] = '\0';  // 确保字符串结束
        
        printf("\r\n📄 FILE CONTENT:\r\n");
        printf("═══════════════════════════════════════\r\n");
        printf("%s", buffer);
        printf("\r\n═══════════════════════════════════════\r\n");
        printf("📏 Bytes read: %d\r\n", bytes_read);
    } else {
        printf("❌ Read error: %d (%s)\r\n", res, Get_FatFS_Error_Message(res));
    }
    
    f_close(&file);
}

// SD卡文件操作测试
void SD_Card_Test_FileOps(void)
{
    printf("=== SD File Test ===\n");
    
    if (FatFs_Mount() != FR_OK) {
        return;
    }
    
    // 测试创建目录
    File_CreateDir("0:/test");
    
    // 测试写入文件
    File_Write("0:/test/hello.txt", "Hello SD Card!\n", 0);
    
    // 测试读取文件
    char buffer[64];
    File_Read("0:/test/hello.txt", buffer, sizeof(buffer));
    printf("Content: %s", buffer);
    
    // 测试目录列表
    Dir_List("0:/test");
    
    // 测试文件信息
    FILINFO fno;
    if (File_GetInfo("0:/test/hello.txt", &fno) == FR_OK) {
        printf("File size: %lu bytes\n", fno.fsize);
    }
    
    FatFs_Unmount();
}

void SD_Caer_Test_All(void){
          // 1. 初始化文件系统
      printf("\r\n1. Initializing SD Card...\r\n");
      FatFs_Init();
      
      // 2. 基础测试
      printf("\r\n2. Basic SD Card Test...\r\n");
      SD_Card_Test_Basic();
      LL_mDelay(500);
      
      // 3. 文件操作测试
      printf("\r\n3. File Operations Test...\r\n");
      SD_Card_Test_FileOps();
      LL_mDelay(500);
      
      // 4. 详细功能测试
      printf("\r\n4. Detailed Function Tests...\r\n");
      
      // 挂载文件系统
      if (FatFs_Mount() == FR_OK) {
        
        // 测试1: 创建多个目录
        printf("\r\n--- Creating Directories ---\r\n");
        File_CreateDir("0:/documents");
        File_CreateDir("0:/pictures");
        File_CreateDir("0:/documents/text");
        
        // 测试2: 在不同目录创建文件
        printf("\r\n--- Creating Files ---\r\n");
        File_Write("0:/readme.txt", "This is a test file.\r\n", 0);
        File_Write("0:/documents/note.txt", "Document content here.\r\n", 0);
        File_Write("0:/documents/text/data.txt", "Nested folder data.\r\n", 0);
        
        // 测试3: 追加内容到文件
        printf("\r\n--- Appending to Files ---\r\n");
        File_Write("0:/readme.txt", "Appended line.\r\n", 1);
        
        // 测试4: 列出根目录
        printf("\r\n--- Root Directory Listing ---\r\n");
        Dir_List("0:/");
        
        // 测试5: 列出documents目录
        printf("\r\n--- Documents Directory Listing ---\r\n");
        Dir_List("0:/documents");
        
        // 测试6: 读取文件内容
        printf("\r\n--- Reading Files ---\r\n");
        char buffer[128];
        File_Read("0:/readme.txt", buffer, sizeof(buffer));
        File_Read("0:/documents/note.txt", buffer, sizeof(buffer));
        
        // 测试7: 检查文件信息
        printf("\r\n--- File Information ---\r\n");
        FILINFO fno;
        if (File_GetInfo("0:/readme.txt", &fno) == FR_OK) {
            printf("readme.txt size: %lu bytes\r\n", fno.fsize);
        }
        
        // 测试8: 检查剩余空间
        printf("\r\n--- Free Space Check ---\r\n");
        Get_FreeSpace();
        
        // 测试9: 检查文件是否存在
        printf("\r\n--- File Existence Check ---\r\n");
        if (File_Exists("0:/readme.txt")) {
            printf("readme.txt exists\r\n");
        }
        if (!File_Exists("0:/nonexistent.txt")) {
            printf("nonexistent.txt does not exist\r\n");
        }
        
        // 测试10: 删除文件
        printf("\r\n--- File Deletion ---\r\n");
        File_Delete("0:/documents/note.txt");
        
        // 再次列出目录确认删除
        printf("\r\n--- Documents Directory After Deletion ---\r\n");
        Dir_List("0:/documents");
        
        // 卸载文件系统
        FatFs_Unmount();
    }
    
    printf("\r\n=== All Tests Completed ===\r\n");
}


// 简单的串口回显测试
void USART_Echo_Test(void)
{
    printf("\r\n=== USART Echo Test ===\r\n");
    printf("Type something and press Enter. Type 'exit' to quit.\r\n");
    
    char input[64];
    
    while (1) {
        printf("Echo> ");
        
        if (USART2_ReceiveCommand(input, sizeof(input), 5000)) {
            printf("You typed: %s\r\n", input);
            
            if (strcmp(input, "exit") == 0) {
                printf("Exiting echo test.\r\n");
                break;
            }
        } else {
            printf("\r\nTimeout, no input received.\r\n");
        }
    }
}

// 基本的文件系统交互测试
// 改进的交互测试函数
void Improved_Interactive_Test(void)
{
    printf("\r\n=== Improved File System Interactive Test ===\r\n");
    printf("Commands:\r\n");
    printf("  list [path]     - List directory (default: root)\r\n");
    printf("  mkdir <name>    - Create directory\r\n");
    printf("  write <file> <text> - Write text to file\r\n");
    printf("  read <file>     - Read file content\r\n");
    printf("  del <file>      - Delete file or directory\r\n");
    printf("  space           - Show free space\r\n");
    printf("  info <file>     - Show file information\r\n");
    printf("  exists <file>   - Check if file/dir exists\r\n");
    printf("  help            - Show this help\r\n");
    printf("  exit            - Exit interactive mode\r\n");
    printf("\r\nNote: Commands are case-insensitive, spaces are ignored.\r\n");
    
    char input[128];
    char command[32], arg1[64], arg2[64];
    
    // 挂载文件系统
    if (FatFs_Mount() != FR_OK) {
        printf("❌ Mount failed, cannot continue.\r\n");
        return;
    }
    
    while (1) {
        printf("\r\nFS> ");
        
        if (USART2_ReceiveCommand(input, sizeof(input), 15000)) {
            // 解析命令
            ParseCommand(input, command, arg1, arg2);
            
            // 转换为小写，使命令不区分大小写
            for (char *p = command; *p; p++) *p = tolower(*p);
            
            // 处理命令
            if (strlen(command) == 0) {
                // 空命令，不做任何事
                continue;
            }
            else if (strcmp(command, "exit") == 0) {
                printf("Exiting interactive mode.\r\n");
                break;
            }
            else if (strcmp(command, "help") == 0) {
                printf("\r\nAvailable commands:\r\n");
                printf("  list [path]     - List directory (default: root)\r\n");
                printf("  mkdir <name>    - Create directory\r\n");
                printf("  write <file> <text> - Write text to file\r\n");
                printf("  read <file>     - Read file content\r\n");
                printf("  del <file>      - Delete file or directory\r\n");
                printf("  space           - Show free space\r\n");
                printf("  info <file>     - Show file information\r\n");
                printf("  exists <file>   - Check if file/dir exists\r\n");
                printf("  help            - Show this help\r\n");
                printf("  exit            - Exit interactive mode\r\n");
            }
            else if (strcmp(command, "list") == 0) {
                if (strlen(arg1) > 0) {
                    Dir_List(arg1);
                } else {
                    Dir_List("0:/");
                }
            }
            else if (strcmp(command, "mkdir") == 0) {
                if (strlen(arg1) > 0) {
                    char full_path[64];
                    // 如果参数不是完整路径，添加0:/
                    if (strncmp(arg1, "0:", 2) != 0) {
                        snprintf(full_path, sizeof(full_path), "0:/%s", arg1);
                    } else {
                        strcpy(full_path, arg1);
                    }
                    File_CreateDir(full_path);
                } else {
                    printf("Usage: mkdir <directory_name>\r\n");
                }
            }
            else if (strcmp(command, "write") == 0) {
                if (strlen(arg1) > 0 && strlen(arg2) > 0) {
                    char full_path[64];
                    if (strncmp(arg1, "0:", 2) != 0) {
                        snprintf(full_path, sizeof(full_path), "0:/%s", arg1);
                    } else {
                        strcpy(full_path, arg1);
                    }
                    File_Write(full_path, arg2, 0);
                } else {
                    printf("Usage: write <filename> <text>\r\n");
                }
            }
            else if (strcmp(command, "read") == 0) {
                if (strlen(arg1) > 0) {
                    char full_path[64];
                    if (strncmp(arg1, "0:", 2) != 0) {
                        snprintf(full_path, sizeof(full_path), "0:/%s", arg1);
                    } else {
                        strcpy(full_path, arg1);
                    }
                    char buffer[256];
                    File_Read(full_path, buffer, sizeof(buffer));
                } else {
                    printf("Usage: read <filename>\r\n");
                }
            }


            else if (strcmp(command, "del") == 0 || strcmp(command, "rm") == 0) {
                if (strlen(arg1) > 0) {
                    char full_path[64];
                    if (strncmp(arg1, "0:", 2) != 0) {
                        snprintf(full_path, sizeof(full_path), "0:/%s", arg1);
                    } else {
                        strcpy(full_path, arg1);
                    }
                    File_Delete(full_path);
                } else {
                    printf("Usage: del <filename>\r\n");
                }
            }
            else if (strcmp(command, "space") == 0) {
                Get_FreeSpace();
            }
            else if (strcmp(command, "info") == 0) {
                if (strlen(arg1) > 0) {
                    char full_path[64];
                    if (strncmp(arg1, "0:", 2) != 0) {
                        snprintf(full_path, sizeof(full_path), "0:/%s", arg1);
                    } else {
                        strcpy(full_path, arg1);
                    }
                    FILINFO fno;
                    if (File_GetInfo(full_path, &fno) == FR_OK) {
                        printf("File: %s\r\n", arg1);
                        printf("Size: %lu bytes\r\n", fno.fsize);
                        printf("Attributes: ");
                        if (fno.fattrib & AM_DIR) printf("DIR ");
                        if (fno.fattrib & AM_RDO) printf("READ_ONLY ");
                        if (fno.fattrib & AM_HID) printf("HIDDEN ");
                        if (fno.fattrib & AM_SYS) printf("SYSTEM ");
                        if (fno.fattrib & AM_ARC) printf("ARCHIVE ");
                        printf("\r\n");
                    }
                } else {
                    printf("Usage: info <filename>\r\n");
                }
            }
            else if (strcmp(command, "exists") == 0) {
                if (strlen(arg1) > 0) {
                    char full_path[64];
                    if (strncmp(arg1, "0:", 2) != 0) {
                        snprintf(full_path, sizeof(full_path), "0:/%s", arg1);
                    } else {
                        strcpy(full_path, arg1);
                    }
                    if (File_Exists(full_path)) {
                        printf("✅ %s exists\r\n", arg1);
                    } else {
                        printf("❌ %s does not exist\r\n", arg1);
                    }
                } else {
                    printf("Usage: exists <filename>\r\n");
                }
            }
            else {
                printf("Unknown command: '%s'\r\n", command);
                printf("Type 'help' for available commands.\r\n");
            }
        } else {
            printf("\r\nNo input received.\r\n");
        }
    }
    
    // 卸载文件系统
    FatFs_Unmount();
}

/* 串口环形打印 */
#define RX_BUFFER_SIZE 128  // 缓冲区大小

// 环形队列结构
static struct {
    uint8_t buffer[RX_BUFFER_SIZE];
    volatile uint16_t head;  // 写指针（中断修改）
    volatile uint16_t tail;  // 读指针（主程序修改）
    volatile uint8_t overflow; // 溢出标志
} uart_rx_queue = {0};

// 初始化环形队列
void UART_RX_Queue_Init(void)
{
    uart_rx_queue.head = 0;
    uart_rx_queue.tail = 0;
    uart_rx_queue.overflow = 0;
}

// 检查队列中是否有数据
uint8_t UART_RX_DataAvailable(void)
{
    return (uart_rx_queue.head != uart_rx_queue.tail);
}

// 从队列读取一个字节（主程序调用）
int UART_RX_GetByte(void)
{
    // 检查队列是否为空
    if (uart_rx_queue.head == uart_rx_queue.tail) {
        return -1;
    }
    
    // 读取数据
    uint8_t data = uart_rx_queue.buffer[uart_rx_queue.tail];
    uart_rx_queue.tail = (uart_rx_queue.tail + 1) % RX_BUFFER_SIZE;
    
    return data;
}

// 向队列写入一个字节（中断服务程序调用）
void UART_RX_PutByte(uint8_t data)
{
    uint16_t next_head = (uart_rx_queue.head + 1) % RX_BUFFER_SIZE;
    
    // 检查队列是否已满
    if (next_head == uart_rx_queue.tail) {
        uart_rx_queue.overflow = 1;  // 设置溢出标志
        return;
    }
    
    // 写入数据
    uart_rx_queue.buffer[uart_rx_queue.head] = data;
    uart_rx_queue.head = next_head;
}

// 清空队列
void UART_RX_ClearQueue(void)
{
    uart_rx_queue.head = 0;
    uart_rx_queue.tail = 0;
    uart_rx_queue.overflow = 0;
}

// 改进的串口接收函数，更好的命令处理
uint8_t USART2_ReceiveCommand(char *buffer, uint16_t buffer_size, uint32_t timeout_ms)
{
    uint16_t index = 0;
    uint32_t start_time = GetTick();
    int received_char;
    uint8_t got_cr = 0;  // 是否收到回车
    
    // 清空缓冲区
    memset(buffer, 0, buffer_size);
    
    while (index < buffer_size - 1) {
        // 检查超时
        if ((GetTick() - start_time) > timeout_ms) {
            if (index > 0) {
                buffer[index] = '\0';
                return 1;  // 超时但有内容，返回接收到的内容
            }
            return 0;  // 超时且无内容
        }
        
        // 从环形队列获取字符
        received_char = UART_RX_GetByte();
        if (received_char != -1) {
            // 回显字符
            LL_USART_TransmitData8(USART2, (uint8_t)received_char);
            
            // 处理回车和换行
            if (received_char == '\r') {
                got_cr = 1;
                buffer[index] = '\0';
                printf("\r\n");
                return 1;
            }
            else if (received_char == '\n') {
                if (got_cr) {
                    // 如果已经收到回车，忽略这个换行
                    continue;
                } else {
                    buffer[index] = '\0';
                    printf("\r\n");
                    return 1;
                }
            }
            // 处理退格和删除
            else if (received_char == 8 || received_char == 127) {
                if (index > 0) {
                    index--;
                    printf(" \b");  // 擦除上一个字符
                }
            }
            // 处理普通字符
            else if (received_char >= 32 && received_char <= 126) {  // 可打印字符
                buffer[index++] = (char)received_char;
            }
            // 其他控制字符忽略
        }
        
        LL_mDelay(1);
    }
    
    // 缓冲区已满
    buffer[buffer_size - 1] = '\0';
    return 1;
}

// 清理命令字符串（去除前后空格等）
void CleanCommand(char *command)
{
    char *src = command;
    char *dst = command;
    int in_space = 0;
    
    // 跳过前导空格
    while (*src == ' ') src++;
    
    // 复制并合并多个空格
    while (*src) {
        if (*src == ' ') {
            if (!in_space) {
                *dst++ = ' ';
                in_space = 1;
            }
        } else {
            *dst++ = *src;
            in_space = 0;
        }
        src++;
    }
    
    // 去除尾部空格
    if (dst > command && *(dst-1) == ' ') {
        dst--;
    }
    
    *dst = '\0';
}

// 改进的命令解析函数
void ParseCommand(char *input, char *command, char *arg1, char *arg2)
{
    // 初始化参数
    command[0] = '\0';
    arg1[0] = '\0';
    arg2[0] = '\0';
    
    // 清理输入字符串
    CleanCommand(input);
    
    if (strlen(input) == 0) {
        return;  // 空命令
    }
    
    // 解析命令和参数
    char *token = strtok(input, " ");
    if (token) {
        strcpy(command, token);
        
        token = strtok(NULL, " ");
        if (token) {
            strcpy(arg1, token);
            
            token = strtok(NULL, "");
            if (token) {
                // 剩余部分作为第二个参数
                strcpy(arg2, token);
            }
        }
    }
}
