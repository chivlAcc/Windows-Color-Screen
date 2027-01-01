# Color

An ultra-lightweight native Windows app that displays a solid fullscreen color—built in pure C + Win32 GDI with **no C runtime**, **no external dependencies**, **no config files**, and **no saved presets**.

Useful for dead-pixel checks, screen cleaning, bias lighting, OLED black-screen testing, or keeping a monitor pure black/white with virtually zero overhead.

## Highlights

- **Tiny standalone binary:** ~4–6 KB `.exe` (no VC++ redistributable or runtime DLLs needed)
- **Minimal RAM:** **~1.3 MB** (or **~0.9 MB** trimmed with `/DTRIM_RAM`)
- **0% idle CPU:** Thread sleeps in `GetMessageW`—no timers, loops, or polling
- **Zero disk & network:** No config files, no registry keys, no cookies, no logs, no telemetry
- **No GPU context:** Pure 2D GDI (`FillRect`); initializes no Direct3D/OpenGL/Vulkan/Direct2D context
- **Lazy-loaded picker:** `comdlg32.dll` is not loaded unless you open the custom color dialog
- **Native builds:** Windows **x64** and **ARM64**

## Resource Comparison

| Implementation | Approx. RAM |
| :--- | :--- |
| HTML page in a browser | ~150–300 MB |
| Native Win32 (static CRT `/MT`) | ~1.5 MB |
| Native Win32 (Zero-CRT `/NODEFAULTLIB`) | **~1.3 MB** |
| Native Win32 (Zero-CRT + `/DTRIM_RAM`) | **~0.9 MB** |

*(Actual numbers vary slightly by Windows 10/11 build. Remaining memory is Windows' own per-process overhead for required OS DLLs such as `ntdll`, `kernelbase`, `user32`, and `gdi32`. Windows' Desktop Window Manager still composites the final screen image as it does for every app.)*

## Download & Run

1. Download **`color-x64.exe`** (Intel/AMD) or **`color-arm64.exe`** (Windows on ARM) from the **Releases** page.
2. Run it—no installation required.

It opens in fullscreen pure black with the cursor hidden.

*(Because the executables are unsigned, Windows SmartScreen may show a warning on first run.)*

## Controls

Use the keyboard or **right-click** anywhere for a temporary popup menu:

| Action | Key / Mouse |
| :--- | :--- |
| Pure Black (`#000000`) | `B` |
| Pure White (`#FFFFFF`) | `W` |
| Custom Color picker *(not saved on exit)* | `C` |
| Toggle Fullscreen ↔ Windowed | `F`, `F11`, or Double-click |
| Show / Hide Cursor | `H` |
| Open Menu | Right-click, Menu key, or `Shift+F10` |
| Exit | `Esc` or `Q` |

## Build from Source

Open a **Visual Studio Developer Command Prompt** in the repository folder and run:

```bat
cl /nologo /O1 /GS- /Fo"%TEMP%\color.obj" color.c /link /NODEFAULTLIB /ENTRY:Entry /SUBSYSTEM:WINDOWS /STACK:65536,4096 /OPT:REF /OPT:ICF kernel32.lib user32.lib gdi32.lib && del "%TEMP%\color.obj"
