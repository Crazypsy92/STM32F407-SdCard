# SD-T2 单次合并 GDB 会话脚本（最终 SDIO/软 SPI 通用）

- 记录时间：2026-12-15（Asia/Shanghai）
- 复现命令：

```bash
gdb-multiarch -q -batch -x /tmp/sd_t2_gdb_final_sdio.gdb <elf>
```

## 原始输出

```text
set pagination off
set confirm off
target extended-remote localhost:3333
interrupt
break App_SD_Test_Task
continue
printf "=== SDIO_BASIC_REPORT_BEGIN ===\n"
p/x g_sd_bench_report
printf "=== SDIO_BASIC_REPORT_END ===\n"
set var g_sd_bench_request = 2
continue
printf "=== SDIO_BENCH_REPORT_BEGIN ===\n"
p/x g_sd_bench_report
printf "=== SDIO_BENCH_REPORT_END ===\n"
delete breakpoints
monitor resume
detach
quit
```
