# 采样所有 GPIO 输入寄存器 + 按键位图,用来抓"按键到底落在哪个引脚上"
#
#   GPIOx_IDR  A=0x40020010 B=0x40020410 C=0x40020810 D=0x40020C10 E=0x40021010 H=0x40021C10
#   buttonStates 0x20001D38(逻辑按钮位图)  keyStates 0x20003CEC(硬件按键位图)
#   sp_seq       0x20009BD8(频谱帧号,用来确认 CPU 真的在跑)

init
catch {resume}

set f [open "C:/work/6699-Cmake/build-preview/gpio-probe.log" "w"]

for {set i 0} {$i < 120} {incr i} {
    sleep 250
    catch {halt}
    set a  [read_memory 0x40020010 8 4]
    set b  [read_memory 0x40020410 8 4]
    set c  [read_memory 0x40020810 8 4]
    set d  [read_memory 0x40020c10 8 4]
    set e  [read_memory 0x40021010 8 4]
    set bs [read_memory 0x20001d38 8 4]
    set ks [read_memory 0x20003cec 8 4]
    set sq [read_memory 0x20009bd8 8 4]
    puts $f "S$i A=$a B=$b C=$c D=$d E=$e BTN=$bs KEY=$ks SEQ=$sq"
    flush $f
    catch {resume}
}

close $f
shutdown
