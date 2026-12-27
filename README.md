# Lz's Internal

An ImGui menu for Dying Light 1. Spawn stuff, edit money and toggle some cheats.

It's made for offline play. Please don't use it on other people.

## Features

- Spawn items and entities (by ID/name or from a searchable list, with favourites)
- Set money, Hellraid cash and crafting item amounts
- Add XP to any skill, or max them one by one or all at once
- Free crafting, no crafting waste, instant lockpicking
- God mode, unlimited ammo, shoot without ammo, rapid fire, no recoil
- Unbreakable melee, weapon duplication, weapons in safe zones
- No grabs, unlimited breath, infinite grapple
- Fly mode, speed hack, high jump, FOV changer
- Teleport to preset locations or your own saved spots
- Zombie resizing and custom gravity
- Watermark and an on screen list of what's turned on
- Hold to fire (might be broken with melee weapons)
- Rebindable hotkeys, all cheats off and unload buttons

## Requirements

To play:

- Dying Light 1 on 64-bit Windows, running in DX11
- A DLL injector

To build:

- Visual Studio with the "Desktop development with C++" workload
- [CMake](https://cmake.org/download/) 3.20 or newer, added to your PATH
- [Git](https://git-scm.com/downloads)
- An internet connection for the first build (it downloads ImGui and MinHook)

It only works with the game version it was made for, so an update can break it.

## Building

Double-click `build.bat`.

Or do it by hand from the project folder:

```
cmake -B build -A x64
cmake --build build --config Release
```

The DLL ends up in `build\Release\DL1_Menu.dll`.

If the build acts weird, delete the `build` folder and try again. Your settings file lives in there if you inject from it, so back that up first.

## Usage

Start the game, load your save and inject the DLL. Back up your save first.

- Insert: show/hide the menu
- F2 / F3: spawn the typed item / entity
- F4 / F5: spawn the selected item / entity from the list
- G: fly (WASD to move, Space up, Shift down)
- F6: god mode
- F7: unlimited ammo
- F8: speed hack
- F9: high jump
- F11: hold to fire
- Home: save a teleport spot
- Page Down: teleport to the selected spot
- End: all cheats off

F6 to F11, End, Home and Page Down can be changed on the Settings page. Holding F2-F5 keeps spawning.

Settings are saved to `LzInternal.ini` next to the DLL.

## Credits

Rebuilt using an existing DL1 spawner and two other internals as reference. Uses [Dear ImGui](https://github.com/ocornut/imgui) and [MinHook](https://github.com/TsudaKageyu/minhook).

## VERSION 2.0 UPDATE:

Added a new FUN tab which features the following:

- Entity scale (entities which are spawned by the menu, not world entities)
- Gravity options (only 2 options right now being moon gravity and a custom gravity slider) (send those zombies into space)

## VERSION 2.1 UPDATE:

- Added XP granting to the Inventory tab
- Added a sun colour changer to the Fun tab (currently unstable and I'm working on a fix)
- Entities now properly scale (they were unstable before)
- Gravity now works fully and defaults to moon gravity when toggled but can be changed

## TO DO FOR VERSION 2.2:

- Properly name the skills in the Inventory menu so you know what you're adding XP to
- Fix the sun colour changer so it works consistently rather than not at all
- Work out how the game writes XP to survivor level (skill 3) and why adding XP normally doesn't work

## VERSION 2.2:

- Menu overhaul (this was gonna be pushed out before but I don't know how to work with imGui properly so it looked shit :/)
- Skill 3 (Survivor) now accepts adding XP like the others
- Watermark of "Lz's Internal" added to the top left of the screen
- Toggled modules list defaulting to top right
- Both the watermark and the module list can be toggled on the settings page
- Unload button moved to the settings page
- Stability fixes to stop crashes that occured when entering the elevator in the tower

## VERSION 2.3:

- Skills are now properly named, with a Max button for each and a Max all button
- Added teleporting, with preset locations (The Tower, Rais and both sides of the bridge) and your own saved spots, both showing co-ordinates
- Made the watermark simpler
- Removed the sun colour changer because it never worked
- Cleaned up the code and split it into separate files

## VERSION 2.4:

- Scrapped version 3.0 features entirely
- Added the ability to refill ammo under the Inventory tab
- Added infinite stamina (unstable but works for now)

## As of the 29th of December 2026, this project will come to a halt as I won't be home to continue it. Once I have returned, I will be adding the features that I've had planned for quite a bit

## FEATURES PLANNED FOR VERSION 2.5:

- Add more stuff to the Fun tab
- Repair melee weapon without the use of unbreakable melee
- Other stupid things
- More features will probably come up once I return home but for now, the project will stay as is