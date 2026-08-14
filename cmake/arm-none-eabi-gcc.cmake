set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(ARM_TOOLCHAIN_DIR "" CACHE PATH
    "GNU Arm Embedded Toolchain root; leave empty to use PATH")

# Prefer the project-selected GNU Arm Embedded Toolchain 10.3-2021.10 when it
# is installed for the current user.  An explicitly supplied
# -DARM_TOOLCHAIN_DIR still takes precedence.
if(NOT ARM_TOOLCHAIN_DIR)
    set(_mchf_gcc10_root "$ENV{HOME}/.local/opt/gcc-arm-none-eabi-10.3-2021.10")
    if(EXISTS "${_mchf_gcc10_root}/bin/arm-none-eabi-gcc")
        set(ARM_TOOLCHAIN_DIR "${_mchf_gcc10_root}" CACHE PATH
            "GNU Arm Embedded Toolchain root; leave empty to use PATH" FORCE)
    endif()
    unset(_mchf_gcc10_root)
endif()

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
