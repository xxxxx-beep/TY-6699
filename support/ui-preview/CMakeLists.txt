# 宿主机界面预览:用固件同一份 LVGL 源码、配置与视图代码,在 PC 上渲染出 PNG。
# 用法见 README.md。不参与固件构建(固件的源文件 glob 不包含 support/)。

cmake_minimum_required(VERSION 3.16)
project(ui_preview C)

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

set(PREVIEW_COMPLEX "" CACHE STRING "覆盖 LV_DRAW_SW_COMPLEX(空 = 沿用固件配置)")

file(GLOB_RECURSE LVGL_SRC CONFIGURE_DEPENDS "${ROOT}/third_party/lvgl/src/*.c")
add_library(lvgl_host STATIC ${LVGL_SRC})
target_include_directories(lvgl_host PUBLIC
    "${ROOT}/third_party/lvgl"
    "${ROOT}/third_party/lvgl/include")
target_compile_definitions(lvgl_host PUBLIC
    LV_CONF_PATH="${CMAKE_CURRENT_SOURCE_DIR}/conf/lv_conf.h")
if(NOT PREVIEW_COMPLEX STREQUAL "")
    target_compile_definitions(lvgl_host PUBLIC PREVIEW_COMPLEX=${PREVIEW_COMPLEX})
endif()
target_compile_options(lvgl_host PRIVATE -O1 -w)

file(GLOB VIEW_SRC CONFIGURE_DEPENDS "${ROOT}/drivers/ui/view/*.c")
file(GLOB FONT_SRC CONFIGURE_DEPENDS "${ROOT}/drivers/ui/view/fonts/*.c")

add_executable(ui_preview
    preview_main.c
    preview_model.c
    preview_spectrum.c
    ${VIEW_SRC}
    ${FONT_SRC}
    "${ROOT}/drivers/ui/model/ui_model_e4.c"
    "${ROOT}/drivers/ui/lvgl_port/ui_boot.c")
target_include_directories(ui_preview PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/stubs"     # 必须在最前:遮住依赖硬件的头文件
    "${ROOT}/drivers/ui/lvgl_port"
    "${ROOT}/drivers/ui/view"
    "${ROOT}/drivers/ui/view/fonts"
    "${ROOT}/drivers/ui/model"
    "${ROOT}/src")
target_compile_definitions(ui_preview PRIVATE
    UHSDR_LVGL_P1=1 UHSDR_LVGL_BOOT=1 UHSDR_LVGL_UI=1)
target_compile_options(ui_preview PRIVATE -O0 -g -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(ui_preview PRIVATE lvgl_host m)
