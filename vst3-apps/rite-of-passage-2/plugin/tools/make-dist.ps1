# Rite of Passage 2: the download zip and the pictures for its page.
#   powershell -File make-dist.ps1 [-Build <plugin build dir>] [-Shots <rite2shot output>]
# The zip holds the .vst3 bundle, README.txt and the manual PDF, entry names with forward slashes (written entry by entry, because
# .NET Framework's CreateFromDirectory writes backslashes). It is checked by reading it back: the DLL inside must have
# the same SHA-256 as the build.
param(
  [string]$Build = 'C:\Users\peter\b\_build\RiteOfPassage2\plugin',
  [string]$Shots = 'C:\Users\peter\b\_build\RiteOfPassage2\shots'
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem, System.Drawing

$here = Split-Path -Parent $PSScriptRoot                       # plugin/
$page = Split-Path -Parent $here                               # vst3-apps/rite-of-passage-2/
$site = Split-Path -Parent (Split-Path -Parent $page)          # the repo root
$bundle = Join-Path $Build 'RITEOFPASSAGE2_artefacts\Release\VST3\Rite of Passage 2.vst3'
$zipPath = Join-Path $page 'Rite-of-Passage-2-VST3-win64.zip'
$readme = Join-Path $page 'README.txt'
$manual = Join-Path $page 'Rite-of-Passage-2-Manual.pdf'

if (Test-Path $zipPath) { Remove-Item $zipPath }
$zip = [System.IO.Compression.ZipFile]::Open($zipPath, 'Create')
try {
  foreach ($f in Get-ChildItem -Recurse -File $bundle) {
    $rel = 'Rite of Passage 2.vst3/' + $f.FullName.Substring($bundle.Length + 1).Replace('\', '/')
    [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $f.FullName, $rel, 'Optimal')
  }
  [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $readme, 'README.txt', 'Optimal')
  [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $manual, 'Rite-of-Passage-2-Manual.pdf', 'Optimal')
} finally { $zip.Dispose() }

# read it back: the DLL in the archive is the build's DLL
$dll = Join-Path $bundle 'Contents\x86_64-win\Rite of Passage 2.vst3'
$want = (Get-FileHash $dll -Algorithm SHA256).Hash
$z = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
try {
  $e = $z.Entries | Where-Object { $_.FullName -eq 'Rite of Passage 2.vst3/Contents/x86_64-win/Rite of Passage 2.vst3' }
  if (-not $e) { throw 'the DLL is not in the zip' }
  $s = $e.Open(); $sha = [System.Security.Cryptography.SHA256]::Create()
  $got = ([BitConverter]::ToString($sha.ComputeHash($s))).Replace('-', ''); $s.Dispose()
  if ($got -ne $want) { throw "the DLL in the zip differs from the build ($got vs $want)" }
  $bad = $z.Entries | Where-Object { $_.FullName.Contains('\') }
  if ($bad) { throw 'an entry name has a backslash' }
  "zip: $($z.Entries.Count) entries, DLL identical to the build"
} finally { $z.Dispose() }
$zi = Get-Item $zipPath
"{0}  {1:N1} MB  sha256 {2}" -f $zi.Name, ($zi.Length / 1MB), (Get-FileHash $zipPath -Algorithm SHA256).Hash.ToLower()

# the pictures: the panel for the page, a 1200-wide preview for the front page's card
function Save-Jpeg($src, $dst, $width) {
  $img = [System.Drawing.Image]::FromFile($src)
  try {
    $h = [int][Math]::Round($img.Height * $width / $img.Width)
    $bmp = New-Object System.Drawing.Bitmap $width, $h
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = 'HighQualityBicubic'; $g.DrawImage($img, 0, 0, $width, $h); $g.Dispose()
    $codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
    $p = New-Object System.Drawing.Imaging.EncoderParameters 1
    $p.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality, [long]88)
    $bmp.Save($dst, $codec, $p); $bmp.Dispose()
    "$([IO.Path]::GetFileName($dst)) $width x $h"
  } finally { $img.Dispose() }
}
$img = Join-Path $page 'img'; New-Item -ItemType Directory -Force $img | Out-Null
Save-Jpeg (Join-Path $Shots 'rite2-drawn.png') (Join-Path $img 'panel.jpg') 1120
Save-Jpeg (Join-Path $Shots 'rite2-empty.png') (Join-Path $img 'panel-empty.jpg') 1120
Save-Jpeg (Join-Path $Shots 'rite2-drawn.png') (Join-Path $site 'assets\app-previews\rite-of-passage-2.jpg') 1200
