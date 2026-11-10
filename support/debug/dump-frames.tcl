# 连续抓 8 帧频谱(每 1.2 秒一帧),看通带里有没有随时间出现的信号
init

set f [open "C:/work/6699-Cmake/build-preview/bins_seq.txt" "w"]

for {set i 0} {$i < 8} {incr i} {
    sleep 1200
    catch {halt}
    set b [read_memory 0x20009ac8 8 256]
    puts $f "F$i $b"
    flush $f
    catch {resume}
}

close $f
shutdown
