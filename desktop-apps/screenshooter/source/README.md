# Screenshooter

Press **Alt+Shift+S**, drag a rectangle, paste. That's all.

- The screen freezes and dims; drag over the part you want. Release copies it to the
  clipboard at full resolution (PNG and an ordinary bitmap, so any program can paste it).
- **Esc** or right-click cancels.
- **Ctrl+Alt+S** instead opens the area in its own window, where it was on the screen:
  press **A** and drag for an arrow, **F** and drag to draw freehand (white line with a black
  contour), **Ctrl+Z** undoes, **Ctrl+C** copies the picture with the drawing, shows "Copied" on it and closes the
  window after 0.3 s; **Esc** closes without copying.
  **T** and click writes text in the same white letters with a black contour: type, Enter for
  a new line, Backspace, **Up/Down** changes the font (8 fonts), the mouse wheel the size,
  Esc or a click elsewhere ends the text (Esc again closes the window). Font and size are remembered.
  Pressing A, F or T again turns the tool off. Ctrl+Alt+S was free system-wide and types nothing
  on the Danish keyboard; inside Ableton Live it toggles the Sends and in Word it splits the
  window, and those two no longer work while Screenshooter runs.
- Tray icon (corner brackets with a red dot): click it to capture; right-click to capture and
  draw, change either hotkey (copy: Alt+Shift+S, Ctrl+Shift+Alt+S, PrintScreen; draw:
  Ctrl+Alt+S, Ctrl+Shift+Alt+S, Off), turn "Start with Windows" on or off, or quit.
- Starts with Windows (set on first run).

## Where things are

- Source: `app/` (Electron: `main.js`, `overlay.html`, `editor.html`, `preload.js`, `grab.ps1`).
- Installed: `%LOCALAPPDATA%\Screenshooter\Screenshooter.exe` (Electron runtime with the app
  in `resources\app`), shortcuts "Screenshooter" on the desktop and in
  the Start menu (opening one while it runs takes a shot). Icon: `app/icon.ico`, drawn by
  `node make-icon.js`.
- Settings and log: `%APPDATA%\Screenshooter\settings.json`, `screenshooter.log`.

## Rebuild / reinstall after changing `app/`

```
node install.js
```

Electron itself lives outside Dropbox in `%LOCALAPPDATA%\screenshooter-deps`
(`npm install electron` there if it is missing).

Test without installing: `electron.exe app --selftest` grabs the screen, drags 400 x 300
through the overlay's own mouse handlers and prints the timings and the clipboard size. Add `--draw` to test the drawing window
(draws a freehand line and an arrow, undoes, copies).

## How it is fast

The grab is a PowerShell helper kept idle in the background that copies the desktop
with BitBlt (~50 ms for 2560 x 1440). Electron's own `desktopCapturer` takes ~450 ms and
is only the fallback. The overlay windows (one per monitor) are made in advance, so the
hotkey only grabs, hands the picture over and shows them: about 120 ms from key to overlay.

Note: Electron 45 replaced `clipboard.writeImage` with the async W3C API
(`clipboard.write([new ClipboardItem({'image/png': blob})])`).
