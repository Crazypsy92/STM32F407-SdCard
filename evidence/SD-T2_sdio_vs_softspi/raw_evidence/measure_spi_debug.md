# SD-T2 软 SPI 基线测速（Debug 构建，SPI 模式卡）

- 记录时间：2026-12-15（Asia/Shanghai）
- 复现命令：

```bash
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/spi_Debug/SdCard.elf verify reset exit"
# 等固件完成基础测试后，单次 GDB 会话：硬件断点 App_SD_Test_Task -> 写 g_sd_bench_request=2 -> 继续到下一断点 -> 只读 g_sd_bench_report，最后 monitor resume + detach
gdb-multiarch -q -batch -x /tmp/sd_t2_gdb.gdb build/spi_Debug/SdCard.elf
```

## 原始输出

```text
0x08006c18 in App_SD_Test_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c:549
549	    uint32_t req = g_sd_bench_request;
Breakpoint 1 at 0x8006c16: file /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c, line 549.
Note: automatically using hardware breakpoints for read-only addresses.

Program received signal SIGINT, Interrupt.
App_SD_Test_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c:549
549	    uint32_t req = g_sd_bench_request;
halted: PC: 0x08006c18

Breakpoint 1, App_SD_Test_Task () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/app_sd_test.c:549
549	    uint32_t req = g_sd_bench_request;
=== SD_T2_REPORT_BEGIN ===
$1 = {magic = 0x53444232, backend_id = 0x0, bus_width = 0x1, clock_hz = 0x0, sd_init_res = 0x0, dstat = 0x0, card_type = 0x4, sector_count = 0x1d4c000, init_cycles = 0x1e484b, init_ms = 0xc, mount_res = 0x0, write_res = 0x0, read_res = 0x0, write_ok = 0x1, read_ok = 0x1, result_pass = 0x1, page = 0x2, run_count = 0x1, format_count = 0x0, format_res = 0x0, key_events = 0x0, bench_valid = 0x1, bench_mount_ok = 0x1, bench_mount_res = 0x0, bench_write_ok = 0x1, bench_read_ok = 0x1, bench_verify_ok = 0x1, bench_result_pass = 0x1, bench_file_bytes = 0x10000, bench_write_cycles = 0xd11a759, bench_read_cycles = 0xb95033f, bench_write_ms = 0x519, bench_read_ms = 0x485, bench_write_kbps = 0x31, bench_read_kbps = 0x37, bench_run_count = 0x1}
0x200004a0 <g_sd_bench_report>:	0x53444232	0x00000000	0x00000001	0x00000000
0x200004b0 <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200004c0 <g_sd_bench_report+32>:	0x001e484b	0x0000000c	0x00000000	0x00000000
0x200004d0 <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
0x200004e0 <g_sd_bench_report+64>:	0x00000002	0x00000001	0x00000000	0x00000000
0x200004f0 <g_sd_bench_report+80>:	0x00000000	0x00000001	0x00000001	0x00000000
0x20000500 <g_sd_bench_report+96>:	0x00000001	0x00000001	0x00000001	0x00000001
0x20000510 <g_sd_bench_report+112>:	0x00010000	0x0d11a759	0x0b95033f	0x00000519
0x20000520 <g_sd_bench_report+128>:	0x00000485	0x00000031
=== SD_T2_REPORT_END ===
[Inferior 1 (Remote target) detached]
```
