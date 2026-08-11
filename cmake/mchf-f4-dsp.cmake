file(GLOB_RECURSE MCHF_F4_DSP_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/CMSIS/DSP_Lib/Source/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/CMSIS/DSP_Lib/Source/*.S)

add_library(mchf_f4_dsp STATIC ${MCHF_F4_DSP_SOURCES})


target_compile_definitions(mchf_f4_dsp PRIVATE
    DEBUG
    USE_FULL_ASSERT
    TRACE
    OS_USE_TRACE_SEMIHOSTING_DEBUG
    USE_HAL_DRIVER
    ARM_MATH_CM4
    _GNU_SOURCE
    CORTEX_M4
    STM32F407xx
    __FPU_PRESENT=1U
    FDV_ARM_MATH)

target_include_directories(mchf_f4_dsp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/basesw/mcHF/Drivers/CMSIS/Include)

target_compile_options(mchf_f4_dsp PRIVATE
    ${MCHF_F4_CPU_OPTIONS}
    -O3
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wno-strict-aliasing
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>)
