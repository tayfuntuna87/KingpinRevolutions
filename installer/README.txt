KINGPIN REVOLUTIONS
===================

Visual, control and gameplay modernization for Kingpin: Life of Crime (1999):
high-resolution textures and models, normal maps, wet-surface reflections,
depth of field and light shafts, widescreen, right-click aim, dual pistols
(akimbo), ragdoll physics, gamepad support and a refreshed menu.

This package does NOT contain the original game files. You need your own copy
of Kingpin: Life of Crime (Steam or GOG). The installer takes the required
files from your installation and never writes to your original game folder.


INSTALLATION
------------
1. Extract the ENTIRE folder to your hard disk (do not run directly from a
   zip file or USB flash drive). Space required: ~2 GB. Do not put it under
   Program Files; Documents, Desktop, or D:\Games is recommended.
2. Run Setup.exe. It will automatically find your Kingpin installation (or
   ask you to select the folder). This takes a few minutes.
3. Launch the game with the "Kingpin Revolutions" Desktop shortcut.
   (Launch.cmd does the same thing.)

Running Setup.exe again is safe; your settings and saves are preserved.

Requirements: Windows 10 or 11, OpenGL-capable GPU, Kingpin v1.21
(Steam and GOG versions are already 1.21).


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


UNINSTALL
---------
Simply delete this folder and the Desktop/Start Menu shortcuts. Your original
Kingpin installation is completely untouched.


FILES
-----
kingpinrevolutions\pak1.pak   Core: menu, akimbo models, effect data, config
kingpinrevolutions\pak2.pak   High-resolution environment textures
kingpinrevolutions\pak3.pak   High-resolution character, object and weapon textures
kingpinrevolutions\gamex86.dll   Game logic
opengl32.dll                  Post-processing effects
wsock32.dll                   Kingpin 1.21 engine patch (MH); docs\mh-patch.txt


CREDITS & LEGAL
---------------
Kingpin: Life of Crime belongs to Xatrix Entertainment / Interplay / Cypress Hill.
This package is non-commercial and contains no original game assets.
wsock32.dll is MH's Kingpin patch (docs\mh-patch.txt).
