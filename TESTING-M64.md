# ModRetro M64 combined test checklist

This checklist covers the stacked fork build that includes Favorites, cheat lists, Transfer Pak, in-game reset, and the in-game panel.

Use `sc64menu.n64` from the `m64-combined-preview-3` prerelease. The M64 is an FPGA N64 clone. If a low-level feature fails, note whether the same step works on a stock N64.

## Before you start

- Copy `sc64menu.n64` to the SD card root.
- Keep a backup of `menu/history.ini`, `menu/config.ini`, and save files.
- Confirm System Info says the Expansion Pak is inserted.
- Leave **In-Game Debug** On for this test. It is On by default in this preview.

## Diagnostic test

Do this first. It shows where the in-game features stop.

1. In Settings, turn **In-Game Reset** On, **In-Game Panel** On, and **In-Game Debug** On.
2. Launch Super Mario 64.
3. If a message says the feature cannot start, write down that message. That means the menu skipped the hook.
4. If the game starts, look at the top-left of the picture for a small red marker.
   - No marker: the hook is not running.
   - Red marker: the hook is running.
5. Hold **L+R+Z+Start**. The panel should open. If the marker turns yellow and the panel does not open, the hook saw the combo but the overlay failed.
6. Resume with B, then hold **L+R+Z+A+B+Start**. The console should return to the menu.
7. After returning to the menu, open `sd:/menu/ingame_debug.txt` and keep that file.

The log records whether each setting was On, whether the boot path armed it, the detected memory size, and whether the watch register accepted a write.

## Other checks

- With both in-game settings Off, Super Mario 64 should play normally and show no marker.
- Repeat the diagnostic test with Ocarina of Time, GoldenEye 007, and Mario Kart 64.
- If a game fails, record the title, whether the launch message appeared, whether the marker appeared, whether the panel opened, and whether reset returned to the menu.

## Not verified without hardware

- Whether the redirected exception hook stays installed on M64 firmware 1.27.4
- Panel Resume, cheat toggle, and Exit
- Reset combo reboot back to the menu
