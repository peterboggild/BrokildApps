# Removes Screenshooter: stops it, removes it from start-up, deletes its folder and shortcuts.
Get-Process Screenshooter -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 700
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
foreach ($n in (Get-Item $run).Property) {
  if ((Get-ItemProperty $run).$n -like '*Screenshooter.exe*') { Remove-ItemProperty $run $n }
}
Remove-Item (Join-Path $env:LOCALAPPDATA 'Screenshooter') -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Screenshooter.lnk') -ErrorAction SilentlyContinue
Remove-Item (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Screenshooter.lnk') -ErrorAction SilentlyContinue
Write-Host 'Screenshooter removed. (Settings stay in %APPDATA%\Screenshooter; delete that folder too if you like.)'
