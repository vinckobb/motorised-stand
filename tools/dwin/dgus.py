"""Writers for the DWIN T5L DGUS II project files.

The formats were worked out from the T5L DGUS II application guide and
checked against the working DWIN_SET of the Creality CR-6 (same CXSW043
display): every writer here rebuilds those files byte for byte (see
`selftest.py`).

  *.ICL          icon / background library (JPEG images)
  13*.bin        touch controls
  14*.bin        display controls
  T5LCFG*.CFG    display configuration
"""
import io
import struct

from PIL import Image


# ---------------------------------------------------------------- helpers

def crc16_modbus(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc


def jpeg_bytes(img, quality=92):
    """Baseline JFIF JPEG with 4:2:0 subsampling, as DGUS expects."""
    buf = io.BytesIO()
    img.convert("RGB").save(buf, "JPEG", quality=quality, subsampling=2,
                            optimize=False, progressive=False)
    return buf.getvalue()


def _sos_end(jpg):
    """Length of the JPEG up to the end of the SOS segment header."""
    i = 2
    while True:
        if jpg[i] != 0xFF:
            raise ValueError("bad JPEG marker")
        marker = jpg[i + 1]
        length = struct.unpack(">H", jpg[i + 2:i + 4])[0]
        if marker == 0xDA:
            return i + 2 + length
        i += 2 + length


# ---------------------------------------------------------------- ICL

def icl_bytes(icons):
    """icons: dict id -> (width, height, jpeg bytes) or PIL image.

    Ids may have gaps (missing ids point to 0). Max id 255.
    """
    norm = {}
    for i, v in icons.items():
        if isinstance(v, Image.Image):
            v = (v.width, v.height, jpeg_bytes(v))
        norm[i] = v
    count = max(norm)
    if count > 255:
        raise ValueError("ICL holds at most 256 icons")
    table_end = 0x10 + (count + 1) * 4
    offsets = [0] * (count + 1)
    body = bytearray()
    for i in range(count + 1):
        if i not in norm:
            continue
        w, h, jpg = norm[i]
        a = _sos_end(jpg)
        data = jpg + b"\0" * 8
        while (10 + len(data)) % 4:
            data += b"\0"
        offsets[i] = table_end + len(body)
        body += struct.pack(">HHHI", w, h, a, len(data) - a) + data
    rest = bytearray()
    rest += struct.pack(">I", 0)  # file length - 8, filled below
    rest += bytes([0x04, 0x00, count, 0x00])
    for o in offsets:
        rest += struct.pack(">I", o)
    rest += body
    total = 8 + len(rest)
    rest[0:4] = struct.pack(">I", total - 8)
    crc = crc16_modbus(rest)
    return b"DGUS_3" + struct.pack("<H", crc) + bytes(rest)


def icl_read(data):
    """Inverse of icl_bytes: dict id -> (w, h, jpeg bytes without padding)."""
    count = data[14]
    out = {}
    for i in range(count + 1):
        o = struct.unpack(">I", data[0x10 + 4 * i:0x14 + 4 * i])[0]
        if not o:
            continue
        w, h, a = struct.unpack(">HHH", data[o:o + 6])
        b = struct.unpack(">I", data[o + 6:o + 10])[0]
        jpg = data[o + 10:o + 10 + a + b]
        end = jpg.rfind(b"\xff\xd9") + 2
        out[i] = (w, h, jpg[:end])
    return out


# ---------------------------------------------------------------- 13: touch

NO_PAGE = 0xFF00


def touch_return_key(page, area, vp, code, audio=0, next_page=NO_PAGE):
    """Return key code control: writes `code` to `vp` (auto uploaded)."""
    xs, ys, xe, ye = area
    rec = struct.pack(">HHHHHHHH", (audio << 12) | page, xs, ys, xe, ye,
                      next_page, NO_PAGE, 0xFE05)
    rec += bytes([0xFE]) + struct.pack(">H", vp) + bytes([0x00])
    rec += struct.pack(">H", code) + bytes([0x00])  # hold-time byte
    return rec + b"\0" * (32 - len(rec))


def touch_drag(page, area, vp, v_begin, v_end, vertical=False, audio=0):
    """Drag adjustment (slider): writes the value to `vp` while dragging."""
    xs, ys, xe, ye = area
    rec = struct.pack(">HHHHHHHH", (audio << 12) | page, xs, ys, xe, ye,
                      NO_PAGE, NO_PAGE, 0xFE03)
    rec += bytes([0xFE]) + struct.pack(">H", vp) + bytes([0x01 if vertical else 0x00])
    rec += struct.pack(">HHHHHH", xs, ys, xe, ye, v_begin, v_end)
    return rec


def touch_file(records):
    return b"".join(records) + b"\xff\xff"


# ---------------------------------------------------------------- 14: display

def _rec(kind, params):
    words = struct.pack(">H", 0x5A00 | kind) + struct.pack(">HH", 0xFFFF, len(params) // 2)
    rec = words + params
    if len(rec) > 32:
        raise ValueError("control record too long")
    return rec + b"\0" * (32 - len(rec))


def var_icon(vp, x, y, v_min, v_max, icon_min, icon_max, lib, opaque=True):
    params = struct.pack(">HHHHHHH", vp, x, y, v_min, v_max, icon_min, icon_max)
    params += bytes([lib, 0x01 if opaque else 0x00, 0x00, 0x00, 0x00, 0x00])
    return _rec(0x00, params)


VP_INT16, VP_INT32, VP_UINT16, VP_UINT32 = 0x00, 0x01, 0x05, 0x06


def artistic(vp, x, y, icon0, lib, int_digits, dec_digits, vp_mode,
             right=True, opaque=True):
    """Artistic variable: number drawn with icons [0123456789-.] from icon0.

    (x, y) is the upper-left corner, or the upper-right corner when right.
    """
    params = struct.pack(">HHHH", vp, x, y, icon0)
    params += bytes([lib, 0x01 if opaque else 0x00, int_digits, dec_digits,
                     vp_mode, 0x01 if right else 0x00, 0x00, 0x00, 0x00, 0x00])
    return _rec(0x03, params)


def display_file(pages, max_page=None):
    """pages: dict page -> list of 32-byte records (drawn in that order)."""
    if max_page is None:
        max_page = max(pages) if pages else 0
    head = bytearray(b"\x14DGUS_2\x10" + struct.pack(">H", max_page))
    head += b"\0" * (0x10 - len(head))
    table = bytearray()
    body = bytearray()
    for p in range((0x4000 - 0x10) // 4):
        recs = pages.get(p, [])
        if len(recs) > 255:
            raise ValueError(f"page {p}: more than 255 controls")
        o = 0x4000 + len(body)  # empty pages point at the running offset
        # [count, offset 24-bit]; the CR-6 file only shows offsets < 64 KiB
        table += struct.pack(">BBH", len(recs), o >> 16, o & 0xFFFF)
        body += b"".join(recs)
    return bytes(head + table + body + b"\xff" * 32)


# ---------------------------------------------------------------- CFG

ROT_0, ROT_90, ROT_180, ROT_270 = 0, 1, 2, 3


def cfg_bytes(rotation=ROT_0, background_icl=32, brightness=0x64,
              standby=0x64, touch_sound=True, auto_upload=True, load_22=False):
    """T5LCFG file, modelled on the CR-6 one (46 bytes)."""
    b = bytearray(46)
    b[0:5] = b"T5LC1"
    bits = 0 << 7                 # no CRC on the serial frames
    bits |= 0 << 6                # no music
    bits |= (1 if load_22 else 0) << 5  # load the 22 file (VP initial values)
    bits |= (1 if auto_upload else 0) << 4
    bits |= (1 if touch_sound else 0) << 3
    bits |= 0 << 2                # backlight standby off (firmware dims)
    bits |= rotation & 3
    b[5] = bits
    b[6] = 0x00                   # system config
    b[7] = 0x10                   # WAE id, as in CR-6
    b[8] = background_icl
    b[9] = 0x28                   # touch panel sampling
    b[10:12] = struct.pack(">H", 0x001C)  # 115200 baud
    b[12] = brightness
    b[13] = standby
    b[14:16] = struct.pack(">H", 0x0BB8)  # standby time (unused)
    # 0x10..0x1F display timing: 0 = keep factory values
    b[0x22] = 0x14                # touch sensitivity, as in CR-6
    b[0x26] = 0xFE
    b[0x28] = 0x6E
    b[0x29:0x2B] = struct.pack(">H", 0x0BB8)
    b[0x2B] = 0x00
    b[0x2C] = 0xF0
    b[0x2D] = 0x0A
    return bytes(b)
