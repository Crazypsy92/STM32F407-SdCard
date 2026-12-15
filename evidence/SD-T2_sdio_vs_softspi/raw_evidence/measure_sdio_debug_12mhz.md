# SD-T2 硬件 SDIO 4-bit + DMA 测速（最终 Debug 构建，12 MHz）

- 记录时间：2026-12-15（Asia/Shanghai）
- 复现命令：

```bash
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/Debug/SdCard.elf verify reset exit"
gdb-multiarch -q -batch -x /tmp/sd_t2_gdb_final_sdio.gdb build/Debug/SdCard.elf
```

## 原始输出

```text
KEY_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/key_port.c:179
179	{
Breakpoint 1 at 0x8006bca: file /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c, line 549.
Note: automatically using hardware breakpoints for read-only addresses.

Program received signal SIGINT, Interrupt.
App_SD_Test_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c:549
549	    uint32_t req = g_sd_bench_request;
=== SDIO_BASIC_REPORT_BEGIN ===
$1 = {magic = 0x53444232, backend_id = 0x1, bus_width = 0x0, clock_hz = 0x0, sd_init_res = 0x0, dstat = 0x0, card_type = 0x4, sector_count = 0x1d4c000, init_cycles = 0x1b1838, init_ms = 0xb, mount_res = 0x0, write_res = 0x0, read_res = 0x0, write_ok = 0x1, read_ok = 0x1, result_pass = 0x1, page = 0x1, run_count = 0x1, format_count = 0x0, format_res = 0x0, key_events = 0x0, bench_valid = 0x0, bench_mount_ok = 0x0, bench_mount_res = 0x0, bench_write_ok = 0x0, bench_read_ok = 0x0, bench_verify_ok = 0x0, bench_result_pass = 0x0, bench_file_bytes = 0x0, bench_write_cycles = 0x0, bench_read_cycles = 0x0, bench_write_ms = 0x0, bench_read_ms = 0x0, bench_write_kbps = 0x0, bench_read_kbps = 0x0, bench_run_count = 0x0}
=== SDIO_BASIC_REPORT_END ===
halted: PC: 0x08006bcc

Breakpoint 1, App_SD_Test_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c:549
549	    uint32_t req = g_sd_bench_request;
=== SDIO_BENCH_REPORT_BEGIN ===
$2 = {magic = 0x53444232, backend_id = 0x1, bus_width = 0x4, clock_hz = 0xb71b00, sd_init_res = 0x0, dstat = 0x0, card_type = 0x4, sector_count = 0x1d4c000, init_cycles = 0x1b1838, init_ms = 0xb, mount_res = 0x0, write_res = 0x0, read_res = 0x0, write_ok = 0x1, read_ok = 0x1, result_pass = 0x1, page = 0x2, run_count = 0x1, format_count = 0x0, format_res = 0x0, key_events = 0x0, bench_valid = 0x1, bench_mount_ok = 0x1, bench_mount_res = 0x0, bench_write_ok = 0x1, bench_read_ok = 0x1, bench_verify_ok = 0x1, bench_result_pass = 0x1, bench_file_bytes = 0x10000, bench_write_cycles = 0x48c7a7, bench_read_cycles = 0x254a76, bench_write_ms = 0x1c, bench_read_ms = 0xf, bench_write_kbps = 0x8ce, bench_read_kbps = 0x112f, bench_run_count = 0x1}
=== SDIO_BENCH_REPORT_END ===
[Inferior 1 (Remote target) detached]
```
