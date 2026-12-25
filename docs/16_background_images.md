## Background Images

> [!NOTE]
> On systems that use a Jumper PAK, ROMs that include embedded metadata may not show a menu background whilst showing ROM details.

### How to add a background image
First copy a `.PNG`, `.JPG`, or `.JPEG` image with a maximum size of `640x480` to anywhere on the SD card. JPEG files must be exported as baseline, non-progressive JPEGs. Then when the N64FlashcartMenu is loaded on the N64, browse to the image and then press the `A` Button to preview it on the screen. Press the `A` Button again to open up the confirmation message, which will ask if you want to set a new background image.
<!-- Could use a sample screenshot here -->
Press the `A` Button to confirm and set the image as your new background or press the `B` Button to cancel and return to the image display screen.

The menu stores the chosen picture as raw image data in `sd:/menu/cache/background.data`. The choice of which background to show is `background_mode` in `sd:/menu/config.ini`: `0` is the built-in Kamisama card table, `1` is the saved custom image, and `2` is no image. The default is `0`, so a picture saved before this setting existed stays on the card and is not shown until Background is set to Custom image. Settings > General > Background can switch among those three choices without deleting the saved file.
