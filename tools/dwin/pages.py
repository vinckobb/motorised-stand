"""What is dynamic on each page: VPs, key codes and how to render states.

Hooks are JavaScript expressions evaluated in the rendered design (helpers in
helpers.js, `dw.*`). They return the element (or an [x, y, w, h] rectangle)
the control covers. VP addresses and key codes: docs/display-spec.md.
"""
import json
import pathlib
import re

import dgus

DESIGN = pathlib.Path(__file__).resolve().parent / "design"

MODE_LABELS = {"sk": ["HRUBO", "JEMNE", "MIKRO"], "en": ["COARSE", "FINE", "MICRO"]}


# ---------------------------------------------------------------- items

class Num:
    """Artistic variable (number from digit icons), right-aligned by default."""

    def __init__(self, hook, vp, mode=dgus.VP_INT32, ints=3, decs=3, right=True,
                 minw=None, over=False):
        self.hook, self.vp, self.mode = hook, vp, mode
        self.ints, self.decs, self.right, self.minw, self.over = ints, decs, right, minw, over

    def hook_js(self, i):
        js = f"(() => {{ const e = {self.hook};"
        if self.minw:
            js += f" dw.minw(e, {json.dumps(self.minw)});"
        return js + f" dw.tag('{i}', e, true); }})();"


class VIcon:
    """Variable icon: state k (value vmin + k) is a render of the region.

    states: list of {"state": component state, "js": JavaScript run after the
    page is prepared}. over: drawn after the numbers. drag: (left, right)
    insets of a drag touch area writing 0..len(states)-1 to the VP.
    """

    def __init__(self, hook, vp, states, vmin=0, over=False, drag=None):
        self.hook, self.vp, self.states = hook, vp, states
        self.vmin, self.over, self.drag = vmin, over, drag

    def hook_js(self, i):
        return f"dw.tag('{i}', {self.hook});"


class Hide:
    """Hidden in the background and in every render (drawn by other controls)."""

    def __init__(self, hook):
        self.hook = hook

    def hook_js(self, i):
        return f"dw.tag('{i}', {self.hook}, true);"


class Page:
    def __init__(self, num, file, keys, items=(), props=None, state=None, prep="",
                 bar=True, bar_z=True):
        self.num, self.file, self.keys = num, file, keys
        self.props, self.state, self.prep = props or {}, state or {}, prep
        self.bar, self.bar_z = bar, bar and bar_z
        self.items = list(items)
        if self.bar_z:
            self.items.insert(0, Num("dw.barZ", 0x1000, minw=None))


def js(s):
    return json.dumps(s, ensure_ascii=False)


def texts(sk, en):
    """JS expression choosing the SK or EN string."""
    return f"dw.t({js(sk)}, {js(en)})"


def slider(vp=0x1009):
    states = [{"js": f"dw.slider({p});"} for p in range(101)]
    return VIcon("dw.sliderRect()", vp, states, drag=(12, 12))


def percent(tok="60"):
    return Num(f"dw.wrap('{tok}')", 0x1009, dgus.VP_UINT16, 3, 0)


def counted(n, sk_forms, en_forms):
    """Slovak / English plural: forms = (one, few, many) or (one, many)."""
    if n == 1:
        sk = sk_forms[0]
    elif 2 <= n <= 4:
        sk = sk_forms[1]
    else:
        sk = sk_forms[2]
    en = en_forms[0] if n == 1 else en_forms[1]
    return sk.replace("#", str(n)), en.replace("#", str(n))


MAX_CHANGES = 20


def change_states(el, sk_forms, en_forms, zero):
    out = []
    for n in range(MAX_CHANGES + 1):
        sk, en = zero if n == 0 else counted(n, sk_forms, en_forms)
        out.append({"js": f"{el}.textContent = {texts(sk, en)};"})
    return out


# ---------------------------------------------------------------- settings

SETTINGS_FILES = {
    5: ("SetPohyb", [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]),
    6: ("SetMechanika", [16, 17, 18, 19, 20, 21, 22, 23, 24]),
    7: ("SetHoming", [32, 33, 34, 35, 36, 37, 38, 39, 40]),
    8: ("SetOvladac", [48, "drv", 49, 50, 51, "temp"]),
    9: ("SetDisplej", [56, 57, 58, 59, 60, 61]),
}

# idx: (decimals, integer digits, min, max, default)
NUMERIC = {
    0: (2, 2, 0.10, 10.00, 5.00), 1: (1, 2, 1.0, 50.0, 10.0), 2: (2, 2, 0.05, 5.00, 0.80),
    3: (1, 2, 0.5, 50.0, 4.0), 4: (2, 2, 0.01, 1.00, 0.10), 5: (1, 2, 0.5, 50.0, 2.0),
    6: (1, 3, 1.0, 100.0, 20.0), 7: (2, 2, 0.10, 10.00, 3.00), 8: (0, 2, 0, 30, 10),
    16: (0, 3, 200, 400, 200), 17: (0, 3, 1, 256, 16), 18: (2, 2, 0.50, 40.00, 8.00),
    19: (1, 3, 5.0, 500.0, 40.0), 20: (2, 2, 0.00, 10.00, 1.00), 22: (3, 1, 0.000, 1.000, 0.080),
    34: (2, 2, 0.50, 10.00, 4.00), 35: (2, 1, 0.05, 2.00, 0.40), 36: (1, 2, 1.0, 50.0, 10.0),
    37: (2, 2, 1.50, 20.00, 4.00), 38: (0, 4, 10, 1000, 60), 40: (3, 3, 0.000, 40.000, 1.000),
    49: (0, 4, 100, 1500, 800), 50: (0, 3, 0, 100, 50), 57: (0, 3, 10, 100, 80),
    59: (0, 4, 0, 3600, 60), 61: (0, 3, 0, 100, 10),
}
# keypad page 17 shows numeric setting KEYPAD_SETTINGS[k] for VP 0x1218 = k
KEYPAD_SETTINGS = sorted(NUMERIC)


def _rows(file):
    src = (DESIGN / file).read_text(encoding="utf-8")
    rows = json.loads(re.search(r"const ROWS = (\[.*?\]);", src).group(1))
    heading = re.search(r'name="Bar" heading="([^"]*)"', src).group(1)
    return rows, heading


def setting_texts():
    """idx -> {lang: (path, name, unit)} for the numeric settings."""
    out = {}
    for _, (file, idxs) in SETTINGS_FILES.items():
        for lang, suffix in (("sk", ""), ("en", "_en")):
            rows, heading = _rows(file + suffix + ".dc.html")
            for row, idx in zip(rows, idxs):
                if row["kind"] == "num":
                    out.setdefault(idx, {})[lang] = (heading, row["label"], row.get("unit", ""))
    return out


def fmt(v, decs):
    return f"{v:.{decs}f}"


DRIVER_STATE = [("OK", "OK", "#3DD68C"), ("CHYBA", "FAULT", "#F0555A"),
                ("NEODPOVEDÁ", "NO REPLY", "#F0555A"), ("VYP", "OFF", "#A3B1BE")]
TEMP_STATE = [("< 120 °C", "< 120 °C", "#EAF0F5"), ("> 120 °C", "> 120 °C", "#F5A524"),
              ("> 143 °C", "> 143 °C", "#F0555A")]


def settings_page(num, file, idxs):
    rows, _ = _rows(file + ".dc.html")
    keys, items, over = [], [], []
    for r, (row, idx) in enumerate(zip(rows, idxs)):
        row_el = f"dw.settingRows()[{r}]"
        if row["kind"] == "num":
            decs, ints, *_ = NUMERIC[idx]
            mode = dgus.VP_INT32 if idx == 40 else dgus.VP_UINT16
            items.append(Num(f"dw.wrapNum({row_el}.querySelector('a'))", 0x2000 + idx,
                             mode, ints, decs))
            keys.append(0x0200 + idx)
        elif row["kind"] == "opt":
            states = [{"state": {"sel": {str(r): j}}} for j in range(len(row["opts"]))]
            items.append(VIcon(f"{row_el}.querySelector('[role=group]')", 0x2000 + idx, states))
            keys += [0x0300 + 4 * idx + j for j in range(len(row["opts"]))]
        else:
            table, vp = (DRIVER_STATE, 0x1403) if idx == "drv" else (TEMP_STATE, 0x140F)
            el = f"{row_el}.children[1]"
            states = [{"js": f"{el}.textContent = {texts(sk, en)}; {el}.style.color = '{c}';"}
                      for sk, en, c in table]
            items.append(VIcon(f"dw.pad(dw.box({el}), 60, 0, 0, 0)", vp, states))
        if file == "SetOvladac" and idx in (49, 50, 51):
            over.append(VIcon(row_el, 0x2100 + idx,
                              [{"js": f"{row_el}.style.opacity = '0.35';"}], vmin=1, over=True))
    return Page(num, file, keys, items + over)


# ---------------------------------------------------------------- pages

STEPS = ["0.005", "0.01", "0.05", "0.1", "0.5", "1", "5", "10"]

STOP = 0x0110


def keypad_keys(plusminus=True):
    order = "789456123"
    keys = [0x0150 + int(c) for c in order]
    return keys + [0x015B if plusminus else None, 0x0150, 0x015A]


def keypad_cells(value_el):
    """8 character cells (VP 0x1240..0x1247, 1..10 = digits 0..9, 11 '.', 12 '-')."""
    items = [Hide(value_el)]
    for k in range(8):
        states = [{"js": f"dw.cellChar({value_el}, {k}, {js(c)});"} for c in "0123456789.-"]
        items.append(VIcon(f"dw.cell({value_el}, {k})", 0x1240 + k, states, vmin=1))
    return items


ENTRY = "dw.text('15.000')"


def goto_keypad():
    return Page(13, "Klavesnica", [0x0160, 0x0161, 0x015F] + keypad_keys() + [0x015C, 0x015D, 0x015E],
                [*keypad_cells(ENTRY),
                 VIcon("dw.all('[role=group]')[0]", 0x1206,
                       [{"js": f"dw.seg(dw.all('[role=group]')[0], {j});"} for j in range(2)]),
                 Num("dw.wrap('1.000')", 0x1208, minw="-00.000"),
                 Num("dw.wrap('39.000')", 0x120A, minw="-00.000"),
                 slider(), percent()],
                bar=False)


def save_keypad():
    title = "dw.text(dw.t('ULOŽIŤ DO P4', 'SAVE TO P4'))"
    return Page(16, "Klavesnica", [0x0160, 0x0161, 0x0162, 0x015F] + keypad_keys()
                + [0x015C, 0x015D, 0x015E],
                [*keypad_cells("dw.text('12.345')"),
                 VIcon("dw.all('[role=group]')[0]", 0x1206,
                       [{"js": f"dw.seg(dw.all('[role=group]')[0], {j});"} for j in range(2)]),
                 VIcon(f"dw.pad(dw.box({title}), 0, 0, 30, 0)", 0x1207,
                       [{"js": f"{title}.textContent = {texts('ULOŽIŤ DO P', 'SAVE TO P')} + {n};"}
                        for n in range(1, 7)], vmin=1),
                 Num("dw.wrap('1.000')", 0x1208, minw="-00.000"),
                 Num("dw.wrap('39.000')", 0x120A, minw="-00.000")],
                bar=False, props={"slot": "P4"})


def setting_keypad():
    st = setting_texts()
    path = "dw.text(dw.t('Nastavenia › Pohyb', 'Settings › Move'))"
    name = "dw.text(dw.t('Rýchlosť hrubo', 'Speed coarse'))"
    unit = "dw.text('mm/s')"
    rng = "dw.text('0.10 – 10.00')"
    dflt = "dw.text(dw.t('Predvolené 5.00', 'Default 5.00'))"
    states = []
    for idx in KEYPAD_SETTINGS:
        decs, _, lo, hi, d = NUMERIC[idx]
        sk, en = st[idx]["sk"], st[idx]["en"]
        states.append({"js": (
            f"const u = {unit}; u.style.display = 'inline-block';"
            f" u.style.width = u.getBoundingClientRect().width + 'px'; u.style.textAlign = 'left';"
            f" {path}.textContent = {texts(sk[0], en[0])};"
            f" {name}.textContent = {texts(sk[1], en[1])};"
            f" u.textContent = {texts(sk[2], en[2])};"
            f" {rng}.textContent = {js(fmt(lo, decs) + ' – ' + fmt(hi, decs))};"
            f" {dflt}.textContent = {texts('Predvolené ', 'Default ')} + {js(fmt(d, decs))};")})
    # every region reads the same states; the elements are found before the change
    stretch = "dw.stretch({})"
    return Page(17, "KlavesnicaNast", [0x0162, 0x015F] + keypad_keys(False) + [0x015C, 0x015D, 0x015E],
                [*keypad_cells("dw.text('5.00')"),
                 VIcon(stretch.format(path), 0x1218, states),
                 VIcon(stretch.format(name), 0x1218, states),
                 VIcon(f"dw.box({unit})", 0x1218, states),
                 VIcon(stretch.format(f"{rng}.parentElement"), 0x1218, states),
                 VIcon(f"dw.box({dflt}.parentElement)", 0x1218, states)],
                bar=False)


def build_pages():
    main_z = "dw.wrap('12.345')"
    gauge_states = [{"js": f"dw.style('height: 31%').style.height = '{p * 2.5}%';"
                           f" dw.style('top: 31%').style.top = '{p * 2.5}%';"} for p in range(41)]
    speed_states = []
    for i in range(21):
        js_ = "const f = dw.style('bottom: 50%; height: 26%');"
        if i <= 10:
            js_ += f" f.style.height = '{(10 - i) * 5}%';"
        else:
            js_ += (" f.style.bottom = 'auto'; f.style.top = '50%';"
                    f" f.style.height = '{(i - 10) * 5}%'; f.style.borderRadius = '0 0 4px 4px';")
        speed_states.append({"js": js_})
    arrow = "dw.wrap('▲')"
    arrow_states = [{"js": f"{arrow}.textContent = ' ';"}, {"js": ""},
                    {"js": f"{arrow}.textContent = '▼';"}]

    pages = [
        Page(0, "Start", [], [
            Num("dw.wrap('0.4')", 0x1420, dgus.VP_UINT16, 2, 1),
            VIcon("dw.box(dw.style('margin-top: auto; width: 100%'))", 0x1502, [
                {"js": "dw.style('margin-top: auto; width: 100%').style.visibility = 'visible';"
                       f" dw.style('width: 30%; height: 8px').style.width = '{w}%';"
                       f" dw.text(dw.t('krok 1 / 3', 'step 1 / 3')).textContent ="
                       f" {texts(f'krok {n} / 3', f'step {n} / 3')};"}
                for n, w in ((1, 30), (2, 65), (3, 95))], vmin=1)],
             prep="const v = dw.text(dw.t('Firmvér 0.4 · Displej 0x54', 'Firmware 0.4 · Display 0x54'));"
                  " v.textContent = dw.t('Firmvér 0.4', 'Firmware 0.4');"
                  " dw.style('margin-top: auto; width: 100%').style.visibility = 'hidden';",
             bar=False),

        Page(1, "Main", [STOP, 0x0111, 0x0112, 0x0113, 0x0114, 0x0115], [
            VIcon("dw.pad(dw.box(dw.style('top: 31%').parentElement), 6, 3, 6, 3)", 0x1006, gauge_states),
            VIcon("dw.pad(dw.box(dw.style('bottom: 50%; height: 26%').parentElement), 5, 2, 5, 2)",
                  0x1005, speed_states),
            VIcon("dw.all('button')[3].parentElement", 0x1008,
                  [{"state": {"mode": m}} for m in range(3)]),
            Num(main_z, 0x1000, minw="00.000"),
            Num("dw.wrap('0.250')", 0x1002, minw="-00.000"),
            VIcon(f"dw.box({arrow})", 0x100D, arrow_states),
            Num("dw.wrap('0.42')", 0x1004, dgus.VP_UINT16, 2, 2, minw="00.00")],
             prep="dw.text('+0.250 mm').textContent = '0.250 mm';", bar_z=False),
    ]

    step_btns = [0x0120 + i for i in range(8)]
    step_label = "dw.all('button')[{}].querySelector('span')"

    def step_label_icon(b):
        el = step_label.format(b)
        return VIcon(f"[dw.box(dw.all('button')[{b}])[0] + 2, dw.box({el})[1],"
                     f" dw.box(dw.all('button')[{b}])[2] - 4, dw.box({el})[3]]", 0x1010,
                     [{"state": {"step": s}} for s in STEPS])

    move_common = [
        VIcon("dw.all('button')[0].parentElement", 0x1010, [{"state": {"step": s}} for s in STEPS]),
        step_label_icon(8), step_label_icon(9),
        Num("dw.wrap('12.345')", 0x1000, minw="00.000"),
        Num("dw.wrap('0.250')", 0x1002, minw="-00.000"),
        slider(), percent()]
    rel_prep = "dw.text('+0.250 mm').textContent = '0.250 mm';"
    pages.append(Page(2, "Pohyb", step_btns + [0x0128, 0x0129, 0x012A], move_common + [
        VIcon("dw.box(dw.text('ABS'))", 0x1014, [{"js": ""}, {"js": "dw.freeze(dw.text('ABS')).textContent = 'REL';"}]),
        Num("dw.wrap('15.000')", 0x1012, minw="-00.000")], prep=rel_prep, bar_z=False))
    stop_btn = "dw.all('button')[10]"
    pages.append(Page(14, "Pohyb", step_btns + [0x0128, 0x0129, STOP], move_common + [
        Num("dw.wrap('22.345')", 0x100A, minw="-00.000"),
        VIcon(f"(() => {{ const b = dw.box({stop_btn}); return [b[0], b[1] + b[3] - 4, b[2], 4]; }})()",
              0x100C, [{"js": f"dw.style('height: 4px; width: 45%').style.width = '{p * 5}%';"}
                       for p in range(21)])], prep=rel_prep, bar_z=False, props={"moving": True}))

    # positions
    slot_keys = []
    for i in range(6):
        slot_keys += [0x0140 + i, 0x0148 + i]
    go = "dw.all('button').filter(b => dw.norm(b.textContent) === dw.t('CHOĎ', 'GO'))"

    def slot_items():
        items = []
        for i in range(6):
            val = f"dw.text('P{i + 1}').nextElementSibling"
            items.append(Num(f"dw.wrapNum({val})", 0x1300 + 2 * i, minw="00.000"))
            items.append(VIcon(f"{go}[{i}]", 0x1310 + i,
                               [{"js": f"dw.copyStyle({go}[3], {go}[{i}]);"},
                                {"js": f"dw.copyStyle({go}[0], {go}[{i}]);"}]))
            # "empty" over the value; hidden when the slot is set (value 1)
            items.append(VIcon(f"[dw.box({val})[0], dw.box({val})[1],"
                               f" dw.box(dw.all('a')[{i}])[0] - 6 - dw.box({val})[0], dw.box({val})[3]]",
                               0x1310 + i,
                               [{"js": f"{val}.setAttribute('style', dw.emptyStyle);"
                                       f" {val}.textContent = {texts('prázdna', 'empty')};"}],
                               vmin=0, over=True))
        return items

    slot_prep = ("dw.emptyStyle = dw.text('P4').nextElementSibling.getAttribute('style');"
                 " for (let i = 1; i <= 6; i++) { const v = dw.text('P' + i).nextElementSibling;"
                 " v.textContent = '12.350 mm'; dw.copyStyle(dw.text('P1').nextElementSibling, v); }")
    pages.append(Page(3, "Pozicie", [0x0130, 0x0131] + slot_keys, slot_items() + [
        Num("dw.wrap('1.000')", 0x2028, minw="00.000"),
        Num("dw.wrap('14.820')", 0x1322, minw="00.000")], prep=slot_prep))
    pages.append(Page(15, "Pozicie", [STOP] + slot_keys, slot_items() + [
        Num("dw.wrap('18.075')", 0x100A, minw="-00.000"),
        VIcon("(() => { const b = dw.box(dw.all('button')[0]); return [b[0], b[1] + b[3] - 4, b[2], 4]; })()",
              0x100C, [{"js": f"dw.style('height: 4px; width: 45%').style.width = '{p * 5}%';"}
                       for p in range(21)])],
        prep=slot_prep + " dw.text('→ P2 · 18.075').textContent = '→ 18.075';", props={"moving": True}))

    tile = "dw.text(dw.t('2 neuložené zmeny', '2 unsaved changes'))"
    pages.append(Page(4, "Nastavenia", [0x0170 + i for i in range(8)], [
        VIcon(f"dw.stretch({tile})", 0x1528,
              change_states(tile, ("# neuložená zmena", "# neuložené zmeny", "# neuložených zmien"),
                            ("# unsaved change", "# unsaved changes"),
                            ("žiadne zmeny", "no changes")))]))

    for num, (file, idxs) in SETTINGS_FILES.items():
        pages.append(settings_page(num, file, idxs))

    # diagnostics
    def input_row(k, vp, sk, en):
        row = f"dw.text(dw.t({js(sk[0])}, {js(en[0])})).parentElement"
        active = "dw.text(dw.t('Spínač DOLE', 'Bottom switch')).parentElement"
        idle = "dw.text(dw.t('Spínač HORE', 'Top switch')).parentElement"
        return VIcon(row, vp, [
            {"js": f"const r = {row}; dw.copyStyle({idle}, r); r.children[2].textContent = {texts(sk[1], en[1])};"},
            {"js": f"const r = {row}; dw.copyStyle({active}, r); r.children[2].textContent = {texts(sk[2], en[2])};"}])

    drv = "dw.text(dw.t('Ovládač', 'Driver')).parentElement"
    drv_states = [{"js": f"{drv}.children[2].textContent = {texts(f'UART OK · adr. {a}', f'UART OK · addr. {a}')};"}
                  for a in range(4)]
    for sk, en, c in (("chyba", "fault", "#F0555A"), ("neodpovedá", "no reply", "#F0555A"),
                      ("UART vyp.", "UART off", "#A3B1BE")):
        drv_states.append({"js": f"{drv}.children[2].textContent = {texts(sk, en)};"
                                 f" {drv}.children[0].style.background = '{c}';"})
    dot = "dw.style('left: 56%; top: 30%')"
    dot_states = []
    for gy in range(12):
        for gx in range(12):
            dot_states.append({"js": f"const d = {dot}, b = d.parentElement.getBoundingClientRect();"
                                     f" d.style.left = (12 + {gx} * (b.width - 24) / 11) + 'px';"
                                     f" d.style.top = (12 + {gy} * (b.height - 24) / 11) + 'px';"})
    pages.append(Page(10, "Diagnostika", [0x0180, 0x0181, 0x0182, 0x0183], [
        input_row(0, 0x1400, ("Spínač HORE", "voľný", "aktívny"), ("Top switch", "free", "active")),
        input_row(1, 0x1401, ("Spínač DOLE", "voľný", "aktívny"), ("Bottom switch", "free", "active")),
        input_row(2, 0x1402, ("Tlačidlo joy.", "uvoľnené", "stlačené"), ("Joy button", "released", "pressed")),
        VIcon(drv, 0x1405, drv_states),
        VIcon(f"{dot}.parentElement", 0x1408, dot_states),
        Num("dw.wrap('1912')", 0x1406, dgus.VP_UINT16, 4, 0),
        Num("dw.wrap('1215')", 0x1407, dgus.VP_UINT16, 4, 0),
        Num("dw.wrap('1800', 0)", 0x1409, dgus.VP_UINT16, 4, 0),
        Num("dw.wrap('1800', 1)", 0x140A, dgus.VP_UINT16, 4, 0),
        Num("dw.wrap('4938')", 0x140C, dgus.VP_INT32, 7, 0),
        Num("dw.wrap('0.4')", 0x140E, dgus.VP_UINT16, 3, 1)],
        prep="dw.text('4 938').textContent = '4938';"))

    pages.append(Page(11, "Vola", [0x0190], [], state={"step": 0}))
    pages.append(Page(18, "Vola", [0x0191, 0x0192], [
        Num("dw.wrap('0.035')", 0x1411, dgus.VP_UINT16, 1, 3)], state={"step": 1, "count": 7}))
    pages.append(Page(19, "Vola", [0x0193, 0x0194], [
        Num("dw.wrap('0.080')", 0x1411, dgus.VP_UINT16, 1, 3)], state={"step": 2, "count": 16}))

    info = "dw.text(dw.t({}, {})).nextElementSibling"
    sysdrv = info.format(js("Ovládač"), js("Driver"))
    sysset = info.format(js("Nastavenia"), js("Settings"))
    syshome = info.format(js("Posledný homing"), js("Last homing"))
    right = "[dw.box({0})[0] + dw.box({0})[2] - 150, dw.box({0})[1], 150, dw.box({0})[3]]"
    pages.append(Page(12, "System", [0x01A0, 0x01A1, 0x01A2, 0x01A3], [
        Num("dw.wrap('0.4')", 0x1420, dgus.VP_UINT16, 2, 1),
        VIcon(right.format(sysdrv), 0x1403, [
            {"js": f"{sysdrv}.textContent = {texts(sk, en)};"} for sk, en in (
                ("TMC2209 · UART", "TMC2209 · UART"), ("TMC2209 · chyba", "TMC2209 · fault"),
                ("TMC2209 · neodpovedá", "TMC2209 · no reply"), ("STEP/DIR", "STEP/DIR"))]),
        VIcon(right.format(sysset), 0x1528,
              change_states(sysset, ("# neuložená", "# neuložené", "# neuložených"),
                            ("# unsaved", "# unsaved"), ("žiadne", "none"))),
        Num("dw.wrap('3')", 0x143C, dgus.VP_UINT16, 5, 0),
        Num("dw.wrap('12')", 0x143D, dgus.VP_UINT16, 2, 0),
        VIcon(right.format(syshome), 0x1448, [
            {"js": f"{syshome}.textContent = '—'; {syshome}.style.color = '#A3B1BE';"},
            {"js": f"{syshome}.textContent = 'OK';"},
            {"js": f"{syshome}.textContent = {texts('CHYBA', 'FAILED')}; {syshome}.style.color = '#F0555A';"}])],
        prep=f"{info.format(js('Displej (DGUS)'), js('Display (DGUS)'))}.textContent = 'T5L';"))

    pages += [goto_keypad(), save_keypad(), setting_keypad()]

    # pop-ups
    para = "dw.all('[role=dialog] > span')[0]"
    buttons = "dw.all('[role=dialog] button')[0].parentElement"
    title = "dw.all('#dlg-title')[0]"
    homing_states = []
    for d_sk, d_en in (("HORE", "TOP"), ("DOLE", "BOTTOM")):
        for n, w, sk, en in ((1, 30, f"rýchly nábeh na spínač {d_sk}", f"fast approach to the {d_en} switch"),
                             (2, 65, f"pomalý nábeh na spínač {d_sk}", f"slow approach to the {d_en} switch"),
                             (3, 95, "odskok od spínača", "backing off the switch")):
            homing_states.append({"js": (
                f"{para}.textContent = {texts(f'Krok {n} / 3 · {sk}. Joystick je počas homingu vypnutý.', f'Step {n} / 3 · {en}. The joystick is disabled during homing.')};"
                f" {para}.nextElementSibling.firstElementChild.style.width = '{w}%';")})
    pages.append(Page(20, "PopHoming", [0x01B2], [
        VIcon(f"dw.until({para}, {buttons})", 0x1500, homing_states)], bar_z=False))

    limit_states = [{"js": ""}, {"js": (
        f"{title}.textContent = {texts('Koncový spínač DOLE', 'BOTTOM limit switch')};"
        f" {para}.textContent = {texts('Pohyb nadol je zablokovaný, opačným smerom môžeš pokračovať. Pri náraze sa mohli stratiť kroky, preto bola nula zrušená.', 'Downward motion is blocked; you can still move the other way. Steps may have been lost in the hit, so the zero was cleared.')};")}]
    pages.append(Page(21, "PopLimit", [0x01B0, 0x01B1], [
        VIcon(f"dw.union({title}, {para})", 0x1501, limit_states)]))

    faults = [
        ("Prehriatie ovládača (OT). Motor je vypnutý. Nechaj ovládač vychladnúť a potvrď.",
         "Driver over-temperature (OT). The motor is disabled. Let the driver cool down, then confirm."),
        ("Skrat na výstupe motora. Motor je vypnutý. Skontroluj kabeláž motora a potvrď.",
         "Short circuit on the motor output. The motor is disabled. Check the motor wiring, then confirm."),
        ("Ovládač neodpovedá cez UART. Skontroluj napájanie a kabeláž ovládača a potvrď.",
         "The driver does not answer over UART. Check its power and wiring, then confirm."),
        ("Ovládač hlási chybu. Motor je vypnutý. Potvrď a skús pohyb znova.",
         "The driver reports an error. The motor is disabled. Confirm and try again.")]
    pages.append(Page(22, "PopChyba", [0x01B3], [
        VIcon(f"dw.until({para}, {buttons})", 0x1508,
              [{"js": f"{para}.textContent = {texts(sk, en)};"} for sk, en in faults])]))

    targets = [(f"Presun na pozíciu P{i} potrebuje homing. Spustiť ho teraz?",
                f"Moving to position P{i} needs homing first. Start homing now?") for i in range(1, 7)]
    targets += [("Presun na výmenu nástavca potrebuje homing. Spustiť ho teraz?",
                 "Moving to the attachment change position needs homing first. Start homing now?"),
                ("Presun na poslednú polohu potrebuje homing. Spustiť ho teraz?",
                 "Moving to the last position needs homing first. Start homing now?"),
                ("Presun na zadanú polohu potrebuje homing. Spustiť ho teraz?",
                 "Moving to an absolute position needs homing first. Start homing now?")]
    pages.append(Page(23, "PopBezNuly", [0x01B2, 0x01B1], [
        VIcon(f"dw.until({para}, {buttons})", 0x1529,
              [{"js": f"{para}.textContent = {texts(sk, en)};"} for sk, en in targets])]))

    save_states = []
    for n in range(MAX_CHANGES + 1):
        if n == 0:
            sk, en = ("V nastaveniach nie sú neuložené zmeny.", "There are no unsaved changes.")
        else:
            a, b = counted(n, ("je # neuložená zmena", "sú # neuložené zmeny", "je # neuložených zmien"),
                           ("is # unsaved change", "are # unsaved changes"))
            sk = f"V nastaveniach {a}. Bez uloženia platia len do vypnutia."
            en = f"There {b}. Without saving they only last until power-off."
        save_states.append({"js": f"{para}.textContent = {texts(sk, en)};"})
    pages.append(Page(24, "PopUlozit", [0x01B0, 0x01B5, 0x01B4], [
        VIcon(f"dw.until({para}, {buttons})", 0x1528, save_states)]))
    pages.append(Page(25, "PopReset", [0x01B2, 0x01B6], []))
    return pages


PAGES = build_pages()
