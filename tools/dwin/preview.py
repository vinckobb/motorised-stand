#!/usr/bin/env python3
"""Draw a page the way the display would, from the generated DWIN_SET files.

    python3 preview.py ../../display/DWIN_SET 1 out.png [VP=value ...] [--touch]
    python3 preview.py --overview ../../display/DWIN_SET ../../display/preview.jpg

VP=value sets a 16-bit word (VP 0x1008=2); VP:32=value sets a 32-bit value
(0x1000:32=12345). --touch outlines the touch areas with their key codes.
Only the controls this project uses are drawn (variable icons, artistic
variables). Leading zeros of artistic variables are not drawn.
"""
import io
import pathlib
import struct
import sys

from PIL import Image, ImageDraw

import dgus

GLYPHS = "0123456789-."


class DwinSet:
    def __init__(self, folder):
        folder = pathlib.Path(folder)
        self.icl = {}
        for f in folder.glob("*.ICL"):
            fid = int(f.name.split("_")[0])
            self.icl[fid] = dgus.icl_read(f.read_bytes())
        self.cfg = next(folder.glob("T5LCFG*.CFG")).read_bytes()
        self.show = (folder / "14ShowFile.bin").read_bytes()
        self.touch = (folder / "13TouchFile.bin").read_bytes()
        self._cache = {}

    def icon(self, lib, n):
        key = (lib, n)
        if key not in self._cache:
            w, h, jpg = self.icl[lib][n]
            self._cache[key] = Image.open(io.BytesIO(jpg)).convert("RGB")
        return self._cache[key]

    def records(self, page):
        n, hi, lo = struct.unpack(">BBH", self.show[0x10 + 4 * page:0x14 + 4 * page])
        o = (hi << 16) | lo
        return [self.show[o + 32 * i:o + 32 * i + 32] for i in range(n)]

    def touches(self, page):
        out, i, d = [], 0, self.touch
        while d[i:i + 2] != b"\xff\xff":
            f = struct.unpack(">8H", d[i:i + 16])
            code = f[7]
            size = {0xFE00: 64}.get(code, 32 if code >> 8 == 0xFE else 16)
            if f[0] & 0x0FFF == page:
                if code == 0xFE05:
                    out.append((f[1:5], "%04X" % struct.unpack(">H", d[i + 0x14:i + 0x16])[0]))
                elif code == 0xFE03:
                    out.append((f[1:5], "drag %04X" % struct.unpack(">H", d[i + 0x11:i + 0x13])[0]))
            i += size
        return out

    def draw(self, page, vps, touch=False):
        bg_lib = self.cfg[8]
        img = self.icon(bg_lib, page).copy()

        def word(vp):
            return vps.get(vp, 0) & 0xFFFF

        for rec in self.records(page):
            kind = struct.unpack(">H", rec[0:2])[0]
            p = rec[6:]
            if kind == 0x5A00:
                vp, x, y, vmin, vmax, imin, imax = struct.unpack(">7H", p[:14])
                lib = p[14]
                v = word(vp)
                if vmin <= v <= vmax:
                    img.paste(self.icon(lib, imin + v - vmin), (x, y))
            elif kind == 0x5A03:
                vp, x, y, icon0 = struct.unpack(">4H", p[:8])
                lib, _, ints, decs, mode, right = p[8:14]
                if mode == dgus.VP_INT32:
                    v = struct.unpack(">i", struct.pack(">HH", word(vp), word(vp + 1)))[0]
                elif mode == dgus.VP_INT16:
                    v = struct.unpack(">h", struct.pack(">H", word(vp)))[0]
                else:
                    v = word(vp)
                s = "-" if v < 0 else ""
                a = abs(v)
                ip, fp = divmod(a, 10 ** decs)
                s += str(ip)
                if decs:
                    s += "." + str(fp).zfill(decs)
                glyphs = [self.icon(lib, icon0 + GLYPHS.index(c)) for c in s]
                total = sum(g.width for g in glyphs)
                cx = x - total if right else x
                for g in glyphs:
                    img.paste(g, (cx, y))
                    cx += g.width
        if touch:
            d = ImageDraw.Draw(img)
            for (xs, ys, xe, ye), label in self.touches(page):
                d.rectangle((xs, ys, xe, ye), outline=(255, 0, 255))
                d.text((xs + 2, ys + 1), label, fill=(255, 0, 255))
        return img


def parse_vps(args):
    vps = {}
    for a in args:
        k, v = a.split("=")
        v = int(v, 0)
        if k.endswith(":32"):
            vp = int(k[:-3], 16)
            vps[vp] = (v >> 16) & 0xFFFF
            vps[vp + 1] = v & 0xFFFF
        else:
            vps[int(k, 16)] = v & 0xFFFF
    return vps


# example values per page for the overview sheet
_COMMON = "0x1000:32=12345 0x1002:32=250 0x100E=5"
DEMO = {
    0: "0x1420=4 0x1502=1",
    1: _COMMON + " 0x1004=42 0x100D=1 0x1005=6 0x1006=12 0x1008=1",
    2: _COMMON + " 0x1010=1 0x1012:32=15000 0x1009=60",
    3: _COMMON + " 0x1300:32=12350 0x1302:32=18075 0x1304:32=20400 0x1310=1 0x1311=1 0x1312=1"
                 " 0x2028:32=1000 0x1322:32=14820",
    4: _COMMON + " 0x1528=2",
    5: _COMMON + " 0x2000=500 0x2001=100 0x2002=80 0x2003=40 0x2004=10 0x2005=20 0x2006=200"
                 " 0x2007=300 0x2008=10 0x2009=1",
    6: _COMMON + " 0x2010=200 0x2011=16 0x2012=800 0x2013=400 0x2014=100 0x2016=80 0x2017=1",
    7: _COMMON + " 0x2022=400 0x2023=40 0x2024=100 0x2025=400 0x2026=60 0x2028:32=1000",
    8: _COMMON + " 0x2030=1 0x2031=800 0x2032=50",
    9: _COMMON + " 0x203A=1 0x2039=80 0x203B=60 0x203C=1 0x203D=10",
    10: _COMMON + " 0x1401=1 0x1405=3 0x1406=1912 0x1407=1215 0x1408=54 0x1409=1800 0x140A=1800"
                  " 0x140C:32=4938 0x140E=4",
    11: _COMMON, 18: _COMMON + " 0x1411=35", 19: _COMMON + " 0x1411=80",
    12: _COMMON + " 0x1420=4 0x1528=2 0x143C=3 0x143D=12 0x1448=1",
    13: "0x1242=2 0x1243=6 0x1244=11 0x1245=1 0x1246=1 0x1247=1 0x1208:32=1000 0x120A:32=39000 0x1009=60",
    14: _COMMON + " 0x1010=1 0x100A:32=22345 0x100C=9 0x1009=60",
    15: _COMMON + " 0x1300:32=12350 0x1302:32=18075 0x1304:32=20400 0x1310=1 0x1311=1 0x1312=1"
                  " 0x100A:32=18075 0x100C=9",
    16: "0x1242=2 0x1243=3 0x1244=11 0x1245=4 0x1246=5 0x1247=6 0x1207=4 0x1208:32=1000 0x120A:32=39000",
    17: "0x1244=6 0x1245=11 0x1246=1 0x1247=1",
    20: "0x100E=4 0x1500=1", 21: "0x100E=4", 22: _COMMON, 23: _COMMON + " 0x1529=0",
    24: _COMMON + " 0x1528=2", 25: _COMMON,
}


def overview(folder, out, lang_offset=0, touch=False):
    d = DwinSet(folder)
    pages = sorted(DEMO)
    cols = 4
    rows = (len(pages) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * 488, rows * 296), "white")
    draw = ImageDraw.Draw(sheet)
    for i, p in enumerate(pages):
        x, y = (i % cols) * 488 + 4, (i // cols) * 296 + 4
        sheet.paste(d.draw(p + lang_offset, parse_vps(DEMO[p].split()), touch), (x, y))
        draw.text((x, y + 274), f"page {p + lang_offset}", fill=(0, 0, 0))
    sheet.save(out, quality=90)


if __name__ == "__main__":
    if sys.argv[1] == "--overview":
        folder, out = sys.argv[2:4]
        overview(folder, out)
        overview(folder, out.replace(".jpg", "_touch.jpg"), touch=True)
        overview(folder, out.replace(".jpg", "_en.jpg"), lang_offset=50)
        sys.exit()
    folder, page, out, *rest = sys.argv[1:]
    touch = "--touch" in rest
    rest = [a for a in rest if a != "--touch"]
    DwinSet(folder).draw(int(page), parse_vps(rest), touch).save(out)
