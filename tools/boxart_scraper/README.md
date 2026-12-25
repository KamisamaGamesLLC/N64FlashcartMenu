# Box art and screenshot helper

This tool looks at your N64 game files and downloads box art and screenshots into the flashcart menu's art folders. It does not include any pictures itself. You download those when you run it.

The menu looks for:

- `menu/metadata/<letter>/<letter>/<letter>/<letter>/boxart_front.png`
- `menu/metadata/<letter>/<letter>/<letter>/<letter>/boxart_front.sprite`
- `menu/metadata/<letter>/<letter>/<letter>/<letter>/screenshot.png`

The menu prefers `boxart_front.sprite` when it is present, because that file loads faster than the PNG. The PNG stays as a fallback.

Homebrew games and hacks go in `menu/metadata/homebrew/`. This menu finds homebrew art by the title stored inside the ROM. The tool also writes a folder named after the ROM file, so either name can be used later.

Screenshots are saved at up to 320x240. That size loads faster on the N64 than a full 640x480 picture. The menu enlarges it on screen.

## Windows

1. Install Python 3 from https://www.python.org/downloads/ and tick **Add python.exe to PATH**.
2. Open Command Prompt.
3. Install the picture library:

```bat
python -m pip install pillow
```

4. Run a dry run first. This only prints what it would do:

```bat
python boxart_scraper.py --roms D:\roms --sd E:\ --dry-run
```

5. If the list looks right, run it again without `--dry-run`.

You can also double-click `run_windows.bat` after editing the ROM folder and SD drive letter inside that file.

## Mac or Linux

```bash
python3 -m pip install pillow
python3 boxart_scraper.py --roms /path/to/roms --sd /path/to/sd --dry-run
python3 boxart_scraper.py --roms /path/to/roms --sd /path/to/sd
```

## ScreenScraper

If a cover is missing from the libretro thumbnail set, you can add your own ScreenScraper login:

```bash
python3 boxart_scraper.py --roms /path/to/roms --sd /path/to/sd --screenscraper-user YOURNAME --screenscraper-password YOURPASSWORD
```

The tool skips a game when both `boxart_front.png` and `screenshot.png` are already there. If the PNG is present and the sprite is missing, it writes the sprite from the existing PNG.

## Convert an existing art pack

If you already have covers, such as the Glazed-Watermelon pack, convert them in place:

```bash
python3 boxart_scraper.py --convert-metadata /path/to/sd/menu/metadata
```

On Windows:

```bat
python boxart_scraper.py --convert-metadata E:\menu\metadata
```

This writes `boxart_front.sprite` next to each `boxart_front.png`. It does not download anything and does not delete the PNG files.
