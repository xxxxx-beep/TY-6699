add_library(mchf_f4_startup OBJECT ${MCHF_F4_STARTUP_SOURCE})
mchf_apply_app_options(mchf_f4_startup)

add_executable(fw-mchf
    $<TARGET_OBJECTS:mchf_f4_startup>
    ${MCHF_F4_APP_SOURCES})

mchf_apply_app_options(fw-mchf)

set_target_properties(fw-mchf PROPERTIES
    SUFFIX .elf
    LINKER_LANGUAGE CXX)

set_property(TARGET fw-mchf APPEND PROPERTY LINK_DEPENDS
    ${MCHF_F4_LINKER_SCRIPT}
    "${CMAKE_CURRENT_SOURCE_DIR}/linker/arm-gcc-link_f4_main.ld")

target_link_libraries(fw-mchf PRIVATE mchf_f4_dsp m)

target_link_options(fw-mchf PRIVATE
    ${MCHF_F4_CPU_OPTIONS}
    -O2
    -ffunction-sections
    -fdata-sections
    -flto
    -Wall
    -g3
    -T${MCHF_F4_LINKER_SCRIPT}
    -L${CMAKE_CURRENT_SOURCE_DIR}/linker
    -Wl,--gc-sections
    -Wl,-Map,$<TARGET_FILE_DIR:fw-mchf>/fw-mchf.map
    --specs=nano.specs
    -u
    _printf_float
    --specs=nosys.specs)

add_custom_command(TARGET fw-mchf POST_BUILD
    COMMAND ${CMAKE_SIZE} --format=berkeley --totals $<TARGET_FILE:fw-mchf>
    COMMAND ${CMAKE_OBJCOPY} -O ihex
            $<TARGET_FILE:fw-mchf>
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary
            $<TARGET_FILE:fw-mchf>
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.bin
    COMMAND ${CMAKE_COMMAND} -E env
            PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/support/hex2dfu
            ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/support/hex2dfu/hex2dfu.py
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.hex
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.dfu
    COMMENT "Generating F4 1024KB firmware images")
