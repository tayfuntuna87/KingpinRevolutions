# Kingpin Revolutions

A visual, control and gameplay modernization pack for **Kingpin: Life of Crime** (1999):
high-resolution textures and models, normal maps, wet-surface reflections, depth of field,
light shafts, widescreen, right-click aim, dual pistols (akimbo), ragdoll physics,
gamepad support and a refreshed menu.

> This package does **not** contain the original game. You need your own copy of
> Kingpin: Life of Crime (Steam or GOG). The installer takes what it needs from your copy
> and never writes to your original installation.

## Requirements

- Windows 10 or 11, a GPU with OpenGL support
- Kingpin: Life of Crime, **v1.21** (the Steam and GOG versions are 1.21)
- About 2 GB of free disk space

## Installation

1. Go to the [**Releases**](../../releases/latest) page and download `KingpinRev.zip` (~1.1 GB).
2. Extract the **whole** zip to a folder on your hard disk, for example `D:\Games\KingpinRev`
   or `Documents\KingpinRev`. Do not run it from inside the zip, and avoid `Program Files`.
3. Run **`Kurulum.exe`** (the installer; "Kurulum" means "setup"). It will:
   - verify the extracted files (SHA-256),
   - find your Kingpin installation (Steam/GOG; it asks for the folder if it can't find it),
   - copy your original `main` folder next to the mod,
   - create `kingpinrevolutions.exe` by applying a 33-byte menu patch to a *copy* of your own `kingpin.exe`,
   - write an initial `config.cfg` and create Desktop and Start Menu shortcuts.
4. Start the game with the **Kingpin Revolutions** shortcut (or `Baslat.cmd`).
   Do not double-click `kingpinrevolutions.exe` directly: the mod folder is selected by the
   shortcut's `+set game kingpinrevolutions` argument.

Running `Kurulum.exe` again is safe; your settings and saves are kept.

Windows SmartScreen or your antivirus may warn about `Kurulum.exe` because it is unsigned.
Its full source is in [`installer/kurulum.c`](installer/kurulum.c).

### Installer options

| Option | Meaning |
|---|---|
| `--sessiz` | Silent mode (no prompts) |
| `--kisayol-yok` | Do not create shortcuts |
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

Delete the folder and the shortcuts. Your original Kingpin installation is untouched.

## Troubleshooting

- **Installer says the Kingpin version is not 1.21**: it only patches the known v1.21
  `kingpin.exe`. Open an issue with your store (Steam/GOG) and the installer message.
- **"ReadLevel: function pointers have moved"** when loading an old save: the save was made
  with an older build of the game DLL. New saves work.
- Settings and saves live in `kingpinrevolutions\` (`config.cfg`, `save\`).

## What is in the package

| File | Purpose |
|---|---|
| `kingpinrevolutions\pak1.pak` | Core: menu, akimbo models, effect data, config |
| `kingpinrevolutions\pak2.pak` | High-resolution environment textures |
| `kingpinrevolutions\pak3.pak` | High-resolution character, object and weapon textures |
| `kingpinrevolutions\gamex86.dll` | Game logic (must stay a loose file) |
| `opengl32.dll` | OpenGL wrapper with the post effects ([`wrapper/wrapper.c`](wrapper/wrapper.c)) |
| `wsock32.dll` | MH's Kingpin 1.21 engine patch (see `belgeler\mh-patch.txt`) |

## Building from source

`installer/` holds the installer source and the script that assembles the package
(`dagitim_olustur.py`). It expects the original development tree layout, so it is provided
for reference rather than as a ready-to-run build.

## Credits and legal

- Kingpin: Life of Crime and all its original assets belong to their respective rights
  holders and are not included here.
- `wsock32.dll`: MH's engine patch for Kingpin 1.21, redistributed with its original notes.
- Textures, effects, akimbo work and installer: the Kingpin Revolutions author.
