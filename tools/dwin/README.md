# DWIN_SET generator

Builds `display/DWIN_SET` (the DGUS II project of the touch display) from the
screen designs, without the DGUS tool.

```bash
pip install playwright==1.63.0 pillow   # Chromium must be installed for Playwright
python3 build.py                        # writes ../../display (≈ 3 min)
python3 preview.py --overview ../../display/DWIN_SET ../../display/preview.jpg
python3 selftest.py <a CR-6 DWIN_SET folder>   # optional, see below
```

## How it works

1. `design/` holds the screen designs (`*.dc.html`, SK and `_en`), copied
   from the "Obrazovky dotykového displeja" canvas. `render.js` is a small
   renderer for that format; `screens.py` runs it in headless Chromium at
   480×272 with the Barlow Semi Condensed fonts from `fonts/`.
2. `pages.py` says what is dynamic on every page: numbers (`Num`, drawn by
   DGUS *artistic variables* from digit icons), state images (`VIcon`,
   *variable icons*: one render of a screen region per VP value) and the key
   code of every button. Hooks are JavaScript expressions using the helpers
   in `helpers.js`.
3. `build.py` renders every page in both languages: the background with the
   dynamic parts hidden, every state of every `VIcon`, and the 12 digit
   icons (`0123456789-.`) of every number in its own font, size and colours.
   Touch areas are taken from the `<button>` / `<a>` boxes.
4. `dgus.py` writes the files: ICL libraries (JPEG icons), `13TouchFile.bin`
   (Return key code controls → VP 0x1F00, drag control for the slider),
   `14ShowFile.bin` (variable icons, artistic variables) and the CFG.

The binary formats follow the T5L DGUS II application guide and were checked
against the working CR-6 DWIN_SET (same display): `selftest.py` rebuilds its
ICL, 14 and CFG files byte for byte and its return-key touch records.

`preview.py` draws a page from the generated files the way the display
should (background + icons for given VP values), to check a build without
the display.

## Changing a screen

Edit the design in the canvas, copy the `.dc.html` files into `design/`, and
adjust `pages.py` if a dynamic part moved or a button was added (the build
stops when the number of buttons and key codes differ). Run `build.py`,
check `display/preview*.jpg`, and update `docs/display-spec.md` if a VP or
key code changed.
