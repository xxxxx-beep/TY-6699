# 采样 E4 按键路径:每 380 ms 停一次核,读按钮位图 / 键盘状态机 / E4 状态机,写日志文件
#
#   buttonStates  0x20001D38  逻辑按钮位图(bit6 = E4)
#   keyStates     0x20003CEC  硬件按键位图(bit6 = PC4)
#   ks            0x20009FE4  16 字节:按键状态机
#   ui_e4_state   0x2000A39C  E4 状态机(0=NAV 1=SET 2=TUNING ...)

init
catch {resume}

set f [open "C:/work/6699-Cmake/build-preview/e4-probe.log" "w"]

for {set i 0} {$i < 150} {incr i} {
    sleep 380
    catch {halt}
    set b  [read_memory 0x20001d38 8 4]
    set k  [read_memory 0x20003cec 8 4]
    set ks [read_memory 0x20009fe4 8 16]
    set e4 [read_memory 0x2000a39c 8 1]
    puts $f "S$i B=$b K=$k E4=$e4 KS=$ks"
    flush $f
    catch {resume}
}

close $f
shutdown
