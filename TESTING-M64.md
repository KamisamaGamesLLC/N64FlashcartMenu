# ModRetro M64 combined test checklist

This checklist covers the stacked fork build that includes:

1. Favorites / Recently Played expansion
2. Bigger cheat lists
3. Transfer Pak manager
4. Opt-in in-game reset
5. Opt-in in-game panel

Use the combined `sc64menu.n64` from the top branch. The M64 is an FPGA N64 clone, and SummerCart64 does not officially support non-stock consoles. If a low-level feature fails, note whether the same step works on a stock N64.

## Before you start

- Copy `sc64menu.n64` to the SD card root.
- Keep a backup of `menu/history.ini`, `menu/config.ini`, and any `.datel` / save files.
- Have an Expansion Pak installed for cheats, in-game reset, and the in-game panel.
- Have at least 10 games, and preferably more than 32, for history testing.
- Optional: Transfer Pak + a battery-backed Game Boy / Game Boy Color cart.
- Optional panel test games: Super Mario 64, The Legend of Zelda: Ocarina of Time, GoldenEye 007, Mario Kart 64.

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

Button combos:

- Panel: **L+R+Z+Start**
- In-game reset: **L+R+Z+A+B+Start**
- Inside the panel: D-pad Up/Down moves, A selects, B resumes

The panel setting is Off by default. It needs a SummerCart64 and an Expansion Pak.

- [ ] Leave **In-Game Panel** Off. Boot a game and hold L+R+Z+Start. No overlay appears and the game keeps running.
- [ ] With the panel Off, confirm cheats and the reset combo still behave as in the previous preview.
- [ ] Turn **In-Game Panel** On. Boot Super Mario 64. Hold L+R+Z+Start. The game pauses and a text overlay appears with RESUME and EXIT.
- [ ] Press B, or choose RESUME. The game continues. Picture and sound recover and stay usable.
- [ ] Open the panel again and choose EXIT. The console returns to the menu.
- [ ] Repeat open / resume / exit with The Legend of Zelda: Ocarina of Time, GoldenEye 007, and Mario Kart 64.
- [ ] Enable a visible cheat, boot the game, open the panel, and toggle CHEATS OFF then CHEATS ON. The cheat effect stops and starts again. Boot-time cheats may already have applied before the panel opens.
- [ ] Turn both **In-Game Panel** and **In-Game Reset** On. L+R+Z+Start opens the panel. L+R+Z+A+B+Start still resets to the menu.
- [ ] Without an Expansion Pak, turning the panel setting On does not install the panel and the game still boots.

If a game fails, record:

- game title and region
- whether the panel setting and Expansion Pak were on
- whether the overlay appeared
- whether Resume left lasting video or audio corruption
- whether Exit returned to the menu
- a photo or short description of the screen

## Not verified without hardware

- Controller navigation, drawing, launching, and persistence on the M64
- Transfer Pak detection and save restore
- In-game reset combo detection and reboot-to-menu
- In-game panel open, pause, Resume, cheat toggle, and Exit
- Whether any of the low-level paths behave differently on M64 than on a stock N64
