# maz_pen

**by mani_maz**

**English** | [فارسی](README.fa.md)

[![Build](https://github.com/mani-maz/maz_pen/actions/workflows/build.yml/badge.svg)](https://github.com/mani-maz/maz_pen/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/mani-maz/maz_pen)](https://github.com/mani-maz/maz_pen/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

A tiny, fast screen annotation tool for Windows. Draw, highlight, add text and numbered markers, point with a laser,
spotlight an area or magnify it live — on top of any app, for lessons, presentations, screen recordings and reviews.

- **Tiny:** the program is about 1.2 MB (the installer is about 0.5 MB), uses very little memory, and needs no runtime or .NET.
- **Made for pens and tablets:** pressure, eraser end, side button and palm rejection.
- **Private:** no network access, no telemetry, no account. Everything stays on your computer.
- **English and Persian (فارسی)** interface, including a fully mirrored right-to-left layout.

<!-- Add screenshots here: put images in docs/images/ and reference them, e.g.
![Toolbar](docs/images/toolbar.png) -->

## Download

Go to the **[Releases page](https://github.com/mani-maz/maz_pen/releases/latest)** and download one of:

| File | Description |
|---|---|
| `maz_pen-Setup-*.exe` | Installer (recommended). Installs for the current user, no administrator rights needed. |
| `maz_pen-portable.exe` | Single file. Run it from anywhere, no installation. |
| `SHA256SUMS.txt` | SHA-256 checksums of the files above. |

**Requirements:** Windows 10 or 11, 64-bit. Windows 10 version 2004 or newer is recommended (it lets the live magnifier and
screenshots leave the toolbar out of the picture).

### Windows SmartScreen warning

The program is **not code-signed** (code-signing certificates cost money), so Windows may show *"Windows protected your PC"*
the first time you run it. Click **More info → Run anyway**.

You can check that your download is exactly what was built from this repository:

```powershell
Get-FileHash .\maz_pen-Setup-2.0.2.exe -Algorithm SHA256
```

Compare the result with `SHA256SUMS.txt` on the release page. All source code is in this repository and every release is
built automatically by GitHub Actions (see the **Actions** tab), so you can audit or build it yourself.

## Quick start

1. Start **maz_pen**. A slim toolbar appears on the left edge of the screen (drag the dotted handle to move it).
2. Pick the **pen** and draw anywhere on the screen.
3. Click the **mouse** button (or press `Esc`) to use Windows normally — your drawings stay visible.
4. **Eye** button or `Ctrl+Shift+D` hides/shows the drawings. The **arrow** button or `Ctrl+Shift+M` collapses the toolbar into a small icon.
5. The tray icon (next to the clock) offers the same actions and **Quit**.

## Tools

| Tool | What it does |
|---|---|
| Select / move | Click a stroke or shape to select it; drag to move, drag the corner handles to resize, change colour/size from the colour menu, `Delete` removes it. |
| Pen | Smooth freehand drawing with adjustable smoothing, optional pen-pressure width and optional shape recognition (circle, rectangle, straight line). |
| Highlighter | Semi-transparent marker. |
| Eraser | Pixel eraser or "whole stroke / shape" eraser. |
| Shapes | Line, arrow, circle, rectangle, cross, check mark. Click without dragging to stamp a default-sized shape. |
| Text | Click, type (English or Persian), `Enter` to place, `Shift+Enter` for a new line, `Esc` to cancel, `Ctrl+V` pastes. |
| Numbering | Click to place markers 1, 2, 3 … |
| Laser pointer, Spotlight, Magnifier (2×–4×, live), Mouse halo | Presentation tools. Clicks pass through to the app below. |
| Fading ink | Strokes disappear by themselves after a few seconds (great for lessons). |
| Presets | Save the current tool + colour + size (up to 9). Apply with the buttons or with keys `1`–`9`; right-click a preset to delete it. |
| Radial menu | Right-click (or the pen side button) opens a quick menu with 8 tools and 8 colours. |

Open the **colour/size** button (the coloured dot) to change colour, size, smoothing, pressure, shape recognition, fading ink,
eraser mode and presets for the active tool.

## Keyboard shortcuts

**Global** (work from any app):

| Keys | Action |
|---|---|
| `Ctrl+Shift+D` | Hide / show drawings |
| `Ctrl+Shift+M` | Collapse / open the toolbar |
| `Ctrl+Shift+Space` | Switch between drawing and mouse mode |
| `Ctrl+Z`, `Ctrl+Y`, `Ctrl+Shift+Z` | Undo / redo — only while in drawing mode |

**In drawing mode:**

| Keys | Action |
|---|---|
| `Ctrl+S` | Save a screenshot with the drawings |
| `Ctrl+Shift+S` | Save the drawings alone as a transparent PNG |
| `Ctrl+C` | Copy a screenshot with the drawings to the clipboard |
| `Ctrl+Alt+S` / `Ctrl+O` | Save / open a project (`.spen`) |
| `Ctrl+Delete` | Clear everything (undoable) |
| `Delete` | Delete the selected item |
| `[` and `]` | Smaller / larger tool size |
| `1` – `9` | Apply a preset |
| `Esc` | Close menus, deselect, then switch to mouse mode |
| `Ctrl+,` | Settings |

**Tool keys** (change them in *More → Settings*): `V` select, `P` pen, `H` highlighter, `E` eraser, `L` line, `A` arrow, `O` circle,
`R` rectangle, `X` cross, `K` check, `T` text, `N` numbering, `J` laser, `S` spotlight, `G` magnifier, `D` halo, `F` fading ink,
`Q` shape recognition, `M` mouse, `C` copy screenshot.
**Tap** a tool key to switch tools; **hold** it for more than about a third of a second to use the tool only while the key is down.

## Pens, tablets and touch

- Pressure sensitivity can be switched on/off (*Settings* or the pen's colour/size menu) — turn it off for plain handwriting.
- The **eraser end** of a pen erases automatically. A button mapped to "Eraser" in the pen driver also works while held.
- The pen **side button** can open the radial menu, act as an eraser while held, undo, or do nothing (*Settings*).
- Resting your palm while writing with a pen is ignored. Finger touch can be disabled completely in *Settings*.
- *Stroke smoothing* (0–10) reduces hand tremor; 3–5 is a good everyday value.

## Settings and data

*More (⋯) → Settings & shortcuts*: language, smoothing, pressure, pen side button, touch, **Start with Windows**
(starts as the small icon, not with the drawing layer), and editable tool keys.

- Settings are stored in `%APPDATA%\maz_pen\settings.ini` (settings from the earlier name *Screen Pen* are copied automatically on first start).
- "Start with Windows" adds one value named *maz_pen* under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`; the uninstaller removes it.
- Projects (`.spen`) are plain text files containing your strokes.
- **Privacy:** the program never connects to the internet. Screenshots and files are saved only where you choose.

**Uninstall:** *Settings → Apps → maz_pen → Uninstall* (or the Start-menu shortcut). To remove your settings too,
delete `%APPDATA%\maz_pen`.

## Build from source

The release binaries are cross-compiled on Linux (this is what GitHub Actions does). On Windows, use WSL.

```bash
sudo apt install g++-mingw-w64-x86-64-posix nsis

# unit tests of the platform-independent engine (any OS with g++)
g++ -std=c++17 -fsanitize=address,undefined -o engine_tests tests/test_engine.cpp src/engine.cpp && ./engine_tests

./build.sh                          # -> build/maz_pen.exe
cd installer && makensis installer.nsi   # -> build/maz_pen-Setup-<version>.exe
```

### Project layout

| Path | Contents |
|---|---|
| `src/engine.*` | Platform-independent core: strokes, hit-testing, smoothing, shape recognition, undo/redo, file format. Unit-tested. |
| `src/gfx.cpp` | GDI+ rendering, vector icons, embedded font, PNG export |
| `src/canvas.cpp` | Overlay window, mouse/pen/touch input (`WM_POINTER`), tools, text editing |
| `src/ui.cpp` | Toolbar, flyouts, tooltips, settings window, English/Persian strings and RTL layout |
| `src/pointer.cpp` | Laser, spotlight, magnifier, halo |
| `src/radial.cpp`, `src/shot.cpp`, `src/main.cpp` | Radial menu · screenshots/projects/startup · entry point, tray, hotkeys, settings file |
| `res/` | Icon, manifest, embedded font (+ its license) |
| `installer/` | NSIS installer script |

## Known limitations

- Not code-signed → SmartScreen warning (see above). No automatic updates yet.
- Tested mostly with a mouse and one pen; other pen drivers (Wacom, Huion, Surface …) may behave differently. Please report problems.
- Text editing is basic: you can type at the end and use Backspace (no cursor movement yet).
- All monitors share one canvas that spans the whole virtual desktop.
- Single-key shortcuts work while the drawing layer has keyboard focus.

## Contributing and bugs

Bug reports and ideas are welcome — open an [issue](https://github.com/mani-maz/maz_pen/issues) (the template asks for your Windows
version, input device and monitor setup, which helps a lot). Pull requests are welcome too; please run the engine tests first.

## Author

Made by **mani_maz**.

## License

[MIT](LICENSE). The Persian interface uses the **Vazirmatn** font (SIL Open Font License 1.1) — see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
