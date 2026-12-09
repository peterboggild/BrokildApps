# Screenshooter's screen grabber. Started once and kept idle; each line "g" on
# stdin makes it copy the whole virtual screen (all monitors, physical pixels)
# and write a 16-byte header (x, y, width, height as int32) followed by the
# raw BGRA pixels to stdout.
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
public static class Grab {
  [DllImport("user32.dll")] static extern bool SetProcessDpiAwarenessContext(IntPtr v);
  [DllImport("user32.dll")] static extern int GetSystemMetrics(int i);
  [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h);
  [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h, IntPtr dc);
  [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr dc);
  [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr dc);
  [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc, IntPtr o);
  [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr o);
  [DllImport("gdi32.dll")] static extern bool BitBlt(IntPtr d, int x, int y, int w, int h, IntPtr s, int sx, int sy, int rop);
  [DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr dc, ref BITMAPINFOHEADER bi, uint usage, out IntPtr bits, IntPtr sec, uint off);
  [StructLayout(LayoutKind.Sequential)] public struct BITMAPINFOHEADER {
    public int biSize, biWidth, biHeight; public short biPlanes, biBitCount;
    public int biCompression, biSizeImage, biXPelsPerMeter, biYPelsPerMeter, biClrUsed, biClrImportant;
  }
  public static void Init() { SetProcessDpiAwarenessContext(new IntPtr(-4)); }   // per-monitor v2
  static byte[] buf = new byte[0];
  public static void Once(Stream o) {
    int x = GetSystemMetrics(76), y = GetSystemMetrics(77), w = GetSystemMetrics(78), h = GetSystemMetrics(79);
    IntPtr sdc = GetDC(IntPtr.Zero), mdc = CreateCompatibleDC(sdc), bits;
    var bi = new BITMAPINFOHEADER { biSize = 40, biWidth = w, biHeight = -h, biPlanes = 1, biBitCount = 32 };
    IntPtr bmp = CreateDIBSection(sdc, ref bi, 0, out bits, IntPtr.Zero, 0);
    IntPtr old = SelectObject(mdc, bmp);
    BitBlt(mdc, 0, 0, w, h, sdc, x, y, 0x00CC0020);   // SRCCOPY
    int n = w * h * 4;
    if (buf.Length != n) buf = new byte[n];
    Marshal.Copy(bits, buf, 0, n);
    for (int i = 3; i < n; i += 4) buf[i] = 255;   // GDI leaves alpha undefined
    SelectObject(mdc, old); DeleteObject(bmp); DeleteDC(mdc); ReleaseDC(IntPtr.Zero, sdc);
    var hd = new byte[16];
    BitConverter.GetBytes(x).CopyTo(hd, 0); BitConverter.GetBytes(y).CopyTo(hd, 4);
    BitConverter.GetBytes(w).CopyTo(hd, 8); BitConverter.GetBytes(h).CopyTo(hd, 12);
    o.Write(hd, 0, 16); o.Write(buf, 0, n); o.Flush();
  }
}
'@
[Grab]::Init()
$out = [Console]::OpenStandardOutput()
$in = [Console]::In
while ($true) {
  $line = $in.ReadLine()
  if ($line -eq $null -or $line -eq 'q') { break }
  [Grab]::Once($out)
}
