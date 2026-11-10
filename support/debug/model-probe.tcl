# 把 ui_e4_state 强写成 1(SET),看模型快照里哪一位跟着变 —— 验证"状态机 → 模型 → 视图"这条路
init

set f [open "C:/work/6699-Cmake/build-preview/model-probe.log" "w"]

halt
set before [read_memory 0x2000a3c8 8 576]
mww 0x2000a39c 0x00000001
resume
sleep 300
halt
set after [read_memory 0x2000a3c8 8 576]
mww 0x2000a39c 0x00000000
resume

puts $f "BEFORE $before"
puts $f "AFTER $after"
close $f
shutdown
