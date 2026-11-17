# Application sources for the STM32F407 firmware.
#
# Keep source discovery here instead of maintaining a per-file manifest.  The
# CONFIGURE_DEPENDS argument makes CMake re-run its glob check when a source is
# added or removed from one of these directories.
file(GLOB MCHF_F4_APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/STM32F4xx_HAL_Driver/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Device_Library/Core/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Host_Library/Class/MSC/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Host_Library/Core/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src/drivers/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src/option/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/hardware/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/hardware/oscillator/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/misc/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/misc/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/misc/*.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/misc/v_eprom/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx")

# Exclude vendor templates and optional FatFs disk/charset backends that are
# not used by this board configuration.  These files are present in the SDK
# tree but were intentionally absent from the old source manifest.
list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX
    ".*(_template|/Templates/).*\\.(c|cc|cpp|cxx|s|S)$")
list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX
    ".*/FatFs/src/drivers/(sd|sdram|sram)_diskio\\.c$")
list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX
    ".*/FatFs/src/option/cc(932|936|949|950|sbcs)\\.c$")
list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX
    ".*/misc/test_fdmdv\\.c$")
list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX
    ".*/basesw/mcHF/Src/usbd_storage_if\\.c$")

file(GLOB_RECURSE MCHF_F4_DRIVER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/*.cxx")

# Trace.c and trace_impl.c are host/diagnostic sources and were not part of the
# original firmware target.  Keep the recursive driver glob from pulling them
# into the embedded image.
list(FILTER MCHF_F4_DRIVER_SOURCES EXCLUDE REGEX
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/diag/.*")
list(APPEND MCHF_F4_APP_SOURCES ${MCHF_F4_DRIVER_SOURCES})

# The startup file is selected explicitly because it is MCU-specific and is
# compiled as a separate object before the application sources.
set(MCHF_F4_STARTUP_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Src/startup_stm32f407xx.S")
