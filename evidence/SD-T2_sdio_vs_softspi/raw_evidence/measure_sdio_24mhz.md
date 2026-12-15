# SD-T2 硬件 SDIO 24 MHz 变体测速（调试插桩构建，CLKDIV=0）

- 记录时间：2026-12-15（Asia/Shanghai）
- 复现命令：

```bash
cmake -S . -B build/sdio24_Debug -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Debug -DSD_USE_SDIO=ON -DSD_SDIO_CLK_DIV=0
cmake --build build/sdio24_Debug
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/sdio24_Debug/SdCard.elf verify reset exit"
gdb-multiarch -q -batch -x /tmp/sd_t2_gdb_sdio4.gdb build/sdio24_Debug/SdCard.elf
```

## 原始输出

```text
main () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/Core/Src/main.c:117
117	    App_SD_Test_Task();  /* 短按 PA15 重新执行 SD 卡测试 */
Breakpoint 1 at 0x8006bca: file /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c, line 549.
Note: automatically using hardware breakpoints for read-only addresses.

Program received signal SIGINT, Interrupt.
App_SD_Test_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c:549
549	    uint32_t req = g_sd_bench_request;
=== SDIO_BASIC_REPORT_BEGIN ===
$1 = {magic = 0x53444232, backend_id = 0x1, bus_width = 0x0, clock_hz = 0x0, sd_init_res = 0x0, dstat = 0x0, card_type = 0x4, sector_count = 0x1d4c000, init_cycles = 0x1b1823, init_ms = 0xb, mount_res = 0x0, write_res = 0x0, read_res = 0x0, write_ok = 0x1, read_ok = 0x1, result_pass = 0x1, page = 0x1, run_count = 0x1, format_count = 0x0, format_res = 0x0, key_events = 0x0, bench_valid = 0x0, bench_mount_ok = 0x0, bench_mount_res = 0x0, bench_write_ok = 0x0, bench_read_ok = 0x0, bench_verify_ok = 0x0, bench_result_pass = 0x0, bench_file_bytes = 0x0, bench_write_cycles = 0x0, bench_read_cycles = 0x0, bench_write_ms = 0x0, bench_read_ms = 0x0, bench_write_kbps = 0x0, bench_read_kbps = 0x0, bench_run_count = 0x0}
=== XFER_DBG ===
0x20001c90 <g_sd_xfer_dbg>:	0x00000011	0x00000200	0x20001a50	0x00000000
0x20001ca0 <g_sd_xfer_dbg+16>:	0x00000000	0x00000500	0x00000020	0x0000ff7f
0x20001cb0 <g_sd_xfer_dbg+32>:	0x00000000	0x00000000	0x08000000	0x00000000
0x20001cc0 <g_sd_xfer_dbg+48>:	0x00000000	0x00000000	0x00000000	0x00000000
=== SDIO_BASIC_REPORT_END ===
halted: PC: 0x08006bcc

Breakpoint 1, App_SD_Test_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c:549
549	    uint32_t req = g_sd_bench_request;
=== SDIO_BENCH_REPORT_BEGIN ===
$2 = {magic = 0x53444232, backend_id = 0x1, bus_width = 0x4, clock_hz = 0x16e3600, sd_init_res = 0x0, dstat = 0x0, card_type = 0x4, sector_count = 0x1d4c000, init_cycles = 0x1b1823, init_ms = 0xb, mount_res = 0x0, write_res = 0x0, read_res = 0x0, write_ok = 0x1, read_ok = 0x1, result_pass = 0x1, page = 0x2, run_count = 0x1, format_count = 0x0, format_res = 0x0, key_events = 0x0, bench_valid = 0x1, bench_mount_ok = 0x1, bench_mount_res = 0x0, bench_write_ok = 0x1, bench_read_ok = 0x1, bench_verify_ok = 0x1, bench_result_pass = 0x1, bench_file_bytes = 0x10000, bench_write_cycles = 0x41965d, bench_read_cycles = 0x16cebd, bench_write_ms = 0x1a, bench_read_ms = 0x9, bench_write_kbps = 0x9c5, bench_read_kbps = 0x1c19, bench_run_count = 0x1}
=== XFER_DBG2 ===
0x20001c90 <g_sd_xfer_dbg>:	0x00000012	0x00001000	0x20000a20	0x00000001
0x20001ca0 <g_sd_xfer_dbg+16>:	0x00000000	0x00000500	0x00000020	0x0000fbff
0x20001cb0 <g_sd_xfer_dbg+32>:	0x00000000	0x00000000	0x08000000	0x00000000
0x20001cc0 <g_sd_xfer_dbg+48>:	0x00000000	0x00000000	0x00000000	0x00000000
=== SDIO_BENCH_REPORT_END ===
[Inferior 1 (Remote target) detached]
```
