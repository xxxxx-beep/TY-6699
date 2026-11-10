# 倒出频谱环形缓冲(256 个复数,交错 I/Q 的 float32)和原始 IQ 缓冲,给 Python 离线看
init
halt
set ring [read_memory 0x10005d3c 32 512]
set f1 [open "C:/work/6699-Cmake/build-preview/ring.txt" "w"]
puts $f1 $ring
close $f1
echo RATE=[read_memory 0x200004c0 32 1]
echo CADR=[read_memory 0x20009bc8 32 1]
resume
shutdown
