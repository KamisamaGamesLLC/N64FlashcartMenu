# ModRetro M64 combined test checklist

Use `sc64menu.n64` from the `m64-combined-preview-6` prerelease.

## Before you start

- Copy `sc64menu.n64` to the SD card root.
- Keep a backup of `menu/config.ini` and save files.
- Confirm System Info says the Expansion Pak is inserted.

## Card theme

- Boot the menu. The default look should be **Kamisama Card**: dark background, orange-red frame, emblem, and nameplate.
- Settings > General > Theme can switch to **Kamisama** or **Original**, then back to **Kamisama Card**.
- Text should stay readable on the TV or HDMI output.
- On the file browser, the card frame, nameplate, and tabs should line up, with the whole card inside the TV safe area.
- The last file row must stay inside the list frame, and `[DIR]` must not sit on the right border.
- A long selected filename must not cover the footer hints.
- With a bright background, the list area should be dimmed enough to read the filenames.

## Game screenshots

- Run the box art helper so a game gets `menu/metadata/.../screenshot.png`.
- Open that ROM's load screen. The screenshot should appear behind the card, dimmed, with the game info still readable.
- If the game has no screenshot, the menu should fall back to your normal background, then the plain card background.
- Browser screenshots are off by default. Turn on Settings > General > Browser Screenshots, rest on a ROM for about a third of a second, and confirm the screenshot appears without making scrolling stutter.
- The in-game panel should still show the small box-art thumbnail or the emblem. It does not show the full screenshot.

## Set a background

- Copy `kamisama_card_table.png` or `kamisama_plain.png` to the SD card.
- Open the image in the menu, press A, then A again to set it as the background.

## Box art helper

- Follow `tools/boxart_scraper/README.md`.
- Start with `--dry-run`.
- Confirm a retail game writes `boxart_front.png` and `screenshot.png` under the four game-code folders.
- Confirm a hack or homebrew ROM writes under `menu/metadata/homebrew/`.

## In-game panel and reset

- Turn **In-Game Panel**, **In-Game Reset**, and **In-Game Debug** on.
- Launch a game, look for the red hook marker, open the panel with L+R+Z+Start, and reset with L+R+Z+A+B+Start.

## Not verified without hardware

- Card theme readability on a CRT and on M64 HDMI
- Screenshot background load time while browsing
- Scraper downloads, which need a PC and network access
