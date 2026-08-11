cmake_minimum_required(VERSION 3.20)

project(mchf_f4_1024k LANGUAGES C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/mchf-f4-sources.cmake)
include(cmake/mchf-f4-config.cmake)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(MCHF_HEX2DFU_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/support/hex2dfu")
execute_process(
    COMMAND ${Python3_EXECUTABLE} -c
            "import sys; sys.path.insert(0, r'${MCHF_HEX2DFU_DIR}'); import intelhex"
    RESULT_VARIABLE MCHF_INTELHEX_RESULT
    OUTPUT_QUIET
    ERROR_QUIET)
if(NOT MCHF_INTELHEX_RESULT EQUAL 0)
    message(FATAL_ERROR "The bundled support/hex2dfu/intelhex package could not be imported")
endif()
include(cmake/mchf-f4-dsp.cmake)
include(cmake/mchf-f4-app.cmake)
include(cmake/mchf-f4-bootloader.cmake)
