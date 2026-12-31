# Cut the Pocket Dimension download and prove it.
#
#   powershell -ExecutionPolicy Bypass -File tools\make-zip.ps1 [-BuildDir <cmake build folder>] [-Expect 261231.4] [-Out <file.zip>]
#
# -Expect is the build id that must be inside the plug-in and the standalone; without it, the one in CMakeLists.txt.
# It must also stand in README.txt. The finished archive is unpacked again and every file in it compared with its source,
# and nothing else may be in it. Program files are only read, never changed.
# ASCII only: Windows PowerShell 5.1 reads a file without a BOM as ANSI.

param(
  [string] $BuildDir = "C:\Users\peter\b\_build\PocketDimension\plugin",
  [string] $Expect = "",
  [string] $Out = ""
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$site   = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)          # vst3-apps\pocket-dimension
$rel    = Join-Path $BuildDir "PocketDimension_artefacts\Release"
$bundle = Join-Path $rel "VST3\Pocket Dimension.vst3"
$dll    = Join-Path $bundle "Contents\x86_64-win\Pocket Dimension.vst3"
$exe    = Join-Path $rel "Standalone\Pocket Dimension.exe"
$pdf    = Join-Path $site "Pocket-Dimension-Manual.pdf"
$readme = Join-Path $site "README.txt"
foreach ($f in $bundle, $dll, $exe, $pdf, $readme) { if (-not (Test-Path -LiteralPath $f)) { throw "missing: $f" } }

if ($Expect -eq "") {
  $cml = [IO.File]::ReadAllText((Join-Path (Split-Path -Parent $PSScriptRoot) "CMakeLists.txt"))
  $Expect = [regex]::Match($cml, 'PD_BUILD_ID "([0-9.]+)"').Groups[1].Value
}
function Test-Inside([string] $file, [string] $text) {
  # the id must stand alone: 261231.4 must not be found in 261231.41
  $s = [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($file))
  return [regex]::IsMatch($s, "(?<![0-9])" + [regex]::Escape($text) + "(?![0-9])")
}
foreach ($f in $dll, $exe, $readme) { if (-not (Test-Inside $f $Expect)) { throw "build id $Expect is not in $f" } }

# what goes in: name in the archive -> file on disk
$root = "Pocket-Dimension-VST3-win64"
$want = [ordered]@{}
$base = (Resolve-Path -LiteralPath $bundle).Path
foreach ($f in Get-ChildItem -LiteralPath $base -Recurse -File) {
  if ($f.Length -eq 0) { continue }                                       # an empty moduleinfo.json is worse than none
  $want["$root/Pocket Dimension.vst3" + $f.FullName.Substring($base.Length).Replace("\", "/")] = $f.FullName
}
$want["$root/Pocket Dimension.exe"] = $exe
$want["$root/Pocket-Dimension-Manual.pdf"] = $pdf
$want["$root/README.txt"] = $readme

if ($Out -eq "") { $Out = Join-Path $site "$root.zip" }
if (Test-Path -LiteralPath $Out) { Remove-Item -LiteralPath $Out -Force }
$z = [IO.Compression.ZipFile]::Open($Out, "Create")
try { foreach ($k in $want.Keys) { [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, $want[$k], $k, "Optimal") } } finally { $z.Dispose() }

# unpack it again and compare
$check = Join-Path $env:TEMP ("pocket-zipcheck-" + [Guid]::NewGuid().ToString("N"))
[IO.Compression.ZipFile]::ExtractToDirectory($Out, $check)
$bad = 0; $got = @(Get-ChildItem -LiteralPath $check -Recurse -File)
foreach ($k in $want.Keys) {
  $f = Join-Path $check ($k.Replace("/", "\"))
  if (-not (Test-Path -LiteralPath $f)) { "MISSING  $k"; $bad++; continue }
  $same = (Get-FileHash -LiteralPath $f).Hash -eq (Get-FileHash -LiteralPath $want[$k]).Hash
  "{0}  {1,12:N0}  {2}" -f $(if ($same) { "same   " } else { $bad++; "DIFFERS" }), (Get-Item -LiteralPath $f).Length, $k
}
if ($got.Count -ne $want.Count) { "the archive holds $($got.Count) files, expected $($want.Count)"; $bad++ }
Remove-Item -LiteralPath $check -Recurse -Force
if ($bad) { throw "$bad problem(s): do not publish this archive" }
"{0}`n{1:N0} bytes, {2} files, build {3}" -f $Out, (Get-Item -LiteralPath $Out).Length, $got.Count, $Expect
