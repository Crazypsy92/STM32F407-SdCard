# SD-T3 最终构建日志 — build_sdio_debug

- 目录：build/Debug；BUILD_TYPE=Debug；额外参数：`默认` （-U SD_SDIO_CLK_DIV -U SD_USE_SDIO）
- 编译：arm-none-eabi-gcc 14.2.1
- 命令：`cmake -S . -B build/Debug -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Debug  -U SD_SDIO_CLK_DIV -U SD_USE_SDIO` 然后 `cmake --build build/Debug --clean-first`

```text
[1/2] Cleaning additional files...
[2/2] Cleaning all built files...
Cleaning... 27 files.
[1/27] Building ASM object CMakeFiles/SdCard.dir/startup_stm32f407xx.s.obj
[2/27] Building C object CMakeFiles/SdCard.dir/Core/Src/sysmem.c.obj
[3/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/multi_button.c.obj
[4/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/lcd_fonts.c.obj
[5/27] Building C object CMakeFiles/SdCard.dir/Core/Src/syscalls.c.obj
[6/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789.c.obj
[7/27] Building C object CMakeFiles/SdCard.dir/Core/Src/gpio.c.obj
[8/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffsystem.c.obj
[9/27] Building C object CMakeFiles/SdCard.dir/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_spi.c.obj
[10/27] Building C object CMakeFiles/SdCard.dir/FATFS/ffunicode.c.obj
[11/27] Building C object CMakeFiles/SdCard.dir/Core/Src/stm32f4xx_it.c.obj
[12/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/bsp_spi.c.obj
[13/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/delay.c.obj
[14/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/key_port.c.obj
[15/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/st7789_port.c.obj
[16/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/app_sd_test.c.obj
[17/27] Building C object CMakeFiles/SdCard.dir/FATFS/ff.c.obj
[18/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/spi_stm32_ll.c.obj
[19/27] Building C object CMakeFiles/SdCard.dir/FATFS/diskio.c.obj
[20/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Core/Src/system_stm32f4xx.c.obj
[21/27] Building C object CMakeFiles/SdCard.dir/Core/Src/main.c.obj
[22/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_exti.c.obj
[23/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_rcc.c.obj
[24/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_utils.c.obj
[25/27] Building C object cmake/stm32cubemx/CMakeFiles/STM32_Drivers.dir/__/__/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_gpio.c.obj
[26/27] Building C object CMakeFiles/SdCard.dir/BSP/Src/sd_sdio.c.obj
[27/27] Linking C executable SdCard.elf
Memory region         Used Size  Region Size  %age Used
             RAM:       15952 B       128 KB     12.17%
          CCMRAM:           0 B        64 KB      0.00%
           FLASH:       47480 B         1 MB      4.53%
   text	   data	    bss	    dec	    hex	filename
  47352	    120	  15824	  63296	   f740	/home/mythepsy92/program/Cube_MX/Cmake/STM32F407ZGT6/SdCard/build/Debug/SdCard.elf
```
