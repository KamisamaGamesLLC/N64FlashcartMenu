## Transfer Pak manager

The Transfer Pak manager can detect a Transfer Pak and Game Boy / Game Boy Color cartridge, show the cartridge title, and back up or restore the cartridge battery save.

Open it from the file browser with `Z`, then choose **Transfer Pak manager**.

### Usage

1. Insert a Transfer Pak and Game Boy cartridge into a controller.
2. Use `C-Left` / `C-Right` to choose the controller port.
3. Press `A` to back up the save to `sd:/tpak_saves/`.
4. Press `R` to restore the matching SD save. Restore asks for confirmation and then reads the cartridge back to verify the write.
5. Press `L` or `Z` to refresh detection.

Restore overwrites the cartridge save. Only restore a file that was backed up from the same game.

Unsupported cartridge types, carts without battery RAM, missing Transfer Paks, and header checksum failures are reported on screen.
