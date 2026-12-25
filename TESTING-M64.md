# ModRetro M64 combined test checklist

This checklist covers the stacked fork build that includes:

1. Favorites / Recently Played expansion
2. Bigger cheat lists
3. Transfer Pak manager
4. Opt-in in-game reset
5. In-game panel design only (no panel should appear)

Use the combined `sc64menu.n64` from the top branch. The M64 is an FPGA N64 clone, and SummerCart64 does not officially support non-stock consoles. If a low-level feature fails, note whether the same step works on a stock N64.

## Before you start

- Copy `sc64menu.n64` to the SD card root.
- Keep a backup of `menu/history.ini`, `menu/config.ini`, and any `.datel` / save files.
- Have an Expansion Pak installed for cheats and in-game reset.
- Have at least 10 games, and preferably more than 32, for history testing.
- Optional: Transfer Pak + a battery-backed Game Boy / Game Boy Color cart.

## 1. Favorites and Recently Played

- [ ] Boot with an existing 8-entry `history.ini`. Old History and Favorites entries are still present and in order.
- [ ] Launch more than 8 different games. History grows past 8.
- [ ] Add more than 8 favorites. Favorites grows past 8.
- [ ] Fill History to 32 and Favorites to 64.
- [ ] On both tabs, scroll to the last entry with Up/Down and C-Up/C-Down.
- [ ] Launch a game from the bottom of History and from the bottom of Favorites.
- [ ] Remove a favorite from the middle of a long list with R. Entries below it move up.
- [ ] Power-cycle. History and Favorites still contain the expanded lists.
- [ ] With History at 32, launch a 33rd new game. The new game is first and the oldest history entry drops off.
- [ ] With Favorites at 64, add one more. The new favorite is first and the oldest favorite drops off.

## 2. Cheat lists

- [ ] Open a ROM with an existing `.datel` file of 64 or fewer codes. Every code is still listed with the same enabled/disabled state.
- [ ] Boot that ROM with cheats enabled and confirm the game still runs.
- [ ] Open a `.datel` file with more than 64 codes. The editor lists all of them.
- [ ] Scroll to the last code with Up/Down and C-Up/C-Down. Toggle and save a code near the end.
- [ ] Add a code in the trailing empty slot, save, reopen, and confirm it persisted.
- [ ] A file with more than 512 codes is rejected and does not replace the previous list.

## 3. Transfer Pak manager

- [ ] Open Transfer Pak manager from the file browser Z menu.
- [ ] With no Transfer Pak, each controller tab reports that clearly and does not crash.
- [ ] With a Transfer Pak and no Game Boy cart, the missing-cartridge message appears.
- [ ] With a battery-backed cart, title and save size are shown.
- [ ] Backup creates `sd:/tpak_saves/<TITLE>.sav` with the expected size.
- [ ] After changing the in-game GB save, restore asks for confirmation and then restores the SD save.
- [ ] Restore with no SD file, or a wrong-size file, is refused and does not change the cartridge.

## 4. In-game reset

- [ ] Leave **In-Game Reset** Off. Hold L+R+Z+A+B+Start in a game. The game does not reboot to the menu.
- [ ] Turn **In-Game Reset** On. Boot a simple commercial game and hold the combo. The console returns to the menu.
- [ ] Repeat with cheats enabled.
- [ ] With the setting On, the game still plays normally when the combo is not held.
- [ ] If Fast Reboot ROM is also On, the combo still returns to the menu.
- [ ] If the combo does nothing, write down the game title. That likely means a different PIF controller layout.

## 5. In-game panel

- [ ] Confirm there is no in-game panel setting and no overlay appears in a running game.
- [ ] Read `docs/23_in_game_panel.md` if you want the remaining design work.

## Not verified without hardware

- Controller navigation, drawing, launching, and persistence on the M64
- Transfer Pak detection and save restore
- In-game reset combo detection and reboot-to-menu
- Whether any of the low-level paths behave differently on M64 than on a stock N64
