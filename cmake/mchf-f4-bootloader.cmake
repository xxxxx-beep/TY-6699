set(MCHF_F4_BOOTLOADER_LINKER_SCRIPT
    "${CMAKE_CURRENT_SOURCE_DIR}/linker/arm-gcc-link-bootloader_f4.ld")

include(cmake/mchf-f4-bootloader-sources.cmake)

set(MCHF_F4_BOOTLOADER_OPTIONS
    ${MCHF_F4_CPU_OPTIONS}
    -Oz
    -ffunction-sections
    -fdata-sections
    -fno-unwind-tables
    -fno-asynchronous-unwind-tables
    -flto
    -Wall
    -g3
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++11>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)

function(mchf_apply_bootloader_options target)
    target_compile_definitions(${target} PRIVATE
        ${MCHF_F4_DEFINITIONS}
        BOOTLOADER_BUILD
        EXTERNAL_USE_GFX_CONFIG
        USE_GFX_ST7789V)
    target_include_directories(${target} PRIVATE
        ${MCHF_F4_INCLUDE_DIRS}
        "${CMAKE_CURRENT_SOURCE_DIR}/src/bootloader")
    target_compile_options(${target} PRIVATE
        ${MCHF_F4_BOOTLOADER_OPTIONS})
endfunction()

add_library(mchf_f4_bootloader_startup OBJECT
    ${MCHF_F4_BOOTLOADER_STARTUP_SOURCE})
mchf_apply_bootloader_options(mchf_f4_bootloader_startup)

add_executable(bl-mchf
    $<TARGET_OBJECTS:mchf_f4_bootloader_startup>
    ${MCHF_F4_BOOTLOADER_SOURCES})
mchf_apply_bootloader_options(bl-mchf)

set_target_properties(bl-mchf PROPERTIES
    SUFFIX .elf
    LINKER_LANGUAGE C)

set_property(TARGET bl-mchf APPEND PROPERTY LINK_DEPENDS
    ${MCHF_F4_BOOTLOADER_LINKER_SCRIPT})

target_link_libraries(bl-mchf PRIVATE m)

target_link_options(bl-mchf PRIVATE
    ${MCHF_F4_CPU_OPTIONS}
    -Oz
    -ffunction-sections
    -fdata-sections
    -flto
    -Wall
    -g3
    -T${MCHF_F4_BOOTLOADER_LINKER_SCRIPT}
    -L${CMAKE_CURRENT_SOURCE_DIR}/linker
    -Wl,--gc-sections
    -Wl,-Map,$<TARGET_FILE_DIR:bl-mchf>/bl-mchf.map
    --specs=nano.specs
    --specs=nosys.specs)

set(MCHF_F4_BOOTLOADER_BIN
    "${CMAKE_CURRENT_BINARY_DIR}/bl-mchf.bin")
set(MCHF_F4_COMBINED_BIN
    "${CMAKE_CURRENT_BINARY_DIR}/mchf-bl-fw.bin")
set(MCHF_F4_IMAGE_MERGER
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/merge_f4_images.py")

add_custom_command(TARGET bl-mchf POST_BUILD
    COMMAND ${CMAKE_SIZE} --format=berkeley --totals $<TARGET_FILE:bl-mchf>
    COMMAND ${CMAKE_OBJCOPY} -O ihex
            $<TARGET_FILE:bl-mchf>
            $<TARGET_FILE_DIR:bl-mchf>/bl-mchf.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary
            $<TARGET_FILE:bl-mchf>
            ${MCHF_F4_BOOTLOADER_BIN}
    COMMAND ${CMAKE_COMMAND} -E env
            PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/support/hex2dfu
            ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/support/hex2dfu/hex2dfu.py
            $<TARGET_FILE_DIR:bl-mchf>/bl-mchf.hex
            $<TARGET_FILE_DIR:bl-mchf>/bl-mchf.dfu
    COMMENT "Generating F4 bootloader images")

add_custom_command(
    OUTPUT ${MCHF_F4_COMBINED_BIN}
    COMMAND ${Python3_EXECUTABLE} ${MCHF_F4_IMAGE_MERGER}
            --bootloader ${MCHF_F4_BOOTLOADER_BIN}
            --firmware ${CMAKE_CURRENT_BINARY_DIR}/fw-mchf.bin
            --output ${MCHF_F4_COMBINED_BIN}
            --firmware-offset 0x10000
            --flash-base 0x08000000
            --flash-size 0x100000
    DEPENDS bl-mchf fw-mchf ${MCHF_F4_IMAGE_MERGER}
    COMMENT "Merging bootloader and firmware at flash offset 0x10000"
    VERBATIM)

add_custom_target(mchf-bl-fw ALL
    DEPENDS ${MCHF_F4_COMBINED_BIN})
