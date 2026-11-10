# Flash 容量变体:VG=1024k(全功能),VE=512k(裁剪 Codec2/FreeDV 未用模式 + 关 DEBUG)
set(MCHF_F4_FLASH_SIZE "1024k" CACHE STRING "STM32F4 flash size variant: 1024k (VG) or 512k (VE)")
set(MCHF_F4_LINKER_SCRIPT
    ${CMAKE_CURRENT_SOURCE_DIR}/linker/arm-gcc-link_f4_flash${MCHF_F4_FLASH_SIZE}.ld)

set(MCHF_F4_DEFINITIONS
    ARM_MATH_CM4
    _GNU_SOURCE
    CORTEX_M4
    STM32F407xx
    USE_HAL_DRIVER
    DEBUG
    USE_FULL_ASSERT
    TRACE
    __FPU_PRESENT=1U
    RF_BRD_MCHF
    UI_BRD_MCHF
    FDV_ARM_MATH
    # 让 lv_conf_internal.h 直接 include "lv_conf.h"(由
    # drivers/ui/lvgl_port 提供),而不是去相对路径里找。
    LV_CONF_INCLUDE_SIMPLE)

# 512k 变体专属裁剪:关 DEBUG 宏,并禁用未使用的 Codec2/FreeDV 模式
# (固件运行时只用 FreeDV 1600 = Codec2 1300;禁用后 LTO + --gc-sections
#  可移除 1200(jvm 码书 40KB)/700C(newamp1 码书 80KB)等不可达死代码)
if(MCHF_F4_FLASH_SIZE STREQUAL "512k")
    list(REMOVE_ITEM MCHF_F4_DEFINITIONS DEBUG)
    list(APPEND MCHF_F4_DEFINITIONS
        CODEC2_MODE_EN_DEFAULT=0
        CODEC2_MODE_1300_EN=1
        FREEDV_MODE_EN_DEFAULT=0
        FREEDV_MODE_1600_EN=1)
endif()

set(MCHF_F4_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/CMSIS/Device/ST/STM32F4xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/STM32F4xx_HAL_Driver/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/CMSIS/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Device_Library/Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Host_Library/Class/MSC/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Host_Library/Core/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/hardware
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/freedv
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/audio
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/oscillator
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/misc/v_eprom
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/lcd
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/encoder
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/audio/codec
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/audio/softdds
    ${CMAKE_CURRENT_SOURCE_DIR}/misc
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/audio/cw
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/menu
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/model
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/view
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/cat
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/audio/filters
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/diag
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/ST/STM32_USB_Device_Library/Class/MSC/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/usb/device/class/composite
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Middlewares/Third_Party/FatFs/src/drivers
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/usb/device/class/AUDIO/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/usb/device/class/CDC/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/usb/app
    ${CMAKE_CURRENT_SOURCE_DIR}/hardware/board_configs
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/usb/host/class/HID/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/lvgl
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/lvgl/include
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/lvgl_port)

set(MCHF_F4_CPU_OPTIONS
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16)

set(MCHF_F4_APP_OPTIONS
    ${MCHF_F4_CPU_OPTIONS}
    -O2
    -ffunction-sections
    -fdata-sections
    -flto
    -Wall
    -g3
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++11>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)

function(mchf_apply_app_options target)
    target_compile_definitions(${target} PRIVATE ${MCHF_F4_DEFINITIONS})
    target_include_directories(${target} PRIVATE ${MCHF_F4_INCLUDE_DIRS})
    target_compile_options(${target} PRIVATE ${MCHF_F4_APP_OPTIONS})
endfunction()
