# Cuts the pictures for the manual and the page from what legionshot renders (at twice the panel's size).
#   legionshot <dir>; powershell -File tools\plates.ps1 <dir>
param([string] $From)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
$img = Join-Path (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)) "img"
$enc = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq "image/jpeg" }
$ep = New-Object Drawing.Imaging.EncoderParameters 1
$ep.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), ([long] 90)
function Cut-Plate($name, $src, $x, $y, $cw, $ch, $outW) {
  $b = [Drawing.Bitmap]::FromFile((Join-Path $From $src))
  $outH = [int]($outW * $ch / $cw)
  $o = New-Object Drawing.Bitmap $outW, $outH
  $g = [Drawing.Graphics]::FromImage($o); $g.InterpolationMode = "HighQualityBicubic"; $g.PixelOffsetMode = "HighQuality"
  $g.DrawImage($b, (New-Object Drawing.Rectangle 0, 0, $outW, $outH), (New-Object Drawing.Rectangle (2*$x), (2*$y), (2*$cw), (2*$ch)), [Drawing.GraphicsUnit]::Pixel)
  $o.Save((Join-Path $img $name), $enc, $ep); $g.Dispose(); $o.Dispose(); $b.Dispose()
  "$name ${outW}x$outH"
}
Cut-Plate "panel.jpg"      "panel-rack-closed.png" 0 0 1240 842 1860
Cut-Plate "standalone.jpg" "panel-standalone.png"  0 0 1240 904 1860
Cut-Plate "rack.jpg"       "panel-rack-open.png"   0 0 1240 842 1600
Cut-Plate "visor.jpg"      "panel-rack-closed.png" 0 0 1240 210 1860
Cut-Plate "voice.jpg"      "panel-rack-closed.png" 318 210 306 410 760
Cut-Plate "solo.jpg"       "panel-standalone.png"  10 210 1220 170 1700
Cut-Plate "shared.jpg"     "panel-rack-closed.png" 10 618 712 214 1300
Cut-Plate "leveller.jpg"   "panel-rack-closed.png" 722 618 508 214 1000
Cut-Plate "take.jpg"       "panel-standalone.png"  0 842 1240 62 1860
Cut-Plate "cover.jpg"      "panel-rack-closed.png" 0 66 1240 560 1860
