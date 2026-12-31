"""Rebuild the CR-6 DWIN_SET files with dgus.py and compare byte for byte.

    python3 selftest.py <path to a CR-6 DWIN_SET folder>
"""
import pathlib
import struct
import sys

import dgus


def main(folder):
    folder = pathlib.Path(folder)
    ok = True

    def check(name, got, want):
        nonlocal ok
        same = got == want
        ok &= same
        print(f"{'OK  ' if same else 'FAIL'} {name} ({len(want)} B)")

    for icl in sorted(folder.glob("*.icl")):
        data = icl.read_bytes()
        check(icl.name, dgus.icl_bytes(dgus.icl_read(data)), data)

    data = (folder / "14ShowFile.bin").read_bytes()
    pages = {}
    for p in range((0x4000 - 0x10) // 4):
        n, hi, lo = struct.unpack(">BBH", data[0x10 + 4 * p:0x14 + 4 * p])
        o = (hi << 16) | lo
        if n:
            pages[p] = [data[o + 32 * i:o + 32 * i + 32] for i in range(n)]
    max_page = struct.unpack(">H", data[8:10])[0]
    check("14ShowFile.bin", dgus.display_file(pages, max_page), data)

    # 13: re-emit the return-key and drag records with the writers
    data = (folder / "13TouchFile.bin").read_bytes()
    i = 0
    n_ok = n_all = 0
    while data[i:i + 2] != b"\xff\xff":
        code = struct.unpack(">H", data[i + 14:i + 16])[0]
        size = {0xFE00: 64}.get(code, 32 if code >> 8 == 0xFE else 16)
        rec = data[i:i + size]
        f = struct.unpack(">8H", rec[:16])
        if code == 0xFE05:
            n_all += 1
            vp, = struct.unpack(">H", rec[0x11:0x13])
            key, = struct.unpack(">H", rec[0x14:0x16])
            mine = dgus.touch_return_key(f[0] & 0xFFF, f[1:5], vp, key, f[0] >> 12, f[5])
            n_ok += mine[:0x16] == rec[:0x16]
        i += size
    print(f"{'OK  ' if n_ok == n_all else 'FAIL'} 13TouchFile.bin return keys {n_ok}/{n_all}")
    ok &= n_ok == n_all

    cfg = (folder / "T5LCFG_272480.CFG").read_bytes()
    mine = dgus.cfg_bytes(rotation=dgus.ROT_270, background_icl=0x17, brightness=0x64,
                          standby=0x0A, load_22=True)
    check("T5LCFG_272480.CFG", mine, cfg)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main(sys.argv[1])
