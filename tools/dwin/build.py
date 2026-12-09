#!/usr/bin/env python3
"""Build the DWIN_SET folder for the touch display from the screen designs.

    python3 build.py [output folder]          (default: <repo>/display)

Every page is rendered from the .dc.html designs in design/ (SK, and the
_en copies for EN = page + 50). Static content goes into the page
background; the dynamic parts listed in pages.py become DGUS controls:

  Num      artistic variable: a number drawn with digit icons rendered in the
           design font, size and colours
  VIcon    variable icon: the VP value selects one of several renders of a
           screen region (selected segment, state text, bar position …)
  Slider   variable icon with 101 positions plus a drag touch area
  touches  every <button>/<a> of the design becomes a Return-key-code touch
           area writing its key code to VP 0x5000

The VP addresses and key codes are those of docs/display-spec.md.
"""
import hashlib
import io
import json
import math
import pathlib
import sys

from PIL import Image

import dgus
import pages as spec
from screens import Renderer, W, H

HERE = pathlib.Path(__file__).resolve().parent

EN_OFFSET = 50
BG_ICL = 32
KEY_VP = 0x5000
GLYPHS = "0123456789-."   # icon order of an artistic variable

NAV = {"Main": 0x0101, "Pohyb": 0x0102, "Pozicie": 0x0103, "Nastavenia": 0x0104}
BACK = 0x0105

HELPERS_JS = (HERE / "helpers.js").read_text(encoding="utf-8")


# ---------------------------------------------------------------- icon bank

class IconBank:
    """Packs groups of icons into ICL files; a group never spans two files."""

    def __init__(self):
        self.libs = [[]]          # list of lists of PIL images
        self.known = {}           # hash -> (lib index, first icon)

    def add(self, images):
        if len(images) > 256:
            raise ValueError("icon group larger than one ICL")
        h = hashlib.sha1()
        for im in images:
            h.update(f"{im.width}x{im.height}".encode())
            h.update(im.tobytes())
        key = h.hexdigest()
        if key in self.known:
            return self.known[key]
        if len(self.libs[-1]) + len(images) > 256:
            self.libs.append([])
        lib = len(self.libs) - 1
        first = len(self.libs[lib])
        self.libs[lib].extend(images)
        self.known[key] = (lib, first)
        return lib, first


# ---------------------------------------------------------------- page export

def crop(png_bytes, rect):
    x, y, w, h = rect
    return Image.open(io.BytesIO(png_bytes)).convert("RGB").crop((x, y, x + w, y + h))


def irect(r):
    """Float bounding box -> integer (x, y, w, h) clamped to the screen."""
    x0 = max(0, math.floor(r[0] + 0.01))
    y0 = max(0, math.floor(r[1] + 0.01))
    x1 = min(W, math.ceil(r[0] + r[2] - 0.01))
    y1 = min(H, math.ceil(r[1] + r[3] - 0.01))
    return x0, y0, x1 - x0, y1 - y0


class PageExporter:
    def __init__(self, r, bank, lang, bar_x0, bar_icons):
        self.r = r
        self.bank = bank
        self.lang = lang
        self.bar_x0 = bar_x0
        self.bar_icons = bar_icons

    def file_of(self, page):
        return page.file + ("_en" if self.lang == "en" else "") + ".dc.html"

    def prep(self, page, state=None, js=""):
        st = dict(page.state or {})
        st.update(state or {})
        self.r.render(self.file_of(page), page.props, st,
                      css="[data-dw-hide]{visibility:hidden !important}")
        self.r.page.evaluate(HELPERS_JS)
        script = f"dw.L = {json.dumps(self.lang)};\n"
        if page.bar_z:
            script += f"dw.barZ = dw.hookBarZ({self.bar_x0});\n"
        script += page.prep + "\n"
        for i, item in enumerate(page.items):
            script += item.hook_js(f"i{i}") + "\n"
        script += js
        self.r.page.evaluate("() => {" + script + "}")
        self.r.page.evaluate("document.fonts.ready")

    def rect_of(self, dw_id):
        return self.r.page.evaluate(f"dw.rectOf({json.dumps(dw_id)})")

    def export(self, page):
        pid = page.num + (EN_OFFSET if self.lang == "en" else 0)
        self.prep(page)
        controls = []      # (kind, ...) finalised later when lib ids are known
        touches = []

        # touch areas from the DOM
        elems = self.r.page.evaluate("dw.touchables()")
        keys = list(page.keys)
        for e in elems:
            x, y, w, h = irect(e["rect"])
            area = (x, y, x + w - 1, y + h - 1)
            href = e["href"].replace("_en.dc.html", "").replace(".dc.html", "")
            if y >= 228 and href in NAV:
                touches.append(("key", area, NAV[href]))
                continue
            if y < 28 and e["tag"] == "A":
                touches.append(("key", area, BACK))
                continue
            if not keys:
                raise RuntimeError(f"{page.file}: no key code left for '{e['text']}'")
            code = keys.pop(0)
            if code is not None:
                touches.append(("key", area, code))
        if keys:
            raise RuntimeError(f"{page.file}: {len(keys)} key codes unused")

        # bar: homed / mode / UART cluster and the Z value
        if page.bar:
            lib, first = self.bar_icons
            controls.append(("vicon", 0x100E, self.bar_x0, 0, 0, 11, lib, first, False))

        # measure regions, then render every state
        regions = {}
        for i, item in enumerate(page.items):
            regions[i] = irect(self.rect_of(f"i{i}"))

        # glyphs of the numbers (before the background, same DOM)
        glyph_sets = {}
        for i, item in enumerate(page.items):
            if isinstance(item, spec.Num):
                info = self.r.page.evaluate(f"dw.glyphProbe('i{i}')")
                imgs = []
                for ch in GLYPHS:
                    g = self.r.page.evaluate(f"dw.glyph('i{i}', {json.dumps(ch)})")
                    # icon width = rounded advance, so a row of glyphs keeps its length
                    x, w = round(g[0]), max(1, round(g[2]))
                    y, h = irect(info["line"])[1], irect(info["line"])[3]
                    png = self.r.page.screenshot(clip={"x": 0, "y": 0, "width": W, "height": H})
                    imgs.append(crop(png, (x, y, max(1, w), h)))
                glyph_sets[i] = (self.bank.add(imgs), info)
                self.prep(page)

        background = Image.open(io.BytesIO(self.r.screenshot())).convert("RGB")

        over_controls = []
        for i, item in enumerate(page.items):
            if isinstance(item, spec.Num):
                (lib, first), info = glyph_sets[i]
                x = round(info["right"]) if item.right else round(info["left"])
                y = irect(info["line"])[1]
                c = ("num", item.vp, x, y, first, lib, item.ints, item.decs, item.mode, item.right)
                (over_controls if item.over else controls).append(c)
            elif isinstance(item, spec.VIcon):
                region = regions[i]
                imgs = []
                for st in item.states:
                    self.prep(page, st.get("state"), st.get("js", ""))
                    imgs.append(self.r.screenshot_region(region))
                self.prep(page)
                lib, first = self.bank.add(imgs)
                vmax = item.vmin + len(imgs) - 1
                c = ("vicon", item.vp, region[0], region[1], item.vmin, vmax, lib, first, False)
                (over_controls if item.over else controls).append(c)
                if item.drag:
                    x, y, w, h = region
                    dx0, dx1 = item.drag
                    touches.append(("drag", (x + dx0, y, x + w - 1 - dx1, y + h - 1), item.vp,
                                    0, len(imgs) - 1))
        return pid, background, controls + over_controls, touches


def bar_cluster(r, bank, lang):
    """Icons of the status bar cluster: index = mode*4 + homed*2 + uart."""
    labels = spec.MODE_LABELS[lang]
    variants = []
    for mode in range(3):
        for homed in (0, 1):
            for uart in (0, 1):
                variants.append({"heading": "", "z": "", "homed": bool(homed),
                                 "mode": labels[mode], "uart": "UART" if uart else "",
                                 "lang": lang})
    x0 = W
    for v in variants:
        r.render("Bar.dc.html", v)
        x0 = min(x0, r.page.evaluate(
            "Math.floor(document.querySelector('#dc-root span').nextElementSibling"
            ".getBoundingClientRect().left)"))
    x0 -= 2
    imgs = []
    for v in variants:
        r.render("Bar.dc.html", v)
        imgs.append(r.screenshot_region((x0, 0, W - x0, 27)))
    return x0, bank.add(imgs)


def main(out):
    out = pathlib.Path(out)
    dwin = out / "DWIN_SET"
    dwin.mkdir(parents=True, exist_ok=True)
    for old in dwin.iterdir():
        old.unlink()

    bank = IconBank()
    backgrounds = {}
    page_controls = {}
    touch_recs = []
    with Renderer() as r:
        for lang in ("sk", "en"):
            x0, bar_icons = bar_cluster(r, bank, lang)
            ex = PageExporter(r, bank, lang, x0, bar_icons)
            for page in spec.PAGES:
                pid, bg, controls, touches = ex.export(page)
                backgrounds[pid] = bg
                page_controls[pid] = controls
                for t in touches:
                    if t[0] == "key":
                        touch_recs.append(dgus.touch_return_key(pid, t[1], KEY_VP, t[2]))
                    else:
                        touch_recs.append(dgus.touch_drag(pid, t[1], t[2], t[3], t[4]))
                print(f"page {pid:3d} {page.file:16s} {lang}  controls {len(controls):3d}"
                      f"  touches {len(touches):3d}")

    # ICL files: background first, then the icon libraries
    bg_icl = dgus.icl_bytes({pid: img for pid, img in backgrounds.items()})
    files = [(BG_ICL, "Screens", bg_icl)]
    next_id = BG_ICL + math.ceil(len(bg_icl) / 0x40000)
    lib_ids = []
    for n, images in enumerate(bank.libs):
        data = dgus.icl_bytes(dict(enumerate(images)))
        lib_ids.append(next_id)
        files.append((next_id, f"Icons{n}", data))
        next_id += math.ceil(len(data) / 0x40000)
    if next_id > 64:
        raise RuntimeError(f"flash full: needs file ids up to {next_id - 1}")
    for fid, name, data in files:
        (dwin / f"{fid}_{name}.ICL").write_bytes(data)
        print(f"{fid}_{name}.ICL  {len(data) // 1024} KiB")

    pages_recs = {}
    for pid, controls in page_controls.items():
        recs = []
        for c in controls:
            if c[0] == "vicon":
                _, vp, x, y, vmin, vmax, lib, first, _ = c
                recs.append(dgus.var_icon(vp, x, y, vmin, vmax, first, first + vmax - vmin,
                                          lib_ids[lib]))
            else:
                _, vp, x, y, first, lib, ints, decs, mode, right = c
                recs.append(dgus.artistic(vp, x, y, first, lib_ids[lib], ints, decs, mode, right))
        pages_recs[pid] = recs
    (dwin / "13TouchFile.bin").write_bytes(dgus.touch_file(touch_recs))
    (dwin / "14ShowFile.bin").write_bytes(dgus.display_file(pages_recs, max(pages_recs)))
    # the panel is portrait (272 x 480): rotation 90° gives the landscape UI
    (dwin / "T5LCFG_272480.CFG").write_bytes(dgus.cfg_bytes(rotation=dgus.ROT_90))
    alt = out / "rotated_270"
    alt.mkdir(exist_ok=True)
    (alt / "T5LCFG_272480.CFG").write_bytes(dgus.cfg_bytes(rotation=dgus.ROT_270))
    print(f"{len(touch_recs)} touch areas, {sum(map(len, pages_recs.values()))} display controls")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else HERE.parent.parent / "display")
