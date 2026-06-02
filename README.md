# SnapBack

SnapBack is a small Windows background utility for quickly switching application windows between maximized and floating states.

The app runs without a visible interface. When it is running, hold `Ctrl` and double-click a normal application window to maximize it. Hold `Ctrl` and double-click the same maximized window again to restore it to its previous floating position.

If a window was already maximized and SnapBack has no remembered floating position for it, the window is restored to the fallback rectangle configured in `SnapBack.cfg`.

## Features

- Runs in the background with no GUI.
- Uses `Ctrl + double-click` by default to avoid interfering with normal double-click behavior.
- Remembers each window's floating position before maximizing it.
- Restores maximized windows to their remembered floating position.
- Uses a configurable fallback floating rectangle.
- Ignores desktop and taskbar windows by default.
- Supports a single running instance by default.
- Uses `SnapBack.ico` as the executable icon.

## Configuration

SnapBack reads `SnapBack.cfg` from the same directory as `SnapBack.exe`. If the file does not exist, SnapBack creates it with default values.

Key settings:

```ini
enabled=true
singleInstance=true
centerDefaultRestore=true
ignoreSystemWindows=true
requireCtrlKey=true

defaultX=100
defaultY=100
defaultWidth=1000
defaultHeight=650

doubleClickTimeMs=0
doubleClickPixelTolerance=0
ignoredClasses=Shell_TrayWnd,Shell_SecondaryTrayWnd,Progman,WorkerW
```

`doubleClickTimeMs=0` uses the Windows double-click timing setting. `doubleClickPixelTolerance=0` uses the Windows double-click distance setting.

Set `requireCtrlKey=false` if you want plain double-clicks to trigger SnapBack.

## Building

SnapBack is built with MinGW on Windows.

Requirements:

- MinGW-w64 `g++`
- `windres`
- `mingw32-make`

Build:

```powershell
mingw32-make
```

Clean generated build files:

```powershell
mingw32-make clean
```

Run:

```powershell
.\SnapBack.exe
```

## Files

- `main.cpp`: background process, mouse hook, and window toggle behavior.
- `config.cpp`: config file creation and parsing.
- `includes.h`: shared declarations.
- `SnapBack.rc`: Windows resource file for the application icon.
- `SnapBack.ico`: executable icon.
- `Makefile`: MinGW build configuration.

## License

SnapBack is released under the MIT License. See `License.txt` for details.
