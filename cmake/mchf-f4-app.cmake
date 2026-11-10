# ---------------------------------------------------------------- 源文件裁剪
#
# 这一步必须发生在 add_executable 之前:MCHF_F4_APP_SOURCES 是在配置阶段
# 被展开成源文件列表的,建完目标再改就没意义了。

# 频谱引擎是整个固件里最大的一块静态 RAM(约 34 KB,见 ui_spectrum.h)。
# 打开 UHSDR_LVGL_UI 时把它整体移出构建,换成 ui_spectrum_parked.c 空壳,
# 那 34 KB 就不再出现在镜像里。反过来,没打开时把空壳移出去,免得符号重复。
if(UHSDR_LVGL_UI)
    list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX ".*/ui_spectrum\\.c$")
else()
    list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX ".*/ui_spectrum_parked\\.c$")
endif()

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

target_link_libraries(fw-mchf PRIVATE mchf_f4_dsp mchf_lvgl m)

# P0 阶段专用开关:打开后在启动画面前调用一次 LVGL 冒烟测试
# (lv_init/lv_deinit,不绘制任何像素),用来量出 LVGL 被链接进来后的
# 真实 flash/RAM 增量。默认关闭,关闭时该函数体不构成引用,
# --gc-sections 会把整个 LVGL 从镜像里剔除。
option(UHSDR_LVGL_P0 "Call the LVGL smoke test at boot (P0 measurement build)" OFF)
if(UHSDR_LVGL_P0)
    target_compile_definitions(fw-mchf PRIVATE UHSDR_LVGL_P0=1)
endif()

# P1 阶段专用开关:建 LVGL 显示端口(绘制缓冲 + 零拷贝 flush)。
# 单独打开时不绘制任何东西,只把移植层编进来,用于验证链路。
option(UHSDR_LVGL_P1 "Build the LVGL display port (draw buffer + zero-copy flush)" OFF)

# P1 的彩条测试画面。默认关闭:它只是当年验证 flush 链路的临时产物,
# 会占用 2 秒启动时间,真正接管启动画面的是下面的 UHSDR_LVGL_BOOT。
option(UHSDR_LVGL_P1_TEST "Show the LVGL P1 color-bar test screen at boot" OFF)

# 用 LVGL 重做开机画面(品牌区 + 真实初始化阶段 + 进度条)。
# 依赖 P1 的显示端口,所以打开它就等于同时打开 P1。
option(UHSDR_LVGL_BOOT "Use the LVGL boot screen during startup" OFF)

# 旧界面整体下线,把系统资源让给 LVGL 重做。
#
# 打开后:
#   - ui_driver.c 里的旧桌面落笔全部变成空操作(状态机、编码器、取数逻辑不动);
#   - 频谱引擎整个移出构建,释放约 34 KB CCM 静态 RAM;
#   - audio_driver.c 里往 FFT 环形缓冲搬样本的那段从中断里去掉。
#
# 屏幕在开机画面之后不再更新 —— 新界面(P2)还没写,这一步只负责腾资源。
# 依赖 P1 的显示端口和开机画面,所以打开它就等于同时打开那两个。
option(UHSDR_LVGL_UI "Park the legacy UI and free its RAM (spectrum engine out of build)" OFF)

if(UHSDR_LVGL_P1)
    target_compile_definitions(fw-mchf PRIVATE UHSDR_LVGL_P1=1)
endif()
if(UHSDR_LVGL_P1_TEST)
    target_compile_definitions(fw-mchf PRIVATE UHSDR_LVGL_P1=1 UHSDR_LVGL_P1_TEST=1)
endif()
if(UHSDR_LVGL_BOOT)
    target_compile_definitions(fw-mchf PRIVATE UHSDR_LVGL_P1=1 UHSDR_LVGL_BOOT=1)
endif()
if(UHSDR_LVGL_UI)
    target_compile_definitions(fw-mchf PRIVATE
        UHSDR_LVGL_P1=1 UHSDR_LVGL_BOOT=1 UHSDR_LVGL_UI=1)

    # 旧桌面的落笔原语被屏蔽成空操作之后,ui_driver.c 里那些"只为画而算"的
    # 局部变量必然变成 unused / set-but-unused。这是预期内的过渡噪声,
    # 只对这一个文件关掉这两条警告,别把整个工程的眼睛蒙上。
    set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/ui_driver.c
        PROPERTIES COMPILE_OPTIONS
        "-Wno-unused-variable;-Wno-unused-but-set-variable;-Wno-unused-function")
endif()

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
