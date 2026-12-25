# Cut the Mixalot download and PROVE it: every plug-in and standalone in the
# archive must be byte-identical to the build and carry the build id.
#
#   powershell -ExecutionPolicy Bypass -File tools\make-zip.ps1 [-Build <root>]
#
# Relink cleanly before cutting: a standalone launched through a hash-nudging
# harness has extra bytes appended, and those must not ship.
# ASCII only - Windows PowerShell 5.1 reads a no-BOM .ps1 as ANSI.

param([string] $Build = "C:\Users\peter\b\_build")
$ErrorActionPreference = "Stop"

$site = Split-Path -Parent $PSScriptRoot                       # vst3-apps/mixalot
$apps = Split-Path -Parent $site                               # vst3-apps
$parts = @(
  @{ name = "Mixalot Drum";   dir = "DrumEQ\plugin\MixalotDrum_artefacts";      cml = "drumeq\plugin\CMakeLists.txt";     key = "DE_BUILD_ID" },
  @{ name = "Mixalot Guitar"; dir = "DrumEQ\plugin\MixalotGuitar_artefacts";    cml = "drumeq\plugin\CMakeLists.txt";     key = "DE_BUILD_ID" },
  @{ name = "Mixalot Bus";    dir = "BusStrip\plugin\MixalotBus_artefacts";     cml = "bus-strip\plugin\CMakeLists.txt";  key = "BS_BUILD_ID" },
  @{ name = "Mixalot Mix Master"; dir = "MixMaster\plugin\MixalotMixMaster_artefacts"; cml = "mix-master\plugin\CMakeLists.txt"; key = "MM_BUILD_ID" },
  @{ name = "Mixalot Loud";   dir = "MixalotLoud\plugin\MixalotLoud_artefacts"; cml = "mixalot-loud\plugin\CMakeLists.txt"; key = "ML_BUILD_ID" }
)
$pdf    = Join-Path $site "Mixalot-Manual.pdf"
$readme = Join-Path $site "README.txt"

$stageRoot = Join-Path $env:TEMP "mixalot-dist"
if (Test-Path $stageRoot) { Remove-Item $stageRoot -Recurse -Force }
$stage = Join-Path $stageRoot "Mixalot-VST3-win64"
New-Item -ItemType Directory -Force $stage | Out-Null
foreach ($p in $parts) {
  $rel = Join-Path (Join-Path $Build $p.dir) "Release"
  $p.vst3 = Join-Path $rel ("VST3\" + $p.name + ".vst3")
  $p.exe  = Join-Path $rel ("Standalone\" + $p.name + ".exe")
  foreach ($f in $p.vst3, $p.exe) { if (-not (Test-Path $f)) { throw "missing: $f" } }
  $cml = Get-Content (Join-Path $apps $p.cml) -Raw
  $p.id = [regex]::Match($cml, ($p.key + ' "([0-9.]+)"')).Groups[1].Value
  Copy-Item $p.vst3 (Join-Path $stage ($p.name + ".vst3")) -Recurse
  Copy-Item $p.exe $stage
}
foreach ($f in $pdf, $readme) { if (-not (Test-Path $f)) { throw "missing: $f" } }
Copy-Item $pdf, $readme $stage
#  a local build can leave a zero-byte moduleinfo.json (Smart App Control
#  blocks the helper that writes it); hosts scan the binary without it
Get-ChildItem $stage -Recurse -Filter "moduleinfo.json" | Where-Object { $_.Length -eq 0 } | Remove-Item -Force

$zip = Join-Path $site "Mixalot-VST3-win64.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path $stage -DestinationPath $zip

# ---- verify from the archive itself -------------------------------------------
$chk = Join-Path $env:TEMP "mixalot-zipcheck"
if (Test-Path $chk) { Remove-Item $chk -Recurse -Force }
Expand-Archive $zip $chk
$all = $true
foreach ($p in $parts) {
  $dll = Get-ChildItem $chk -Recurse -Filter ($p.name + ".vst3") -File | Select-Object -First 1
  $sx  = Get-ChildItem $chk -Recurse -Filter ($p.name + ".exe") -File | Select-Object -First 1
  $okDll = (Get-FileHash $dll.FullName).Hash -eq (Get-FileHash (Join-Path $p.vst3 ("Contents\x86_64-win\" + $p.name + ".vst3"))).Hash
  $okExe = (Get-FileHash $sx.FullName).Hash -eq (Get-FileHash $p.exe).Hash
  $okId  = [IO.File]::ReadAllText($dll.FullName, [Text.Encoding]::ASCII).Contains($p.id)
  "{0,-15} plug-in identical={1} standalone identical={2} build id {3} inside={4}" -f $p.name, $okDll, $okExe, $p.id, $okId
  if (-not ($okDll -and $okExe -and $okId)) { $all = $false }
}
$n = (Get-ChildItem $chk -Recurse -File).Count
$top = (Get-ChildItem $chk | Select-Object -First 1).Name
"zip {0:N0} bytes, {1} files under {2}" -f (Get-Item $zip).Length, $n, $top
if (-not $all) { throw "the archive is not the build" }
Remove-Item $chk -Recurse -Force
