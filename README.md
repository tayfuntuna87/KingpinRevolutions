# Kingpin Revolutions

A visual, control and gameplay modernization pack for **Kingpin: Life of Crime** (1999):
high-resolution textures and models, normal maps, wet-surface reflections, depth of field,
light shafts, widescreen, right-click aim, dual pistols (akimbo), ragdoll physics,
gamepad support and a refreshed menu.

> This package does **not** contain the original game. You need your own copy of
> Kingpin: Life of Crime (Steam or GOG). Neither installation method modifies your original
> `kingpin.exe` on disk.

## Requirements

- Windows 10 or 11, a GPU with OpenGL support
- Kingpin: Life of Crime, **v1.21** (Steam and GOG versions are 1.21)
- About 2 GB of free disk space

## Installation

Go to the [**Releases**](../../releases/latest) page and download `KingpinRev.zip` (~1.1 GB).
You can install it **with the installer** or **portable (without running any installer)**:

### Option A: Using `Setup.exe` (recommended for a separate folder)

1. Extract the **whole** zip to a clean folder on your hard disk, for example `D:\Games\KingpinRev`
   or `Documents\KingpinRev`. Do not run it from inside the zip, and avoid `Program Files`.
2. Run **`Setup.exe`**. It will:
   - verify the extracted mod files (SHA-256),
   - find your Kingpin installation (Steam/GOG; it asks for the folder if it can't find it),
   - copy your original `main` folder, `kingpin.exe` (as `kingpinrevolutions.exe`), and `ref_gl.dll`
     into the mod folder without modifying your original installation,
   - create Desktop and Start Menu shortcuts (and keep existing `config.cfg` / saves).
3. Start the game with the **Kingpin Revolutions** shortcut (or `Launch.cmd`).

### Option B: Portable / No Installer

If you prefer not to run `Setup.exe`:

1. Extract `KingpinRev.zip` directly into your existing Kingpin folder (next to `kingpin.exe`,
   `ref_gl.dll`, and the `main\` folder) — **or** copy `kingpin.exe`, `ref_gl.dll`, and `main\`
   from your Kingpin installation into the extracted `KingpinRev` folder.
2. Delete `Setup.exe` if you want; it is not needed at runtime.
3. Run **`Launch.cmd`** (or launch `kingpin.exe +set game kingpinrevolutions`).

> **Note:** Do not double-click `kingpin.exe` or `kingpinrevolutions.exe` directly without
> `+set game kingpinrevolutions`, otherwise the vanilla game will launch instead of the mod.

### Installer CLI options

| Option | Meaning |
|---|---|
| `--silent` | Silent mode (no prompts) |
| `--no-shortcut` | Do not create shortcuts |
| `--kingpin <dir>` | Use this Kingpin folder instead of auto-detecting |

## Controls

| Key | Action | Key | Action |
|---|---|---|---|
| Right mouse | Aim | F | Flashlight |
| R | Reload | E | Interact / loot |
| 1-8 | Weapons | Q | Holster weapon |
| F6 / F9 | Quick save / load | | |

Find a second pistol to use dual pistols (akimbo). If your GPU is weak, open the console
(`` ` `` key) and type `gl_multisample 0` to turn off anti-aliasing.

## Uninstall

- If you used **Option A**: delete the `KingpinRev` folder and the shortcuts. Your original
  Kingpin installation is untouched.
- If you used **Option B** inside your Kingpin folder: delete `Setup.exe`, `Launch.cmd`,
  `README.txt`, `opengl32.dll`, `wsock32.dll`, `kingpin.ini`, `docs\`, and `kingpinrevolutions\`.

## Troubleshooting

- **Game launches in vanilla mode (no mod menu / textures):**
  You probably ran `kingpin.exe` or `kingpinrevolutions.exe` directly. Always start via the
  **Kingpin Revolutions** shortcut or `Launch.cmd` (which passes `+set game kingpinrevolutions`).
- **Steam or GOG `kingpin.exe` previously gave a "not v1.21" error:**
  `Setup.exe` no longer rejects Steam/GOG `kingpin.exe` variants by fixed SHA-256, and the
  menu/raytrace patch is now applied in memory by `opengl32.dll` at launch. If you are on a
  much older pre-1.21 retail disc install (v1.0/v1.1), install the official Kingpin 1.21 patch
  first so `wsock32.dll` and the gameplay DLL match.
- **Steam Overlay / Steam DRM issues:**
  If Steam refuses to launch `kingpinrevolutions.exe` from outside the Steam folder, either
  use **Option B (Portable)** inside your Steam Kingpin folder or launch via Steam with
  `+set game kingpinrevolutions` in Launch Options.
- **Windows SmartScreen or antivirus flags `Setup.exe`, `opengl32.dll`, or `wsock32.dll`:**
  These binaries are unsigned, and DLL wrappers (`opengl32.dll` / `wsock32.dll`) can trigger
  heuristic false positives. Restore any quarantined file and add an exclusion for the mod
  folder. Full source for the installer and OpenGL wrapper is in this repository.
- **Cannot write to folder / settings don't save:**
  Do not place the mod inside `Program Files`. Move it to `D:\Games\KingpinRev` or
  `Documents\KingpinRev`.
- **Low FPS or graphical glitches on older GPUs:**
  Open the console (`` ` ``) and run `gl_multisample 0`. Settings and saves live in
  `kingpinrevolutions\config.cfg` and `kingpinrevolutions\save\`.
- **"ReadLevel: function pointers have moved" when loading an old save:**
  The save was created with an older build of `gamex86.dll`. Start a new game or load a
  newer save.

## What is in the package

| File | Purpose |
|---|---|
| `kingpinrevolutions\pak1.pak` | Core: menu, akimbo models, effect data, config |
| `kingpinrevolutions\pak2.pak` | High-resolution environment textures |
| `kingpinrevolutions\pak3.pak` | High-resolution character, object and weapon textures |
| `kingpinrevolutions\gamex86.dll` | Game logic (must stay a loose file) |
| `opengl32.dll` | OpenGL wrapper with post effects & runtime menu patch ([`wrapper/wrapper.c`](wrapper/wrapper.c)) |
| `wsock32.dll` | MH's Kingpin 1.21 engine patch (see `docs\mh-patch.txt`) |

## Building from source

`installer/` holds the installer source and the script that assembles the package
(`dagitim_olustur.py`). It expects the original development tree layout, so it is provided
for reference rather than as a ready-to-run build.

## Credits and legal

- Kingpin: Life of Crime and all its original assets belong to their respective rights
  holders and are not included here.
- `wsock32.dll`: MH's engine patch for Kingpin 1.21, redistributed with its original notes.
- Textures, effects, akimbo work and installer: Tayfun Tuna (Kingpin Revolutions).
