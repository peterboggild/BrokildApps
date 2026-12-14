# Cut the Organ Donor download and PROVE it: the plug-in and the standalone in
# the archive must be byte-identical to the build, and carry the build id.
#
#   powershell -ExecutionPolicy Bypass -File tools\make-zip.ps1 [-BuildDir <dir>]
#
# Relink cleanly before cutting: a standalone launched through a hash-nudging
# harness has extra bytes appended, and those must not ship. (Copied from
# Kickstart's; the guide stands in for the manual until that is written.)

param([string] $BuildDir = "C:\Users\peter\b\_build\OrganDonor\plugin")
$ErrorActionPreference = "Stop"

$site  = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)          # vst3-apps\organ-donor
$rel   = Join-Path $BuildDir "OrganDonor_artefacts\Release"
$vst3  = Join-Path $rel "VST3\Organ Donor.vst3"
$exe   = Join-Path $rel "Standalone\Organ Donor.exe"
$pdf   = Join-Path $site "Organ-Donor-Quick-Guide.pdf"
$readme = Join-Path $site "README.txt"
foreach ($f in $vst3, $exe, $pdf, $readme) { if (-not (Test-Path $f)) { throw "missing: $f" } }

$cml = Get-Content (Join-Path (Split-Path -Parent $PSScriptRoot) "CMakeLists.txt") -Raw
$id = [regex]::Match($cml, 'OD_BUILD_ID "([0-9.]+)"').Groups[1].Value

$stageRoot = Join-Path $env:TEMP "organ-donor-dist"
if (Test-Path $stageRoot) { Remove-Item $stageRoot -Recurse -Force }
$stage = Join-Path $stageRoot "Organ-Donor-VST3-win64"
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item $vst3 (Join-Path $stage "Organ Donor.vst3") -Recurse
Copy-Item $exe, $readme $stage
Copy-Item $pdf (Join-Path $stage "Organ Donor Quick Guide.pdf")

$zip = Join-Path $site "Organ-Donor-VST3-win64.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path $stage -DestinationPath $zip

# ---- verify from the archive itself -------------------------------------------
$chk = Join-Path $env:TEMP "organ-donor-zipcheck"
if (Test-Path $chk) { Remove-Item $chk -Recurse -Force }
Expand-Archive $zip $chk
$dll = Get-ChildItem $chk -Recurse -Filter "Organ Donor.vst3" -File | Select-Object -First 1
$sx  = Get-ChildItem $chk -Recurse -Filter "Organ Donor.exe" -File | Select-Object -First 1
$okDll = (Get-FileHash $dll.FullName).Hash -eq (Get-FileHash (Join-Path $vst3 "Contents\x86_64-win\Organ Donor.vst3")).Hash
$okExe = (Get-FileHash $sx.FullName).Hash -eq (Get-FileHash $exe).Hash
$txt = [IO.File]::ReadAllText($dll.FullName, [Text.Encoding]::ASCII)
$okId = $txt.Contains($id)
$n = (Get-ChildItem $chk -Recurse -File).Count
"zip {0:N0} bytes, {1} files; plug-in identical={2}; standalone identical={3}; build id {4} inside={5}" -f (Get-Item $zip).Length, $n, $okDll, $okExe, $id, $okId
if (-not ($okDll -and $okExe -and $okId)) { throw "the archive is not the build" }
Remove-Item $chk -Recurse -Force
