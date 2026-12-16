cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME SdCard)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# SD 卡后端编译期二选一：ON=硬件 SDIO 4-bit + DMA2，OFF=原软 SPI 基线
# （TF 卡座直连 3V3 无断电开关，SPI 模式后无法运行期热切回 SDIO）
option(SD_USE_SDIO "Use hardware SDIO 4-bit backend (OFF = soft SPI baseline)" ON)
# SDIO 数据时钟分频：CLKCR.CLKDIV；48MHz/(CLKDIV+2)：0=24MHz(默认，Release 3轮实测稳定)，2=12MHz(回退)
set(SD_SDIO_CLK_DIV 0 CACHE STRING "SDIO data clock divider (CLKDIV)")

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # ----- LL 驱动（SPI / DMA，CubeMX 生成列表之外需要的部分） -----
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_spi.c
    # ----- BSP：TFT 使用硬件 SPI3；SD 卡后端按 SD_USE_SDIO 编译期二选一 -----
    BSP/Src/delay.c
    BSP/Src/bsp_spi.c
    BSP/Src/spi_stm32_ll.c
    BSP/Src/st7789.c
    BSP/Src/st7789_port.c
    BSP/Src/lcd_fonts.c
    BSP/Src/multi_button.c
    BSP/Src/key_port.c
    BSP/Src/app_sd_test.c
    # ----- FatFS -----
    FATFS/ff.c
    FATFS/ffunicode.c
    FATFS/ffsystem.c
    FATFS/diskio.c
)

if(SD_USE_SDIO)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE BSP/Src/sd_sdio.c)
else()
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE BSP/Src/sd_spi.c)
endif()
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    SD_USE_SDIO=$<IF:$<BOOL:${SD_USE_SDIO}>,1,0>
    SD_SDIO_CLK_DIV=${SD_SDIO_CLK_DIV}
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    BSP/Inc
    FATFS
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

# Generate .hex / .bin for flashing and print size
add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_PROJECT_NAME}.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${CMAKE_PROJECT_NAME}>
)
