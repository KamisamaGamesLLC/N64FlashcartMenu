## In-game menu panel

This page is a design note. The current menu does **not** draw an in-game panel.

### Goal

An opt-in panel, default off, that can pause a running game and offer at least:

- Resume
- Exit to menu
- Toggle GameShark-style cheats, if that can be done without corrupting the game

### Why this is not shipped yet

A working panel has to take over the running game safely:

1. Hook an interrupt the game already uses, usually VI, without breaking the game's own handler.
2. Save CPU, RSP, RDP, VI, and audio state.
3. Draw a framebuffer overlay with the game's current video mode.
4. Read the controller without fighting the game's PIF traffic.
5. Restore everything on Resume.
6. On Exit to menu, flush cartridge saves, then reboot into the menu.

The community fork `john-steinmeyer/sc64-savestates` does this with a large resident hook: `src/boot/hook/hook.c`, `monitor.S`, `ss_overlay.c`, and related blobs. That code is based on menu 0.3.4, was tested on a stock N64, and is tightly coupled to save states and a virtual Controller Pak. Copying it onto the current menu, and onto a ModRetro M64, would be a large low-level port.

The in-game reset combo in this stack is a smaller first step: it can return to the menu, but it does not pause the game or draw a panel.

No SummerCart64 firmware or FPGA change is required for a software overlay. The missing work is N64-side hook, state save/restore, and drawing. Firmware help would only matter if a later design wanted cart-side hotkeys or a guaranteed reboot path.

### Scaffolding in this branch

- `src/boot/in_game_panel.h` documents the intended boot-time install API.
- `src/boot/in_game_panel.c` refuses to install and is **not** called from `boot()`.
- No menu setting enables the panel, so a half-working overlay cannot be turned on by accident.

### What a finished implementation still needs

- A resident hook that can coexist with the current cheat engine and in-game reset payload.
- Safe VI/RDP takeover and restore on stock N64 first, then M64.
- A pause combo that does not collide with the reset combo.
- Cheat toggles that edit the installed cheat list or re-apply writes without leaving the game.
- Hardware testing on a stock N64 before any M64 claim.
