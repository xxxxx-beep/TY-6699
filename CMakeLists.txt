cmake_minimum_required(VERSION 3.20)

project(TY188-Cmake LANGUAGES C CXX ASM)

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
include(cmake/mchf-lvgl.cmake)
include(cmake/mchf-f4-app.cmake)
include(cmake/mchf-f4-bootloader.cmake)

# NOTE: Do NOT relativize compile_commands.json.  clangd requires the
# "directory" field of every entry to be an absolute path; rewriting it to a
# relative path (e.g. "build") makes clangd fall back to a bare command with
# no -D defines, so headers that gate on macros (CORTEX_M4, UI_BRD_MCHF, ...)
# suddenly trip their #error even though the GCC build succeeds.  CMake
# already emits a correct absolute-path database; CMake Tools reconfigures
# automatically when the project moves, so no post-processing is needed.
# (Removed the former mchf-relativize-compile-commands ALL target here.)
