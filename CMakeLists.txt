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
include(cmake/mchf-f4-app.cmake)
include(cmake/mchf-f4-bootloader.cmake)

# CMake writes absolute paths into compile_commands.json, so if the project
# folder is moved/copied to a new location the stale database breaks clangd.
# This target rewrites it to use relative paths (portable), and re-runs it on
# every build after CMake regenerates the database.  See
# cmake/relativize_compile_commands.py for details.
add_custom_target(mchf-relativize-compile-commands ALL
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/relativize_compile_commands.py"
            "${CMAKE_BINARY_DIR}/compile_commands.json"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Relativizing compile_commands.json (portable clangd)"
    VERBATIM)
