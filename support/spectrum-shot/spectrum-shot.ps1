<#
.SYNOPSIS
    从 CMSIS-DAP 抓一帧实时频谱,渲染成和屏上一致的 PNG。

.DESCRIPTION
    一条命令做完三件事:
      1. openocd 从板子读回 sp_bins[256](实时 FFT 频点)和 sp_view(通带/调谐
         线/基线/采样率);
      2. 按 drivers/ui/view/widget_spectrum.c 的同一套几何与配色画 312x76 的图 ——
         通带底色、10 dB 网格、kHz 刻度、描线 + 3 px 光晕 + 填充、调谐线;
      3. 放大存 PNG,并打印每帧的 min/max/avg 与最强频点。

    符号地址从 ELF 里用 nm 现查,改了代码改了变量名也不用手改脚本。

.PARAMETER Out        输出 PNG(默认 build-preview/spectrum-shot.png)
.PARAMETER Scale      放大倍数(默认 4 → 1248x304)
.PARAMETER Frames     抓几帧(默认 1,多帧竖拼)
.PARAMETER Elf        查符号用的 ELF
.PARAMETER Ocd        openocd 路径

.EXAMPLE
    pwsh support/spectrum-shot/spectrum-shot.ps1
    pwsh support/spectrum-shot/spectrum-shot.ps1 -Frames 4 -Scale 2
#>
param(
    [string]$Out    = "build-preview/spectrum-shot.png",
    [int]   $Scale  = 4,
    [int]   $Frames = 1,
    [string]$Elf    = "build-ui/fw-mchf.elf",
    [string]$Ocd    = "C:\Users\77492\Tools\openocd-0.12.0\bin\openocd.exe"
)

$ErrorActionPreference = "Stop"

# ------------------------------------------------ 版式(与 widget_spectrum.c 一致)
$SP_W   = 312
$SP_H   = 76
$SPAN_PM_DEF = 500      # sp_view.span_pm 为 0 时按 500(与 C 版一致)
$SPAN   = 128           # 实际跨度(频点),每帧由 sp_view.span_pm 换算,见 Get-Frame
$BINS   = 256
$TOP_Y  = 2             # 电平 255 所在行
$BASE_FULL    = $SP_H - 2      # 没有解码条时的基线
$BASE_COMPACT = 53             # (UI_Y_DECODE 198) - (SP_Y 142) - 3

$KNEE_DB = 8            # SP_KNEE_DB
$TOP_DB  = 44           # SP_TOP_DB

# 与 SpectrumSrc_DbToLevel 同一条软膝曲线:f(x) = x - K + K²/(x+K),f(TOP) → 255
function DbToLevel([double]$x) {
    $top = $TOP_DB - $KNEE_DB + ($KNEE_DB * $KNEE_DB) / ($TOP_DB + $KNEE_DB)
    if ($x -le 0) { return 0 }
    $v = ($x - $KNEE_DB + ($KNEE_DB * $KNEE_DB) / ($x + $KNEE_DB)) * 255 / $top
    return [math]::Min(255, $v)
}
$HALO_H = 3             # SP_HALO_H

function C([int]$r, [int]$g, [int]$b) { [System.Drawing.Color]::FromArgb($r, $g, $b) }

$C_BG        = C 0x06 0x0A 0x0F
$C_GRID      = C 0x14 0x22 0x30
$C_PASS      = C 0x0B 0x21 0x31
$C_PASS_GRID = C 0x17 0x32 0x46
$C_FILL      = C 0x0A 0x2F 0x3E
$C_HALO      = C 0x11 0x65 0x7C
$C_TRACE     = C 0x10 0xB6 0xD6
$C_FILL_PB   = C 0x0D 0x41 0x52
$C_HALO_PB   = C 0x1A 0x8F 0xAA
$C_TRACE_PB  = C 0x7B 0xE3 0xFF
$C_MARK      = C 0xEF 0xF3 0xFF
$C_LABEL     = C 0x5A 0x69 0x84

# ------------------------------------------------ 路径与符号
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
if (-not [System.IO.Path]::IsPathRooted($Out)) { $Out = Join-Path $repo $Out }
$Out = [System.IO.Path]::GetFullPath($Out)
New-Item -ItemType Directory -Force -Path (Split-Path $Out) | Out-Null

if (-not (Test-Path $Ocd)) { throw "找不到 openocd:$Ocd" }
if (-not (Test-Path (Join-Path $repo $Elf))) { throw "找不到 ELF:$Elf" }

$wslRepo = "/mnt/c/" + ($repo -replace "^[A-Za-z]:\\", "" -replace "\\", "/")

function Get-Symbol([string]$name) {
    $cmd = "cd '$wslRepo' && ~/.local/opt/gcc-arm-none-eabi-10.3-2021.10/bin/arm-none-eabi-nm -S '$Elf' | grep -E ' $name(\.lto_priv\.0)?$' | head -1"
    $line = (& wsl.exe -e bash -lc $cmd 2>$null) -join ""
    if ($line -match "^([0-9a-f]{8})") { return [Convert]::ToUInt32($Matches[1], 16) }
    throw "在 ELF 里找不到符号 $name"
}

$binsAddr = Get-Symbol "sp_bins"
$viewAddr = Get-Symbol "sp_view"
Write-Host ("sp_bins = 0x{0:X8}   sp_view = 0x{1:X8}" -f $binsAddr, $viewAddr)

# ------------------------------------------------ 换算(与 C 版逐字对齐)
function HzToCol([int]$hz, [int]$rate) {
    $num = [int64]$hz * $BINS * $SP_W
    $den = [int64]$rate * $SPAN
    if ($num -ge 0) { $q = [int64][math]::Floor(($num + [math]::Floor($den / 2)) / $den) }
    else            { $q = [int64][math]::Ceiling(($num - [math]::Floor($den / 2)) / $den) }
    return [int]($q + [math]::Floor($SP_W / 2))
}

# ------------------------------------------------ 抓一帧
function Get-Frame {
    $out = & $Ocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg `
        -c "adapter speed 1000" -c "init" -c "halt" `
        -c ("mdb 0x{0:X8} {1}" -f $binsAddr, $BINS) `
        -c ("mdw 0x{0:X8} 4" -f $viewAddr) `
        -c "resume" -c "shutdown" 2>&1

    $bytes = New-Object System.Collections.Generic.List[int]
    $words = @()

    foreach ($line in $out) {
        $text = [string]$line
        if ($text -notmatch "^(0x[0-9a-fA-F]+):(.*)$") { continue }

        $addr  = [Convert]::ToUInt32($Matches[1].Substring(2), 16)
        $parts = $Matches[2].Trim() -split "\s+"

        if ($addr -ge $binsAddr -and $addr -lt ($binsAddr + $BINS)) {
            foreach ($p in $parts) { if ($p -match '^[0-9a-fA-F]{2}$') { $bytes.Add([Convert]::ToInt32($p, 16)) } }
        } elseif ($addr -ge $viewAddr -and $addr -lt ($viewAddr + 16)) {
            foreach ($p in $parts) { if ($p -match '^[0-9a-fA-F]{8}$') { $words += [Convert]::ToUInt32($p, 16) } }
        }
    }

    if ($bytes.Count -lt $BINS) { throw "只读到 $($bytes.Count) 个频点" }
    if ($words.Count -lt 3)     { throw "没读到 sp_view" }

    # sp_view: int16 lo, int16 hi, int16 mark, bool compact(在 w0 的高字节), uint32 rate
    $w0 = $words[0]
    $lo   = [int16]($w0 -band 0xFFFF)
    $hi   = [int16](($w0 -shr 16) -band 0xFFFF)
    $w1   = $words[1]
    $mark = [int16]($w1 -band 0xFFFF)
    $compact = ((($w1 -shr 16) -band 0xFF) -ne 0)
    $rate = [int]$words[2]
    $span_pm = [int]($words[3] -band 0xFFFF)
    if ($span_pm -le 0) { $span_pm = $SPAN_PM_DEF }
    $script:SPAN = [int][math]::Round($BINS * $span_pm / 1000.0)

    return @{ bins = $bytes.ToArray(); lo = $lo; hi = $hi; mark = $mark; compact = $compact; rate = $rate; span_pm = $span_pm }
}

# ------------------------------------------------ 画一帧
function Draw-Frame($f) {
    $w = [int]($SP_W * $Scale)
    $h = [int]($SP_H * $Scale)
    $bmp = [System.Drawing.Bitmap]::new($w, $h)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::None
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::SingleBitPerPixelGridFit

    $base = if ($f.compact) { $BASE_COMPACT } else { $BASE_FULL }
    $usable = $base - $TOP_Y
    $rate = if ($f.rate -ne 0) { $f.rate } else { 12000 }

    # 整块底色
    $g.FillRectangle([System.Drawing.SolidBrush]::new($C_BG), 0, 0, $w, $h)

    # 通带底色
    $pb1 = HzToCol $f.lo $rate
    $pb2 = HzToCol $f.hi $rate
    if ($pb1 -lt 0) { $pb1 = 0 }
    if ($pb2 -gt $SP_W - 1) { $pb2 = $SP_W - 1 }
    $has_pb = ($f.hi -gt $f.lo) -and ($pb2 -ge $pb1)
    if ($has_pb) {
        $g.FillRectangle([System.Drawing.SolidBrush]::new($C_PASS), $pb1 * $Scale, 0, ($pb2 - $pb1 + 1) * $Scale, $base * $Scale)
    } else { $pb1 = 1; $pb2 = 0 }

    # 横向 dB 网格
    for ($db = 10; $db -le $TOP_DB; $db += 10) {
        $lvl = DbToLevel $db
        $y =[int]($base - ($usable * $lvl) / 255)
        $g.FillRectangle([System.Drawing.SolidBrush]::new($C_GRID), 0, $y * $Scale, $w, $Scale)
        if ($has_pb) {
            $g.FillRectangle([System.Drawing.SolidBrush]::new($C_PASS_GRID), $pb1 * $Scale, $y * $Scale, ($pb2 - $pb1 + 1) * $Scale, $Scale)
        }
    }

    # 纵向 kHz 网格 + 标签
    $half_hz = [int](($rate * $SPAN) / (2 * $BINS))
    $step = if ($half_hz -le 4000) { 1000 } elseif ($half_hz -le 8000) { 2000 } else { 5000 }
    $font = [System.Drawing.Font]::new("Consolas", [float](6.5 * $Scale), [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
    $labelBrush = [System.Drawing.SolidBrush]::new($C_LABEL)
    $start = -[int][math]::Floor($half_hz / $step) * $step
    for ($hz = $start; $hz -le $half_hz; $hz += $step) {
        if ($hz -eq 0) { continue }
        $c = HzToCol $hz $rate
        if ($c -lt 4 -or $c -gt $SP_W - 5) { continue }
        $in_pb = ($c -ge $pb1 -and $c -le $pb2)
        $col = if ($in_pb) { $C_PASS_GRID } else { $C_GRID }
        $g.FillRectangle([System.Drawing.SolidBrush]::new($col), $c * $Scale, $TOP_Y * $Scale, $Scale, ($base - $TOP_Y) * $Scale)

        $txt = "{0:+0;-0}k" -f [int]($hz / 1000)
        $tw = 22
        $tx = $c + 2
        if ($c + 2 + $tw -gt $SP_W) { $tx = $c - 1 - $tw }
        $g.DrawString($txt, $font, $labelBrush, [float]($tx * $Scale), 0.0)
    }

    # 描线 / 光晕 / 填充
    $samples = $f.bins
    $prev_top = -1
    $fillBrush = [System.Drawing.SolidBrush]::new($C_FILL)
    $fillPbBrush = [System.Drawing.SolidBrush]::new($C_FILL_PB)
    $haloBrush = [System.Drawing.SolidBrush]::new($C_HALO)
    $haloPbBrush = [System.Drawing.SolidBrush]::new($C_HALO_PB)
    $traceBrush = [System.Drawing.SolidBrush]::new($C_TRACE)
    $tracePbBrush = [System.Drawing.SolidBrush]::new($C_TRACE_PB)

    for ($x = 0; $x -lt $SP_W; $x++) {
        # 列电平:相邻频点线性插值(C 版 col_level)
        $pos = [int][math]::Floor(($x * $SPAN * 256) / $SP_W)
        $off = ($pos -shr 8) - [int][math]::Floor($SPAN / 2)
        $frac = $pos -band 0xFF
        $v0 = [int]$samples[(($off % $BINS) + $BINS) % $BINS]
        $v1 = [int]$samples[((($off + 1) % $BINS) + $BINS) % $BINS]
        $lvl = ($v0 * (256 - $frac) + $v1 * $frac) -shr 8

        $hh = [int][math]::Floor($usable * $lvl / 255)
        if ($hh -lt 1) { $hh = 1 }
        $top = $base - $hh
        $bot = $base

        $t1 = $top; $t2 = $top
        if ($prev_top -ge 0) {
            if ($prev_top -lt $t1) { $t1 = $prev_top + 1 }
            elseif ($prev_top -gt $t2) { $t2 = $prev_top - 1 }
        }
        if ($t1 -gt $t2) { $t1 = $t2 }
        $prev_top = $top

        $pb = ($x -ge $pb1 -and $x -le $pb2)

        $halo_y1 = $t2 + 1; if ($halo_y1 -gt $bot) { $halo_y1 = $bot + 1 }
        $halo_y2 = $top + $HALO_H; if ($halo_y2 -lt $halo_y1) { $halo_y2 = $halo_y1 }
        if ($halo_y2 -gt $bot) { $halo_y2 = $bot }

        if ($halo_y2 -ge $halo_y1) {
            $g.FillRectangle($(if ($pb) { $haloPbBrush } else { $haloBrush }), $x * $Scale, $halo_y1 * $Scale, $Scale, ($halo_y2 - $halo_y1 + 1) * $Scale)
        }
        if ($bot -ge ($halo_y2 + 1)) {
            $g.FillRectangle($(if ($pb) { $fillPbBrush } else { $fillBrush }), $x * $Scale, ($halo_y2 + 1) * $Scale, $Scale, ($bot - $halo_y2) * $Scale)
        }
        $g.FillRectangle($(if ($pb) { $tracePbBrush } else { $traceBrush }), $x * $Scale, $t1 * $Scale, $Scale, ($t2 - $t1 + 1) * $Scale)
    }

    # 调谐线 + 顶部小三角
    $mc = HzToCol $f.mark $rate
    if ($mc -ge 0 -and $mc -lt $SP_W) {
        $markBrush = [System.Drawing.SolidBrush]::new($C_MARK)
        $g.FillRectangle($markBrush, $mc * $Scale, $TOP_Y * $Scale, $Scale, ($base - $TOP_Y) * $Scale)
        for ($i = 0; $i -lt 3; $i++) {
            $g.FillRectangle($markBrush, ($mc - 2 + $i) * $Scale, $i * $Scale, (5 - 2 * $i) * $Scale, $Scale)
        }
    }

    $g.Dispose()
    return $bmp
}

# ------------------------------------------------ 主流程
$bitmaps = @()

for ($n = 1; $n -le $Frames; $n++) {
    $f = Get-Frame
    $bitmaps += ,(Draw-Frame $f)

    $vals = $f.bins
    $min = ($vals | Measure-Object -Minimum).Minimum
    $max = ($vals | Measure-Object -Maximum).Maximum
    $avg = [math]::Round((($vals | Measure-Object -Average).Average), 1)

    $top = 0..($BINS - 1) | Sort-Object { $vals[$_] } -Descending | Select-Object -First 5
    $peaks = ($top | ForEach-Object {
        $k = if ($_ -lt $BINS / 2) { $_ } else { $_ - $BINS }
        "{0:+0;-0}Hz/{1}" -f [math]::Round($k * $f.rate / $BINS), $vals[$_]
    }) -join ", "

    Write-Host ("frame {0}: min={1} max={2} avg={3} rate={4}Hz 通带={5}..{6}Hz 调谐={7}Hz{8}" -f `
        $n, $min, $max, $avg, $f.rate, $f.lo, $f.hi, $f.mark, $(if ($f.compact) { " (解码条)" } else { "" }))
    Write-Host ("         最强 {0}" -f $peaks)

    if ($n -lt $Frames) { Start-Sleep -Seconds 1 }
}

if ($Frames -gt 1) {
    $gap = 8
    $w1 = [int]($SP_W * $Scale)
    $h1 = [int]($SP_H * $Scale)
    $canvas = [System.Drawing.Bitmap]::new($w1, [int]($Frames * ($h1 + $gap)))
    $cg = [System.Drawing.Graphics]::FromImage($canvas)
    $cg.FillRectangle([System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(16, 16, 16)), 0, 0, $w1, $Frames * ($h1 + $gap))
    for ($i = 0; $i -lt $Frames; $i++) { $cg.DrawImage($bitmaps[$i], 0, $i * ($h1 + $gap), $w1, $h1) }
    $cg.Dispose()
    $canvas.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
    $canvas.Dispose()
} else {
    $bitmaps[0].Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
    $bitmaps[0].Dispose()
}

Write-Host ""
Write-Host "PNG -> $Out"
