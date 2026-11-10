# 把频谱的 bins(0..255)和每频点平均 dB 倒到文件,给 Python 分析
init
halt
set b [read_memory 0x20009ac8 8 256]
set d [read_memory 0x10007884 32 256]
set f1 [open "C:/work/6699-Cmake/build-preview/bins.txt" "w"]
puts $f1 $b
close $f1
set f2 [open "C:/work/6699-Cmake/build-preview/db.txt" "w"]
puts $f2 $d
close $f2
echo RATE=[read_memory 0x200004c0 32 1]
echo SEQ=[read_memory 0x20009bd8 32 1]
resume
shutdown
