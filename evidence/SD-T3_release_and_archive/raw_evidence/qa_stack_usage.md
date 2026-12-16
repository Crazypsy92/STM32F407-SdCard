# SD-T3 -fstack-usage 栈占用核查（Release / -Os）

- 工具链：`arm-none-eabi-gcc 14.2.1`；`cmake/gcc-arm-none-eabi.cmake` 全局启用 `-fstack-usage`，.su 文件位于 `build/Release/CMakeFiles/SdCard.dir/`。
- 链接脚本：`_Min_Stack_Size = 0x2000`（8192 B），`_Min_Heap_Size = 0x200`（512 B）。
- 取证命令：`cat build/Release/CMakeFiles/SdCard.dir/<源文件>.su`，按栈字节数降序。

## 关键函数栈帧（单帧字节数，Release -Os）

| 文件 | 函数 | 栈字节 |
|---|---|---:|
| `BSP/Src/app_sd_test.c` | `App_SD_Test_Task` | 8 |
| `BSP/Src/app_sd_test.c` | `App_SD_Test_Init` | 8 |
| `BSP/Src/app_sd_test.c` | `App_SD_Test_Run` | 56 |
| `BSP/Src/app_sd_test.c` | `App_SD_Test_RunBench` | 56 |
| `BSP/Src/app_sd_test.c` | `App_SD_Test_FormatAndRun` | 48 |
| `BSP/Src/app_sd_test.c` | `format_card` | 536 |
| `BSP/Src/app_sd_test.c` | `draw_basic_page` | 72 |
| `BSP/Src/app_sd_test.c` | `draw_bench_page` | 88 |
| `BSP/Src/sd_sdio.c` | `SD_Init` | 48 |
| `BSP/Src/sd_sdio.c` | `sdio_transfer.constprop` | 48 |
| `BSP/Src/sd_sdio.c` | `sdio_xfer_checked` | 40 |
| `BSP/Src/sd_sdio.c` | `sdio_gpio_init` | 40 |
| `BSP/Src/sd_sdio.c` | `sdio_cmd.constprop` | 24 |
| `BSP/Src/sd_sdio.c` | `sdio_wait_dat0_high.constprop` | 16 |
| `BSP/Src/sd_sdio.c` | `sdio_dma_clear` | 0 |
| `BSP/Src/sd_sdio.c` | `SD_ReadBlocks` | 0 |
| `BSP/Src/sd_sdio.c` | `SD_WriteBlocks` | 0 |
| `BSP/Src/sd_sdio.c` | `SD_ReadBlock` | 0 |
| `BSP/Src/sd_sdio.c` | `SD_WriteBlock` | 0 |
| `FATFS/diskio.c` | `disk_initialize` | 8 |
| `FATFS/diskio.c` | `disk_read` | 8 |
| `FATFS/diskio.c` | `disk_write` | 8 |
| `FATFS/diskio.c` | `disk_ioctl` | 16 |
| `FATFS/diskio.c` | `disk_status` | 0 |
| `FATFS/diskio.c` | `disk_reset_status` | 0 |
| `FATFS/ff.c` | `f_rename` | 168 |
| `FATFS/ff.c` | `f_unlink` | 136 |
| `FATFS/ff.c` | `f_mkfs` | 104 |
| `FATFS/ff.c` | `f_mkdir` | 104 |
| `FATFS/ff.c` | `f_open` | 96 |
| `FATFS/ff.c` | `f_stat` | 72 |
| `FATFS/ff.c` | `f_read` | 64 |
| `FATFS/ff.c` | `f_write` | 56 |
| `FATFS/ff.c` | `f_getfree` | 56 |
| `FATFS/ff.c` | `follow_path` | 48 |

## 全工程单帧最大值（Release -Os 前 10）

| 栈字节 | 函数 | 文件 |
|---:|---|---|
| 536 | `format_card` | `build/Release/CMakeFiles/SdCard.dir/BSP/Src/app_sd_test.c.su` |
| 168 | `f_rename` | `build/Release/CMakeFiles/SdCard.dir/FATFS/ff.c.su` |
| 136 | `f_unlink` | `build/Release/CMakeFiles/SdCard.dir/FATFS/ff.c.su` |
| 104 | `f_mkfs` | `build/Release/CMakeFiles/SdCard.dir/FATFS/ff.c.su` |
| 104 | `f_mkdir` | `build/Release/CMakeFiles/SdCard.dir/FATFS/ff.c.su` |
| 96 | `f_open` | `build/Release/CMakeFiles/SdCard.dir/FATFS/ff.c.su` |
| 88 | `draw_bench_page` | `build/Release/CMakeFiles/SdCard.dir/BSP/Src/app_sd_test.c.su` |
| 80 | `ll_transfer` | `build/Release/CMakeFiles/SdCard.dir/BSP/Src/spi_stm32_ll.c.su` |
| 72 | `f_stat` | `build/Release/CMakeFiles/SdCard.dir/FATFS/ff.c.su` |
| 72 | `draw_basic_page` | `build/Release/CMakeFiles/SdCard.dir/BSP/Src/app_sd_test.c.su` |

## 结论
- 关键业务/驱动函数单帧：`App_SD_Test_Run` 56 B、`App_SD_Test_RunBench` 56 B、`App_SD_Test_FormatAndRun` 48 B、`sdio_transfer.constprop` 48 B、`sdio_xfer_checked` 40 B、`SD_Init` 48 B、`disk_read/disk_write` 8 B。
- 全工程最大单帧为 `format_card` 536 B（函数内局部 `BYTE work[512]` 擦除缓冲）；按 `main 16 B + App_SD_Test_Task 8 B + App_SD_Test_FormatAndRun 48 B + format_card 536 B + f_mkfs 104 B` 的代表性最深链合计约 712 B（再计少量 FatFs 内部函数仍 < 1 KB），远低于 8192 B 栈预算。
- 未发现栈溢出风险；`s_bench_buf`、`s_bounce` 等大缓冲均为静态数组而非栈上分配。
