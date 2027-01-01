# The real standalone, driven over its debugging port:  powershell -File tools\live.ps1 [-Shot file.png]
# It runs on a desktop of its own (no window on the screen, no focus taken), the built file itself, with its files in a temporary
# folder (ANGST_USER_DIR), and its audio session is muted before a note is played. Only what is started here is stopped.
#   -Load measures what the panel costs (test/loadcheck.js), at -Width n if given.
#   -Memory measures what it holds in memory (test/memcheck.js), with one window and with three.
#   -Editor opens and closes the plug-in's own window twelve times and then three at once instead (anhost editor).
param([int]$Port = 9267, [string]$Shot = "", [switch]$Editor, [switch]$Load, [switch]$Memory, [string]$Js = "", [switch]$Wander, [int]$Width = 0,
      [string]$Build = "C:\Users\peter\b\_build\Angst\r2\plugin", [string]$Exe = "$Build\Angst_artefacts\Release\Standalone\Angst.exe")
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Text;
public static class Away {
  [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)] struct SI { public int cb; public string r, desktop, title; public int x,y,xs,ys,xc,yc,fill,flags; public short show, cb2; public IntPtr r2, i, o, e; }
  [StructLayout(LayoutKind.Sequential)] struct PI { public IntPtr p, t; public int pid, tid; }
  [DllImport("user32.dll", SetLastError=true, CharSet=CharSet.Unicode)] static extern IntPtr CreateDesktopW(string n, IntPtr a, IntPtr b, int f, uint acc, IntPtr s);
  [DllImport("kernel32.dll", SetLastError=true, CharSet=CharSet.Unicode)] static extern bool CreateProcessW(string app, StringBuilder cmd, IntPtr a, IntPtr b, bool inh, uint fl, IntPtr env, string dir, ref SI si, out PI pi);
  static IntPtr desk;
  public static int Start(string exe, string dir, string args) {
    if (desk == IntPtr.Zero) desk = CreateDesktopW("AngstTest", IntPtr.Zero, IntPtr.Zero, 0, 0x10000000, IntPtr.Zero);
    if (desk == IntPtr.Zero) return -1000 - Marshal.GetLastWin32Error();
    var si = new SI(); si.cb = Marshal.SizeOf(typeof(SI)); si.desktop = "AngstTest"; PI pi;
    return CreateProcessW(exe, new StringBuilder("\"" + exe + "\" " + args), IntPtr.Zero, IntPtr.Zero, false, 0, IntPtr.Zero, dir, ref si, out pi) ? pi.pid : -Marshal.GetLastWin32Error();
  }
  [ComImport, Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class Enumerator {}
  [Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IEnum { int EnumAudioEndpoints(int f, int m, out IColl c); }
  [Guid("0BD7A1BE-7A1A-44DB-8397-CC5392387B5E"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IColl { int GetCount(out int n); int Item(int i, out IDev d); }
  [Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDev { int Activate(ref Guid g, int c, IntPtr p, [MarshalAs(UnmanagedType.IUnknown)] out object o); }
  [Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMan { int a(); int b(); int GetSessionEnumerator(out ISes s); }
  [Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ISes { int GetCount(out int n); int GetSession(int i, [MarshalAs(UnmanagedType.IUnknown)] out object s); }
  [Guid("bfb7ff88-7239-4fc9-8fa2-07c950be9c6d"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ICtl { int a(); int b(); int c(); int d(); int e(); int f(); int g(); int h(); int i(); int j(); int k(); int GetProcessId(out int p); }
  [Guid("87CE5498-68D6-44E5-9215-6DA47EF883D8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IVol { int SetMasterVolume(float v, ref Guid g); int GetMasterVolume(out float v); int SetMute(bool m, ref Guid g); int GetMute(out bool m); }
  public static int Mute(int pid) {            // how many of its sessions are now muted, on every output
    int done = 0; IColl c; ((IEnum)new Enumerator()).EnumAudioEndpoints(0, 1, out c); int nd; c.GetCount(out nd);
    for (int k = 0; k < nd; ++k) { IDev d; c.Item(k, out d); var g = typeof(IMan).GUID; object o; if (d.Activate(ref g, 23, IntPtr.Zero, out o) != 0) continue; ISes s; ((IMan)o).GetSessionEnumerator(out s); int n; s.GetCount(out n);
      for (int i = 0; i < n; ++i) { object x; s.GetSession(i, out x); int p; ((ICtl)x).GetProcessId(out p); if (p != pid) continue; var e = Guid.Empty; ((IVol)x).SetMute(true, ref e); bool m; ((IVol)x).GetMute(out m); if (m) ++done; } }
    return done; }
}
'@
$dir = Join-Path $env:TEMP ("angst-live-" + [Guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory $dir | Out-Null
if ($Editor) { $Exe = "$Build\Release\anhost.exe" }
$result = Join-Path $dir "editor.txt"
$arg = if ($Editor) { 'editor "' + $result + '"' } else { "" }
$env:ANGST_USER_DIR = $dir
if ($Width -gt 0) { [IO.File]::WriteAllText((Join-Path $dir "Angst.settings"), "<?xml version=""1.0"" encoding=""UTF-8""?>`n<PROPERTIES>`n  <VALUE name=""width"" val=""$Width""/>`n</PROPERTIES>`n") }
$env:WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS = "--remote-debugging-port=$Port --remote-allow-origins=*"
$id = [Away]::Start($Exe, $dir, $arg)
if ($id -gt 0) { Start-Sleep -Milliseconds 900; if (-not $Editor -and -not (Get-Process -Id $id -ErrorAction SilentlyContinue)) { $id = 0 } }
# refused by Windows: build it again and try once more; if it is still refused, say so and leave it
if ($id -le 0) { Write-Output "NOT STARTED ($id): $Exe"; exit 126 }
if ($Editor) {
  for ($k = 0; $k -lt 400 -and -not (Test-Path $result); $k++) { Start-Sleep -Milliseconds 500 }
  Start-Sleep -Milliseconds 400
  $text = if (Test-Path $result) { Get-Content $result -Raw } else { "FAIL  no result" }
  Write-Output $text
  $opening = Join-Path $dir "opening.png"
  if ($Shot -and (Test-Path $opening)) { Copy-Item $opening $Shot }
  $code = if ($text -match "FAIL" -or $text -notmatch "done") { 1 } else { 0 }
}
$muted = 0
for ($k = 0; -not $Editor -and $k -lt 40 -and $muted -eq 0; $k++) { Start-Sleep -Milliseconds 250; $muted = [Away]::Mute($id) }
if (-not $Editor) { Write-Output "standalone $id on its own desktop, $muted audio session(s) muted"; $code = 3 }
if ($Editor) { }
elseif ($Load -and $muted -gt 0) { & node "$PSScriptRoot\..\test\loadcheck.js" $Port $id; $code = $LASTEXITCODE }
elseif ($Wander -and $muted -gt 0) { & node "$PSScriptRoot\..\test\wandercheck.js" $Port; $code = $LASTEXITCODE }
elseif ($Js -and $muted -gt 0) { & node $Js $Port $Shot; $code = $LASTEXITCODE }
elseif ($Memory -and $muted -gt 0) {
  $job = Start-Process node -ArgumentList "`"$PSScriptRoot\..\test\memcheck.js`"", $Port, $id, "`"$dir`"" -NoNewWindow -PassThru; $null = $job.Handle; $more = @()
  while (-not $job.HasExited) { Start-Sleep -Milliseconds 400; if ($more.Count -eq 0 -and (Test-Path "$dir\more.txt")) { foreach ($k in 1, 2) { $m = [Away]::Start($Exe, $dir, ""); if ($m -gt 0) { $more += $m; for ($q = 0; $q -lt 40 -and [Away]::Mute($m) -eq 0; $q++) { Start-Sleep -Milliseconds 250 } } } } }
  foreach ($m in $more) { Stop-Process -Id $m -Force -ErrorAction SilentlyContinue }; $code = $job.ExitCode }
elseif ($muted -gt 0) { & node "$PSScriptRoot\..\test\livecheck.js" $Port $dir $Shot; $code = $LASTEXITCODE }
else { Write-Output "no audio session to mute: nothing is played" }
$kids = Get-CimInstance Win32_Process -Filter "Name='msedgewebview2.exe'" | Where-Object { $_.CommandLine -like "*$(Split-Path $dir -Leaf)*" }
Stop-Process -Id $id -Force -ErrorAction SilentlyContinue
foreach ($p in $kids) { Stop-Process -Id $p.ProcessId -Force -ErrorAction SilentlyContinue }
Start-Sleep -Milliseconds 800
Remove-Item -Recurse -Force $dir -ErrorAction SilentlyContinue
exit $code
