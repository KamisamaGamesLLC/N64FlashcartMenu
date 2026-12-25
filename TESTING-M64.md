# ModRetro M64 combined test checklist

This checklist covers the stacked fork build that includes Favorites, cheat lists, Transfer Pak, in-game reset, the in-game panel, and the theme system.

Use `sc64menu.n64` from the `m64-combined-preview-4` prerelease. The M64 is an FPGA N64 clone. If a low-level feature fails, note whether the same step works on a stock N64.

## Before you start

- Copy `sc64menu.n64` to the SD card root.
- Keep a backup of `menu/history.ini`, `menu/config.ini`, and save files.
- Confirm System Info says the Expansion Pak is inserted.
- Leave **In-Game Debug** On for this test. It is On by default in this preview.

## Diagnostic test

1. In Settings, turn **In-Game Reset** On, **In-Game Panel** On, and **In-Game Debug** On.
2. Launch Super Mario 64.
3. If a message says the feature cannot start, write down that message.
4. Look for a small red marker. No marker means the hook is not running.
5. Hold **L+R+Z+Start**. The panel should open.
6. Press **B** to resume, then hold **L+R+Z+A+B+Start**. The console should return to the menu.
7. Keep `sd:/menu/ingame_debug.txt`.

## Branding check

- On boot, the Kamisama lockup appears briefly.
- The file browser shows the emblem, **Kamisama Games**, a dark background, and an orange-red selection bar.
- Settings > General > Theme can switch to **Original** and back to **Kamisama**.
- Text stays readable on the TV or HDMI output.
- With the panel On, open the panel in a game that has box art. The thumbnail should appear beside Resume / Cheats / Exit.
- Open the panel in a game with no box art. The Kamisama emblem should appear instead.
- The panel must not need the SD card after the game has started.

## Not verified without hardware

- Theme readability on a CRT and on M64 HDMI
- In-game panel box art and emblem fallback
- Hook, Resume, and Exit on M64 firmware 1.27.4
