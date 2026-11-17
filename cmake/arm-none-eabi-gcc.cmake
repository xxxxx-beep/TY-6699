set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(ARM_TOOLCHAIN_DIR "" CACHE PATH
    "GNU Arm Embedded Toolchain 15.x root; leave empty to use PATH")

if(ARM_TOOLCHAIN_DIR)
    set(_arm_bin "${ARM_TOOLCHAIN_DIR}/bin")
    if(WIN32)
        set(_arm_suffix ".exe")
    else()
        set(_arm_suffix "")
    endif()
else()
    set(_arm_bin "")
    set(_arm_suffix "")
endif()

function(mchf_set_arm_tool variable tool)
    if(_arm_bin)
        set(_tool_path "${_arm_bin}/${tool}${_arm_suffix}")
    else()
        unset(_tool_path CACHE)
        unset(_tool_path)
        find_program(_tool_path NAMES "${tool}${_arm_suffix}" "${tool}" REQUIRED)
    endif()
    set(${variable} "${_tool_path}" CACHE FILEPATH "" FORCE)
endfunction()

mchf_set_arm_tool(CMAKE_C_COMPILER arm-none-eabi-gcc)
mchf_set_arm_tool(CMAKE_CXX_COMPILER arm-none-eabi-g++)
mchf_set_arm_tool(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
mchf_set_arm_tool(CMAKE_AR arm-none-eabi-ar)
mchf_set_arm_tool(CMAKE_RANLIB arm-none-eabi-ranlib)
mchf_set_arm_tool(CMAKE_OBJCOPY arm-none-eabi-objcopy)

# 工程只支持 GCC 15(已验证 15.3.1);10.x 等版本直接报错,避免静默用错编译器。
execute_process(
    COMMAND "${CMAKE_C_COMPILER}" -dumpfullversion
    OUTPUT_VARIABLE _mchf_gcc_version
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _mchf_gcc_result)
if(NOT _mchf_gcc_result EQUAL 0 OR NOT _mchf_gcc_version MATCHES "^15\\.")
    message(FATAL_ERROR
        "需要 Arm GNU Toolchain 15.x,当前 ${CMAKE_C_COMPILER} 版本为 '${_mchf_gcc_version}'。"
        "请把 GCC 15 的 bin 放到 PATH 最前,或指定 -DARM_TOOLCHAIN_DIR=<15.x 根目录>。")
endif()

set(CMAKE_C_COMPILER_AR "${CMAKE_AR}" CACHE FILEPATH "" FORCE)
set(CMAKE_CXX_COMPILER_AR "${CMAKE_AR}" CACHE FILEPATH "" FORCE)
set(CMAKE_ASM_COMPILER_AR "${CMAKE_AR}" CACHE FILEPATH "" FORCE)
set(CMAKE_C_COMPILER_RANLIB "${CMAKE_RANLIB}" CACHE FILEPATH "" FORCE)
set(CMAKE_CXX_COMPILER_RANLIB "${CMAKE_RANLIB}" CACHE FILEPATH "" FORCE)
set(CMAKE_ASM_COMPILER_RANLIB "${CMAKE_RANLIB}" CACHE FILEPATH "" FORCE)
mchf_set_arm_tool(CMAKE_SIZE arm-none-eabi-size)

if(ARM_TOOLCHAIN_DIR)
    set(CMAKE_FIND_ROOT_PATH "${ARM_TOOLCHAIN_DIR}/arm-none-eabi")
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
endif()
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
