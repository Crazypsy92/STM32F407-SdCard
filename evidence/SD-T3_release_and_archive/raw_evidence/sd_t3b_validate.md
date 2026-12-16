# SD-T3B 单次合并 OpenOCD/GDB 只读批处理验证（最终 Release SDIO 24 MHz）

- 固件：build/Release/SdCard.elf（sha256.bin=912415bac4765ff4b64d5770dcc579c4a253af038de534f416acc3b42010ab55）
- 符号：App_SD_Test_Task=0x08003df8, g_sd_bench_request=0x20001988, g_sd_bench_report=0x2000198c
- 流程：复位后运行约 4s 完成开机基础测试 -> 接入一次 OpenOCD + GDB 批处理读取基础快照 -> 写 RAM 请求=2 触发 1 轮 64KB 测速 -> 读取测速快照 -> monitor resume + detach

## GDB 批处理脚本（/tmp/sd_t3b_validate.gdb）
```gdb
set pagination off
set confirm off
target extended-remote localhost:3333
break *0x08003df8
continue
printf "=== SD-T3B BOOT REPORT (after reset) ===\n"
x/38wx 0x2000198c
set var {unsigned int}0x20001988 = 2
continue
printf "=== SD-T3B BENCH REPORT (1 round 64KB) ===\n"
x/38wx 0x2000198c
delete breakpoints
monitor resume
detach
quit
```

## GDB 原始输出
```text
0x08003e98 in App_SD_Test_Task ()
Breakpoint 1 at 0x8003df8
Note: automatically using hardware breakpoints for read-only addresses.

Breakpoint 1, 0x08003df8 in App_SD_Test_Task ()
=== SD-T3B BOOT REPORT (after reset) ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000004	0x016e3600
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee7b	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
0x200019cc <g_sd_bench_report+64>:	0x00000001	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000000	0x00000000	0x00000000	0x00000000
0x200019fc <g_sd_bench_report+112>:	0x00000000	0x00000000	0x00000000	0x00000000
0x20001a0c <g_sd_bench_report+128>:	0x00000000	0x00000000	0x00000000	0x00000000
0x20001a1c <g_sd_bench_report+144>:	0x00000000	0x00000000
halted: PC: 0x08003dfa

Breakpoint 1, 0x08003df8 in App_SD_Test_Task ()
=== SD-T3B BENCH REPORT (1 round 64KB) ===
0x2000198c <g_sd_bench_report>:	0x53444232	0x00000001	0x00000004	0x016e3600
0x2000199c <g_sd_bench_report+16>:	0x00000000	0x00000000	0x00000004	0x01d4c000
0x200019ac <g_sd_bench_report+32>:	0x001bee7b	0x0000000b	0x00000000	0x00000000
0x200019bc <g_sd_bench_report+48>:	0x00000000	0x00000001	0x00000001	0x00000001
0x200019cc <g_sd_bench_report+64>:	0x00000002	0x00000001	0x00000000	0x00000000
0x200019dc <g_sd_bench_report+80>:	0x00000000	0x00000001	0x00000001	0x00000000
0x200019ec <g_sd_bench_report+96>:	0x00000001	0x00000001	0x00000001	0x00000001
0x200019fc <g_sd_bench_report+112>:	0x00010000	0x0044ae70	0x00160198	0x0000001b
0x20001a0c <g_sd_bench_report+128>:	0x00000009	0x00000954	0x00001d1f	0x00000001
0x20001a1c <g_sd_bench_report+144>:	0x00000000	0x00000000
[Inferior 1 (Remote target) detached]
```

## OpenOCD 原始输出
```text
Open On-Chip Debugger 0.12.0
Licensed under GNU GPL v2
For bug reports, read
	http://openocd.org/doc/doxygen/bugs.html
Info : auto-selecting first available session transport "hla_swd". To override use 'transport select <transport>'.
Info : The selected transport took over low-level target control. The results might differ compared to plain JTAG/SWD
Info : Listening on port 6666 for tcl connections
Info : Listening on port 4444 for telnet connections
Info : clock speed 2000 kHz
Info : STLINK V2J48S7 (API v2) VID:PID 0483:3748
Info : Target voltage: 3.149517
Info : [stm32f4x.cpu] Cortex-M4 r0p1 processor detected
Info : [stm32f4x.cpu] target has 6 breakpoints, 4 watchpoints
Info : starting gdb server for stm32f4x.cpu on 3333
Info : Listening on port 3333 for gdb connections
Info : accepting 'gdb' connection on tcp/3333
[stm32f4x.cpu] halted due to debug-request, current mode: Thread 
xPSR: 0x61000000 pc: 0x08003e98 msp: 0x2001ffe8
Info : device id = 0x101f6413
Info : flash size = 1024 KiB
Info : flash size = 512 bytes
Info : halted: PC: 0x08003dfa
Info : dropped 'gdb' connection
```
