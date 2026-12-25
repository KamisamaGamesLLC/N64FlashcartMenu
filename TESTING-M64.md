# ModRetro M64 combined test checklist

Use `sc64menu.n64` from the `m64-combined-preview-11` prerelease. This build is upstream V0.4.0 plus the fork features.

## Before you start

- Copy `sc64menu.n64` to the SD card root.
- Keep a backup of `menu/config.ini` and save files.
- Confirm System Info says the Expansion Pak is inserted.

## Card theme

- Boot the menu. The default look should be **Kamisama Card**: maroon lattice background, gold header, and a legible emblem with the Kamisama Games name. A previously saved SummerCart or other custom background should not appear.
- The file browser should open as a list on the left and one preview card on the right. The list should be wide enough to read most names. D-pad up and down move the list. Left and Right still change tabs.
- The footer should be one legend: A Load, B Back, C fast scroll, Tabs, START Settings, R Options. The colored marks must sit beside those labels, not on top of the old hint text. The date can sit on the right.
- The Files / History / Favorites tabs should stay inside the card frame.
- Open a folder with A. Press B to go back. The cursor should return to that folder, the same way the original list browser does.
- Hold Down through a folder of games with PNG covers. The list should keep moving. A cover should appear only after the cursor rests for about a third of a second.
- For faster covers, run `python3 boxart_scraper.py --convert-metadata /path/to/sd/menu/metadata` so each folder also has `boxart_front.sprite`. The menu prefers that file.
- A US or EU cover should appear on the preview card at native size. The caption under the art should show the game name. A Japanese portrait cover should use a taller card.
- Highlight a folder. The preview card should show a gold folder and, after a short pause, the item count.
- A ROM with no `boxart_front.png` should show the game name, wrapped, on a maroon card with the emblem sprite behind the name. The emblem must not appear as an empty box.
- History and Favorites should use the same list and preview card.
- Open Super Mario 64. The details card should show the box art, the game name in the caption, and a maroon info panel with gold border. Each row should show a label on the left and a value on the right: Region, Save type, Size, Cheats, Last played, Game code. The button should say **Play Game**. The footer should list A Launch, B Back, START Adv. Info, Change image, L/Z Extra info, and R Adv. options.
- Settings > General > Theme can switch to **Kamisama** or **Original**, then back to **Kamisama Card**. Original and Kamisama keep the full-width list.
- Text should stay readable on the TV or HDMI output.
- On the file browser, the card frame, nameplate, and tabs should line up, with the whole card inside the TV safe area.
- The last file row must stay inside the list frame, and `[DIR]` must not sit on the right border.
- A long selected filename must not cover the footer hints.
- With a bright background, the list area should be dimmed enough to read the filenames.
- Scrolling the list should stay responsive while a cover is loading.

## Game screenshots

- Run the box art helper so a game gets `menu/metadata/.../screenshot.png`.
- Open that ROM's load screen. The screenshot should appear behind the card, dimmed, with the game info still readable.
- If the game has no screenshot, the menu should fall back to the Background setting: the Kamisama card table by default, a custom image only if Background is Custom image, or a plain dark fill if Background is None.
- Browser screenshots are off by default. Turn on Settings > General > Browser Screenshots, rest on a ROM for about a third of a second, and confirm the screenshot appears without making scrolling stutter.
- The in-game panel should still show the small box-art thumbnail or the emblem. It does not show the full screenshot.

## Set a background

- On first boot, Settings > General > Background should say **Kamisama**, and the card-table background should show even if an older custom background is still on the SD card.
- Set Background to **Custom image**. The previously saved picture should appear. Set it back to **Kamisama**. The old picture should disappear from the screen and stay on the card.
- Set Background to **None**. The menu should use a plain dark fill. Set it back to **Kamisama**.
- To save a new custom picture, copy an image to the SD card, open it, press A, then A again. Background should switch to Custom image.
- Manual fallback: the saved picture is `sd:/menu/cache/background.data`. The choice is `background_mode` in `sd:/menu/config.ini` (`0` Kamisama, `1` Custom image, `2` None). Deleting `background.data` removes the saved picture. Setting `background_mode = 0` shows the Kamisama card table again.

## Box art helper

- Follow `tools/boxart_scraper/README.md`.
- Start with `--dry-run`.
- Confirm a retail game writes `boxart_front.png`, `boxart_front.sprite`, and `screenshot.png` under the four game-code folders.
- Confirm a hack or homebrew ROM writes under `menu/metadata/homebrew/`.
- If covers are already on the card, run `--convert-metadata` on `menu/metadata` and confirm the menu still shows the same covers, now from the sprite files.

## ROM patches

- Put a matching `.ips`, `.bps`, or `.xdelta` patch next to a ROM, or open the patch from the browser.
- Choose the ROM if asked, then confirm the patch screen. It should use the Card frame, and the text should stay readable.
- Launch the patched game and confirm it boots. If the menu offers to save the patched ROM, try that once and confirm the new file appears.
- Press B to leave the patch screen and confirm the original ROM is unchanged.

## Controller Pak Shadow

- Leave Shadow Controller Pak off and confirm a normal Controller Pak still works in the Controller Pak manager.
- Turn Settings > General > Shadow Controller Pak on. Reboot the menu with a Controller Pak inserted.
- Confirm the menu finishes the shadow backup without an error, then launch a game that uses the Controller Pak.
- Return to the menu and confirm the pak contents are still there. If the menu reports a recovery message, note the exact text.
- With Shadow on, also try In-Game Reset and the In-Game Panel once. Those hooks use the top of Expansion Pak RAM, and Shadow should not stop them from installing.

## In-game panel and reset

- Turn **In-Game Panel**, **In-Game Reset**, and **In-Game Debug** on.
- Launch Super Mario 64 from the file browser.
- After the game starts, look at `sd:/menu/ingame_boot.txt`. It should say `hook_installed=yes`, `ipl3_patched=yes`, and include the CIC, the IPL3 bytes before and after the patch, and the panel checksum.
- If the hook is running, a red block should appear in the top-left of the game picture. It should stay visible at both 320 and 640 widths.
- Open the panel with L+R+Z+Start. The marker should turn yellow while the combo is held. Resume, then reset with L+R+Z+A+B+Start.
- Repeat the launch from History, from Favorites, and from a patched ROM if you have one. Each launch should rewrite `ingame_boot.txt`.
- If the marker never appears, keep `ingame_boot.txt` and `ingame_debug.txt` and note whether the game itself started.
- Launch a ROM hack that has no box art, with the panel on. The menu should start the game and must not show an assertion about `kamisama_emblem.sprite`. The panel can show the emblem thumbnail.

## Not verified without hardware

- Card theme readability on a CRT and on M64 HDMI
- Preview-card load time while browsing, with PNG covers and with sprite covers
- In-game hook install, red marker, panel, and reset on the M64
- Contents of `sd:/menu/ingame_boot.txt` after a real launch
- Folder enter, back, and remembered cursor position on M64
- Scraper downloads, which need a PC and network access
- ROM patch apply and save on M64
- Controller Pak Shadow backup, restore, and recovery on M64
- Reality Development Kit build behavior on the M64, including the in-game hook
