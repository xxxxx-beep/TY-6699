# STM32F407 bootloader sources.
#
# Source discovery uses CONFIGURE_DEPENDS so adding or removing a matching
# source causes CMake to re-check the directories automatically.  The startup
# object remains separate because it is linked before the bootloader sources.
file(GLOB MCHF_F4_BOOTLOADER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src/drivers/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src/option/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Host_Library/Core/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Host_Library/Class/MSC/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Device_Library/Core/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/STM32F4xx_HAL_Driver/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/bootloader/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/lcd/ui_lcd_hy28*.c")

# Do not add SDK templates or optional FatFs backends that were not part of
# the original bootloader source set.
list(FILTER MCHF_F4_BOOTLOADER_SOURCES EXCLUDE REGEX
    ".*(_template|/Templates/).*\\.(c|cc|cpp|cxx|s|S)$")
list(FILTER MCHF_F4_BOOTLOADER_SOURCES EXCLUDE REGEX
    ".*/FatFs/src/drivers/(sd|sdram|sram)_diskio\\.c$")
list(FILTER MCHF_F4_BOOTLOADER_SOURCES EXCLUDE REGEX
    ".*/FatFs/src/option/cc(932|936|949|950|sbcs)\\.c$")
list(FILTER MCHF_F4_BOOTLOADER_SOURCES EXCLUDE REGEX
    ".*/basesw/mcHF/Src/usbd_storage_if\\.c$")

set(MCHF_F4_BOOTLOADER_STARTUP_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Src/startup_stm32f407xx.S")
