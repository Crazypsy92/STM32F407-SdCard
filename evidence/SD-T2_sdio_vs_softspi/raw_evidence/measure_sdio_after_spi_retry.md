# SD-T2 再烧回 SDIO 后初始化失败（卡未退出 SPI/异常模式，待断电）

- 记录时间：2026-12-15（Asia/Shanghai）
- 复现命令：

```bash
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/Debug/SdCard.elf verify reset exit"
gdb-multiarch -q -batch -x /tmp/sd_t2_gdb_final_read.gdb build/Debug/SdCard.elf
```

## 原始输出

```text
0x08005bc6 in KEY_GetEvent () at /home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/BSP/Src/key_port.c:197
197	    } else if (s_pending_bits & KEY_BIT_DOUBLE) {
=== FINAL_REPORT_BEGIN ===
$1 = {magic = 0x53444232, backend_id = 0x1, bus_width = 0x0, clock_hz = 0x0, sd_init_res = 0x1, dstat = 0x1, card_type = 0x0, sector_count = 0x0, init_cycles = 0xd9127, init_ms = 0x5, mount_res = 0x3, write_res = 0x0, read_res = 0x0, write_ok = 0x0, read_ok = 0x0, result_pass = 0x0, page = 0x1, run_count = 0x1, format_count = 0x0, format_res = 0x0, key_events = 0x0, bench_valid = 0x0, bench_mount_ok = 0x0, bench_mount_res = 0x0, bench_write_ok = 0x0, bench_read_ok = 0x0, bench_verify_ok = 0x0, bench_result_pass = 0x0, bench_file_bytes = 0x0, bench_write_cycles = 0x0, bench_read_cycles = 0x0, bench_write_ms = 0x0, bench_read_ms = 0x0, bench_write_kbps = 0x0, bench_read_kbps = 0x0, bench_run_count = 0x0}
=== FINAL_REPORT_END ===
[Inferior 1 (Remote target) detached]
```
