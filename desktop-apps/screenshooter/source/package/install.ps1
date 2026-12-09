# Installs Screenshooter for the current user (no administrator rights needed):
# copies it to %LOCALAPPDATA%\Screenshooter, adds Start menu and desktop
# shortcuts and starts it. It then starts with Windows (the tray menu turns that off).
$ErrorActionPreference = 'Stop'
$src  = Join-Path $PSScriptRoot 'Screenshooter'
$dest = Join-Path $env:LOCALAPPDATA 'Screenshooter'
$exe  = Join-Path $dest 'Screenshooter.exe'
if (-not (Test-Path (Join-Path $src 'Screenshooter.exe'))) { throw "Screenshooter folder not found beside this script. Unzip the whole download first." }

Get-Process Screenshooter -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 700
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item (Join-Path $src '*') $dest -Recurse -Force
# Files from a download carry a "came from the internet" mark; remove it.
Get-ChildItem $dest -Recurse -File | Unblock-File

$w = New-Object -ComObject WScript.Shell
$ico = Join-Path $dest 'resources\app\icon.ico'
$links = @(
  (Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Screenshooter.lnk'),
  (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Screenshooter.lnk')
)
foreach ($l in $links) {
  $s = $w.CreateShortcut($l)
  $s.TargetPath = $exe; $s.WorkingDirectory = $dest; $s.IconLocation = "$ico,0"
  $s.Description = 'Screenshooter: hotkey, drag a rectangle, paste'
  $s.Save()
}
Start-Process $exe
Write-Host ''
Write-Host 'Screenshooter is installed and running (icon in the taskbar corner).'
Write-Host 'Alt+Shift+S: drag a rectangle, then paste.  Ctrl+Alt+S: the same, in a window to draw on.'
