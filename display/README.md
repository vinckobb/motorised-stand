# Touch display project (DWIN_SET)

`DWIN_SET/` is the complete DGUS II project for the touch display (DWIN
CXSW043_02, T5L, 480×272): page backgrounds, icons, touch and display
controls, and the configuration file. It is generated from the screen
designs by `tools/dwin/build.py`; do not edit the files by hand.

What the firmware has to send and what it receives (page numbers, VP
addresses, key codes): `docs/display-spec.md`.

## Contents

| File | What |
|---|---|
| `T5LCFG_272480.CFG` | configuration: rotation 90° (landscape on the portrait panel), 115200 baud, backgrounds in file 32, touch sound on, auto upload on |
| `13TouchFile.bin` | touch areas: every button sends its key code to VP 0x5000; travel speed slider |
| `14ShowFile.bin` | display controls: numbers and state icons |
| `32_Screens.ICL` | page backgrounds, SK pages 0–25, EN pages 50–75 |
| `38_Icons0.ICL` … | digit and state icons |
| `rotated_270/T5LCFG_272480.CFG` | the same configuration with rotation 270° (picture turned by 180° against the default) |
| `preview.jpg`, `preview_en.jpg` | all pages as the generator expects the display to draw them, with example values |
| `preview_touch.jpg` | the same with the touch areas and their key codes |

## Flashing from a microSD card

1. Use a microSD card of at most 16 GB (an 8 GB card is the safe choice).
   Format it **FAT32 with 4096-byte clusters** (Windows: Format → File
   system FAT32, Allocation unit size 4096 bytes; Linux:
   `mkfs.vfat -F 32 -s 8 /dev/sdX1`).
2. Copy the whole `DWIN_SET` folder to the root of the card (the card then
   holds `/DWIN_SET/13TouchFile.bin`, …). Nothing else needs to be on it.
3. Power the display off, put the card into its slot (on the back of the
   display board), power it on.
4. The screen turns blue and shows the files being written; it takes about a
   minute (≈ 5 MB). Wait for `SD card process ... END!` (or until the
   counter stops), then power off and remove the card.
5. Power on again: the start-up page ("MOTORIZOVANÝ STOJAN") must appear.

The files overwrite the matching file numbers in the display flash; the
remaining files of the previous project (CR-6 interface) stay there but are
no longer used.

### Picture upside down

The panel is portrait (272 × 480); the configuration turns the picture by
90° to landscape. If it comes out upside down, copy
`rotated_270/T5LCFG_272480.CFG` over `DWIN_SET/T5LCFG_272480.CFG` on the card
and flash again (a card with just `DWIN_SET/T5LCFG_272480.CFG` is enough).
Touch is rotated together with the picture.

## Trying it without the stand firmware

The test firmware of branch `claude/dwin-display-test` (`env:dwin_test`,
display on GPIO 16 / 17) works with this project:

- `p <n>` shows page n (decimal: SK 0–25, EN 50–75, see
  `docs/display-spec.md`); `a` stops the automatic page cycling,
- touching a button prints `<- VP 0x5000 (1 words): 0101` with its key code,
- `w <vp> <words…>` writes values (all hex), e.g. `w 1008 2` selects MICRO on
  the Home page, `w 1000 0 3039` shows Z = 12.345 (a 32-bit value is two
  words, high word first), `w 100E B` shows HOMED · MICRO · UART in the
  status bar.

What to check: the pictures are sharp and the right way round, every button
sends the key code shown in `preview_touch.jpg`, numbers have no leading
zeros, and the travel speed slider moves with the finger.
