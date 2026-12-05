KINGPIN REVOLUTIONS
===================

Visual, control and gameplay modernization for Kingpin: Life of Crime (1999):
high-resolution textures and models, normal maps, wet-surface reflections,
depth of field and light shafts, widescreen, right-click aim, dual pistols
(akimbo), ragdoll physics, gamepad support and a refreshed menu.

This package does NOT contain the original game files. You need your own copy
of Kingpin: Life of Crime (Steam or GOG).


INSTALLATION (2 OPTIONS)
------------------------
Option A - Installer (separate folder):
1. Extract the ENTIRE folder to your hard disk (do not run from inside a zip
   or under Program Files; Documents, Desktop, or D:\Games is recommended).
2. Run Setup.exe. It finds your Kingpin folder, copies main\ and executables,
   and creates Desktop/Start Menu shortcuts.
3. Launch with the "Kingpin Revolutions" shortcut or Launch.cmd.

Option B - Portable (no installer):
1. Extract this package directly into your existing Kingpin folder (next to
   kingpin.exe, ref_gl.dll, and main\), OR copy those files here.
2. Run Launch.cmd (or: kingpin.exe +set game kingpinrevolutions).

Never double-click kingpin.exe / kingpinrevolutions.exe directly without
+set game kingpinrevolutions, or the vanilla game will launch instead.


CONTROLS
--------
Right click    Aim                 F          Flashlight
R              Reload              E          Interact / loot
1-8            Weapons             Q          Holster weapon
F6 / F9        Quick save / load
Find a second pistol to dual-wield (akimbo).

Settings and saves are stored inside the kingpinrevolutions folder
(config.cfg, save). If your GPU is weak, open the console (` key) and type
gl_multisample 0 to disable anti-aliasing.


TROUBLESHOOTING
---------------
- Vanilla game launches instead of mod:
  Use Launch.cmd or the Desktop shortcut (+set game kingpinrevolutions).
- Antivirus / SmartScreen warning:
  Setup.exe, opengl32.dll and wsock32.dll are unsigned; restore from
  quarantine and allow the folder if blocked.
- Steam launch issues:
  Use Option B (Portable) inside your Steam Kingpin folder, or set
  +set game kingpinrevolutions in Steam Launch Options.
- Cannot save settings:
  Move the folder out of Program Files (e.g., D:\Games\KingpinRev).


FILES
-----
kingpinrevolutions\pak1.pak   Core: menu, akimbo models, effect data, config
kingpinrevolutions\pak2.pak   High-resolution environment textures
kingpinrevolutions\pak3.pak   High-resolution character, object and weapon textures
kingpinrevolutions\gamex86.dll   Game logic
opengl32.dll                  Post-processing effects & runtime menu patch
wsock32.dll                   Kingpin 1.21 engine patch (MH); docs\mh-patch.txt


CREDITS & LEGAL
---------------
Kingpin: Life of Crime belongs to Xatrix Entertainment / Interplay / Cypress Hill.
This package is non-commercial and contains no original game assets.
wsock32.dll is MH's Kingpin patch (docs\mh-patch.txt).
