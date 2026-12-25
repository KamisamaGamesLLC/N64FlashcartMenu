#!/usr/bin/env python3
"""Download N64 box art and screenshots into a SummerCart menu metadata folder.

This script does not include any cover art. It downloads images only when you run it.
"""

from __future__ import annotations

import argparse
import difflib
import io
import json
import os
import re
import struct
import sys
import urllib.parse
import urllib.request
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    print("Pillow is required. Install it with: python -m pip install pillow")
    sys.exit(1)

LIBRETRO_TREE = "https://api.github.com/repos/libretro-thumbnails/Nintendo_-_Nintendo_64/git/trees/master?recursive=1"
LIBRETRO_RAW = "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Nintendo_64/master/"
ROM_EXTS = {".z64", ".n64", ".v64"}
REGION_TAGS = {
    "E": ("USA", "US"),
    "J": ("Japan",),
    "P": ("Europe",),
    "U": ("Australia",),
    "D": ("Germany",),
    "F": ("France",),
    "I": ("Italy",),
    "S": ("Spain",),
}


def read_header(path: Path) -> tuple[str, str, str]:
    data = path.read_bytes()[:64]
    if len(data) < 64:
        raise ValueError("file is too small to be an N64 ROM")
    if data[0:2] == b"\x37\x80":
        data = bytes(data[i ^ 1] for i in range(64))
    elif data[0:2] == b"\x40\x12":
        swapped = bytearray(64)
        for i in range(0, 64, 4):
            swapped[i:i + 4] = data[i:i + 4][::-1]
        data = bytes(swapped)
    elif data[0:2] != b"\x80\x37":
        raise ValueError("not an N64 ROM header")
    title = data[0x20:0x34].decode("ascii", "replace").strip()
    code = data[0x3B:0x3F].decode("ascii", "replace")
    return title, code, data[0x3E:0x3F].decode("ascii", "replace")


def normalize(text: str) -> str:
    text = text.lower()
    text = re.sub(r"\([^)]*\)", " ", text)
    text = re.sub(r"[^a-z0-9]+", " ", text)
    return " ".join(text.split())


def is_homebrew(code: str, title: str, filename: str) -> bool:
    if len(code) >= 3 and code[1:3] == "ED":
        return True
    stem = normalize(Path(filename).stem)
    return bool(title) and normalize(title) not in stem and stem not in normalize(title)


def metadata_dir(sd_root: Path, code: str, title: str, filename: str) -> Path:
    if is_homebrew(code, title, filename):
        folder = Path(filename).stem if not (len(code) >= 3 and code[1:3] == "ED") else title
        return sd_root / "menu" / "metadata" / "homebrew" / folder
    return sd_root / "menu" / "metadata" / code[0] / code[1] / code[2] / code[3]


def target_size(region: str) -> tuple[int, int]:
    if region == "J":
        return (112, 158)
    return (158, 112)


def letterbox(image: Image.Image, size: tuple[int, int]) -> Image.Image:
    image = image.convert("RGBA")
    image.thumbnail(size, Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", size, (0, 0, 0, 255))
    canvas.paste(image, ((size[0] - image.width) // 2, (size[1] - image.height) // 2), image)
    return canvas.convert("RGB")


def fit_screenshot(image: Image.Image) -> Image.Image:
    image = image.convert("RGB")
    image.thumbnail((320, 240), Image.Resampling.LANCZOS)
    return image


def fetch_json(url: str) -> dict:
    req = urllib.request.Request(url, headers={"User-Agent": "n64-boxart-scraper"})
    with urllib.request.urlopen(req, timeout=60) as response:
        return json.loads(response.read().decode("utf-8"))


def fetch_bytes(url: str) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": "n64-boxart-scraper"})
    with urllib.request.urlopen(req, timeout=60) as response:
        return response.read()


def load_libretro_names() -> dict[str, list[str]]:
    tree = fetch_json(LIBRETRO_TREE)
    groups = {"Named_Boxarts": [], "Named_Snaps": [], "Named_Titles": []}
    for item in tree.get("tree", []):
        path = item.get("path", "")
        for group in groups:
            prefix = group + "/"
            if path.startswith(prefix) and path.lower().endswith(".png"):
                groups[group].append(path[len(prefix):])
    return groups


def pick_name(names: list[str], title: str, region: str) -> str | None:
    wanted = normalize(title)
    tags = REGION_TAGS.get(region, ())
    scored = []
    for name in names:
        score = difflib.SequenceMatcher(None, wanted, normalize(name)).ratio()
        if any(tag.lower() in name.lower() for tag in tags):
            score += 0.15
        scored.append((score, name))
    if not scored:
        return None
    scored.sort(reverse=True)
    if scored[0][0] < 0.55:
        return None
    return scored[0][1]


def screenscraper_media(title: str, user: str, password: str, kind: str) -> bytes | None:
    query = urllib.parse.urlencode({
        "devid": user,
        "devpassword": password,
        "softname": "n64-boxart-scraper",
        "output": "json",
        "ssid": user,
        "sspassword": password,
        "systemeid": "14",
        "romnom": title,
    })
    try:
        payload = fetch_json("https://www.screenscraper.fr/api2/jeuInfos.php?" + query)
    except Exception:
        return None
    medias = payload.get("response", {}).get("jeu", {}).get("medias", [])
    wanted = "box-2D" if kind == "box" else "ss"
    for media in medias:
        if media.get("type") == wanted and media.get("url"):
            try:
                return fetch_bytes(media["url"])
            except Exception:
                return None
    return None


def save_png(image: Image.Image, path: Path, dry_run: bool) -> None:
    if dry_run:
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path, "PNG")


def write_sprite(image: Image.Image, path: Path) -> None:
    """Write an uncompressed libdragon RGBA16 sprite the menu can load directly."""
    image = image.convert("RGBA")
    width, height = image.size
    pixels = bytearray()
    for y in range(height):
        for x in range(width):
            red, green, blue, alpha = image.getpixel((x, y))
            packed = ((red >> 3) << 11) | ((green >> 3) << 6) | ((blue >> 3) << 1) | (1 if alpha >= 128 else 0)
            pixels += struct.pack(">H", packed)
    while len(pixels) % 8:
        pixels.append(0)
    # Uncompressed libdragon sprite: RGBA16, extended header version 6.
    header = struct.pack(">HHBBBB", width, height, 0, 0x82, 1, 1)
    ext = bytearray(128)
    struct.pack_into(">HH", ext, 0, 128, 6)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + pixels + ext)


def convert_png_to_sprite(png_path: Path) -> bool:
    sprite_path = png_path.with_suffix(".sprite")
    if sprite_path.exists() and sprite_path.stat().st_mtime >= png_path.stat().st_mtime:
        return False
    write_sprite(Image.open(png_path), sprite_path)
    return True


def convert_metadata_tree(root: Path) -> tuple[int, int]:
    wrote = 0
    skipped = 0
    for png_path in sorted(root.rglob("boxart_front.png")):
        if convert_png_to_sprite(png_path):
            wrote += 1
        else:
            skipped += 1
    return wrote, skipped


def main() -> int:
    parser = argparse.ArgumentParser(description="Download N64 box art and screenshots for the flashcart menu.")
    parser.add_argument("--roms", default="", help="Folder of N64 ROM files")
    parser.add_argument("--sd", default="", help="SD card root, the folder that contains the menu folder")
    parser.add_argument("--dry-run", action="store_true", help="Show what would happen without writing files")
    parser.add_argument("--screenscraper-user", default="", help="Optional ScreenScraper username")
    parser.add_argument("--screenscraper-password", default="", help="Optional ScreenScraper password")
    parser.add_argument("--convert-metadata", default="", help="Convert existing boxart_front.png files under this folder into boxart_front.sprite")
    args = parser.parse_args()

    if args.convert_metadata:
        root = Path(args.convert_metadata)
        if args.dry_run:
            count = len(list(root.rglob("boxart_front.png")))
            print(f"Would convert {count} boxart_front.png files under {root}")
            return 0
        wrote, skipped = convert_metadata_tree(root)
        print(f"Converted {wrote} covers, skipped {skipped} already up to date")
        return 0

    if not args.roms or not args.sd:
        parser.error("--roms and --sd are required unless --convert-metadata is used")

    rom_dir = Path(args.roms)
    sd_root = Path(args.sd)
    names = load_libretro_names()
    found = []
    missing = []
    skipped = []

    for rom in sorted(rom_dir.rglob("*")):
        if rom.suffix.lower() not in ROM_EXTS:
            continue
        try:
            title, code, region = read_header(rom)
        except Exception as exc:
            missing.append(f"{rom.name}: {exc}")
            continue

        folder = metadata_dir(sd_root, code, title, rom.name)
        box_path = folder / "boxart_front.png"
        sprite_path = folder / "boxart_front.sprite"
        shot_path = folder / "screenshot.png"
        need_box = not box_path.exists()
        need_shot = not shot_path.exists()
        if not need_box and not sprite_path.exists() and not args.dry_run:
            convert_png_to_sprite(box_path)
        if not need_box and not need_shot:
            skipped.append(rom.name)
            continue

        box_name = pick_name(names["Named_Boxarts"], title or rom.stem, region) if need_box else None
        snap_name = None
        if need_shot:
            snap_name = pick_name(names["Named_Snaps"], title or rom.stem, region)
            if snap_name is None:
                snap_name = pick_name(names["Named_Titles"], title or rom.stem, region)

        wrote = False
        if need_box and box_name:
            if not args.dry_run:
                image = Image.open(io.BytesIO(fetch_bytes(LIBRETRO_RAW + "Named_Boxarts/" + urllib.parse.quote(box_name))))
                boxed = letterbox(image, target_size(region))
                save_png(boxed, box_path, False)
                write_sprite(boxed, sprite_path)
            wrote = True
        elif need_box and args.screenscraper_user and args.screenscraper_password:
            data = screenscraper_media(title or rom.stem, args.screenscraper_user, args.screenscraper_password, "box")
            if data:
                if not args.dry_run:
                    boxed = letterbox(Image.open(io.BytesIO(data)), target_size(region))
                    save_png(boxed, box_path, False)
                    write_sprite(boxed, sprite_path)
                wrote = True

        if need_shot and snap_name:
            group = "Named_Snaps" if snap_name in names["Named_Snaps"] else "Named_Titles"
            if not args.dry_run:
                image = Image.open(io.BytesIO(fetch_bytes(LIBRETRO_RAW + group + "/" + urllib.parse.quote(snap_name))))
                save_png(fit_screenshot(image), shot_path, False)
            wrote = True
        elif need_shot and args.screenscraper_user and args.screenscraper_password:
            data = screenscraper_media(title or rom.stem, args.screenscraper_user, args.screenscraper_password, "ss")
            if data:
                if not args.dry_run:
                    save_png(fit_screenshot(Image.open(io.BytesIO(data))), shot_path, False)
                wrote = True

        if wrote or args.dry_run:
            found.append(f"{rom.name} -> {folder}")
        else:
            missing.append(rom.name)

    print("Found or ready:")
    for line in found:
        print("  " + line)
    print("Already present:")
    for line in skipped:
        print("  " + line)
    print("Missing:")
    for line in missing:
        print("  " + line)
    print(f"Summary: {len(found)} found, {len(skipped)} skipped, {len(missing)} missing")
    return 0


if __name__ == "__main__":
    sys.exit(main())
