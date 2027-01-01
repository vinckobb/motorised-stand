#!/usr/bin/env python3
"""Replika hlavnej dosky na 3D tlac. Vstup: JSON z pcb_data.py a priecinok s KiCad STEP modelmi.
Pouzitie: pcb_replika.py pcb.json KICAD_3D VYSTUP
Vystup: 4 farebne casti (green/black/grey/white) + spojeny STL, a hola doska s dierami.
Tlaci sa bez podpier: previsy su skosene, vyplnene alebo podoprete rebrami.
Poloha a podorys su z KiCadu. ODHAD vysky: JST VH, XL6009, TMC2209 (oznacene # ODHAD)."""
import json, sys, os, math
import cadquery as cq, numpy as np, trimesh, manifold3d as m3
from collections import defaultdict
D = json.load(open(sys.argv[1])); LIB = sys.argv[2]; OUT = sys.argv[3]
T = 1.6                       # hrubka dosky
VH_H, VH_PIN = 8.5, 4.5       # JST B3PS-VH: vyska z katalogu, os pinov je ODHAD
FP = {f["ref"]: f for f in D["fp"]}
C = defaultdict(list)         # farba -> manifoldy

def man(shape, tol=0.05):
    v, t = shape.tessellate(tol, 0.25)
    m = trimesh.Trimesh(np.array([p.toTuple() for p in v]), np.array(t))
    m.merge_vertices(digits_vertex=5)
    r = m3.Manifold(m3.Mesh(m.vertices.astype(np.float32), m.faces.astype(np.uint32)))
    assert r.status() == m3.Error.NoError, r.status()
    return r
def add(col, w):
    for s in (w.solids().vals() if isinstance(w, cq.Workplane) else [w]): C[col].append(man(s))
def box(x0, x1, y0, y1, z0, z1, ch=0):
    b = cq.Workplane().box(x1-x0, y1-y0, z1-z0, centered=False).translate((x0, y0, z0+T))
    return b.edges(">Z").chamfer(ch) if ch else b
def cbox(cx, cy, w, d, z0, z1, ch=0): return box(cx-w/2, cx+w/2, cy-d/2, cy+d/2, z0, z1, ch)
def cyl(cx, cy, d, z0, z1): return cq.Workplane().circle(d/2).extrude(z1-z0).translate((cx, cy, z0+T))
def place(w, f): return w.rotate((0,0,0),(0,0,1), f["rot"]).translate((f["at"][0], f["at"][1], T))
def model(f):
    """KiCad STEP, bez vyvodov pod doskou"""
    s = cq.importers.importStep(os.path.join(LIB, f["models"][0][0].replace(".wrl", ".step")))
    cut = cq.Workplane().box(200, 200, 50, centered=(True, True, False)).translate((0, 0, -50))
    return [place(cq.Workplane(x).cut(cut), f) for x in s.solids().vals()]

# --- doska ---
def board(holes):
    o = cq.Workplane().polyline([tuple(p) for p in D["outline"]]).close().extrude(T)
    for h in D["holes"]:
        big = h["ref"][0] == "H"
        if not (holes or big): continue
        # tlacene diery vychadzaju mensie, preto pridavok
        k = 0.2 if big else 0.35
        w, d = h["drill"][0] + k, h["drill"][1] + k
        c = cq.Workplane("XY", origin=(h["at"][0], h["at"][1], -1))
        c = c.circle(w/2).extrude(4) if abs(w-d) < .01 else c.slot2D(max(w, d), min(w, d), 0 if w > d else 90).extrude(4)
        o = o.cut(c)
    return o
add("green", board(False))

# --- SMD: telo podla puzdra, vyvody podla plosok ---
CHIP = {"C_0805": (2.0, 1.25, 1.25, "black"), "R_0805": (2.0, 1.25, .6, "black"), "C_1206": (3.2, 1.6, 1.6, "black"),
        "LED_0805": (2.0, 1.25, 1.1, "white"), "Fuse_1812": (4.6, 3.3, 1.2, "green"), "Fuse_2920": (7.4, 5.2, 1.3, "green")}
def chip(f, L, W, H, col):
    a, b = f["pads"][0]["at"], f["pads"][1]["at"]; horiz = abs(a[0]-b[0]) > abs(a[1]-b[1])
    cx, cy = (a[0]+b[0])/2, (a[1]+b[1])/2; t = max(.5, L*.17)
    def seg(u0, u1, h, w): return box(cx+u0, cx+u1, cy-w/2, cy+w/2, 0, h) if horiz else box(cx-w/2, cx+w/2, cy+u0, cy+u1, 0, h)
    add(col, seg(-L/2+t, L/2-t, H-.1 if H > .8 else H, W-.1))
    for u in (-L/2, L/2-t): add("grey", seg(u, u+t, H, W))
def leads(f, body, h=.6):
    """zjednodusene nozicky: od konca plosky po telo"""
    x0, x1, y0, y1 = body
    for p in f["pads"]:
        (x, y), (w, d) = p["at"], p["size"]; w2, d2 = max(w, .6)/2, max(d, .6)/2
        if x < x0: add("grey", box(max(x-w2, x0-1.6), x0+.3, y-d2, y+d2, 0, h))
        elif x > x1: add("grey", box(x1-.3, min(x+w2, x1+1.6), y-d2, y+d2, 0, h))
for f in D["fp"]:
    i = f["id"]; x, y = f["at"]
    k = next((k for k in CHIP if i.startswith(k)), None)
    if k: chip(f, *CHIP[k]); continue
    if i.startswith("D_SM"):
        L, W, H = (4.3, 2.6, 2.2) if "SMA" in i else (4.4, 3.6, 2.3)
        add("black", cbox(x, y, L, W, 0, H, .3))
        for s in (-1, 1): add("grey", box(*sorted((x+s*(L/2-.2), x+s*(L/2+.6))), y-W*.3, y+W*.3, 0, .8))
        k0 = min(f["pads"], key=lambda p: p["n"])["at"][0]; s = 1 if k0 > x else -1
        add("white", box(*sorted((x+s*(L/2-.5), x+s*(L/2-1.3))), y-W/2+.4, y+W/2-.4, H, H+.2))   # prazok katody
    elif i.startswith(("SOIC", "SOT")):
        n = {"SOIC-8": (3.9, 4.9, 1.7), "SOIC-1": (3.9, 9.9, 1.7), "SOT-22": (3.5, 6.5, 1.7), "SOT-23": (1.6, 2.9, 1.3)}[i[:6]]
        b = (x-n[0]/2, x+n[0]/2, y-n[1]/2, y+n[1]/2)
        body = box(*b, 0, n[2], .25); p1 = next((p["at"] for p in f["pads"] if p["n"] == "1"))
        if n[1] > 4: body = body.cut(cyl(b[0]+.95 if p1[0] < x else b[1]-.95, b[2]+.95 if p1[1] < y else b[3]-.95, .9, n[2]-.3, n[2]+1))
        add("black", body); leads(f, b)
    elif i.startswith("SW_SPST"):
        add("grey", cbox(x, y, 5.2, 5.2, 0, 1.0, .2)); add("black", cyl(x, y, 3.0, 1.0, 1.7)); leads(f, (x-2.6, x+2.6, y-2.6, y+2.6))
    elif i.startswith("CP_Radial"):
        a, b = f["pads"][0]["at"], f["pads"][1]["at"]; d, h = (10, 13) if "D10" in i else (6.3, 11.2)
        cx, cy = (a[0]+b[0])/2, (a[1]+b[1])/2; ux, uy = (b[0]-a[0])/math.dist(a, b), (b[1]-a[1])/math.dist(a, b)
        body = cyl(cx, cy, d, 0, h).edges(">Z").chamfer(.5); top = cyl(cx, cy, d-2, h-.6, h)
        x_ = cbox(cx, cy, d-3, .7, h-.4, h+1).union(cbox(cx, cy, .7, d-3, h-.4, h+1))
        # pas zaporneho polu
        band = cbox(d/2, 0, 1.2, d*.45, 1, h-1).rotate((0,0,0),(0,0,1), math.degrees(math.atan2(uy, ux))).translate((cx, cy, 0)).intersect(cyl(cx, cy, d+.001, 0, h))
        add("grey", top.cut(x_)); add("white", band); add("black", body.cut(x_))
    elif i.startswith("Crystal"):
        a, b = f["pads"][0]["at"], f["pads"][1]["at"]
        c = cq.Workplane().slot2D(11.0, 4.7, 90).extrude(4.1).edges(">Z").fillet(.5).translate((x, (a[1]+b[1])/2, T))
        add("grey", c)
    elif i.startswith(("JST_XH", "IDC", "PinHeader")):
        col = "white" if i.startswith("JST") else "black"
        for s in model(f): add(col, s)
        px = [p["at"][0] for p in f["pads"]]; py = [p["at"][1] for p in f["pads"]]
        if "Vertical" in i:
            for p in f["pads"]: add("grey", cbox(*p["at"], 1.0, 1.0, 0, 8.5))      # piny 0,64 mm su zosilnene na 1,0 mm
        else:                                                                     # uhlove: dno a rebro pod kazdym pinom
            face, h, pad = 82.2, (5.4 if i[0] == "J" else 8.0), (2.45 if i[0] == "J" else 5.1)
            add(col, box(min(px)-pad, max(px)+pad, min(py)+(2 if i[0] == "J" else 3), face, 0, .8))
            for x_ in sorted(set(px)): add(col, box(x_-.45, x_+.45, min(py), face-1.0, 0, h))
            for p in f["pads"]: add(col, cbox(*p["at"], 1.2, 1.2, 0, 2.5))
            if i[0] == "I":                                                       # bocne okna by viseli vo vzduchu
                for x_ in (min(px)-5.1, max(px)+3.94): add(col, box(x_, x_+1.16, 73.0, 80.0, 0, 7.0))
    elif i.startswith("JST_VH"):                                                   # podorys z KiCadu, vyska VH_H
        add("white", box(x-9.87, x+1.95, y+4, y+7.2, 0, VH_H)); add("white", box(x-8.82, x+.9, y+7.2, y+13.4, 0, 1.6))
        for p in f["pads"]:                                                        # piny s rebrom az po dosku
            x_ = p["at"][0]; add("white", box(x_-.7, x_+.7, y+7, y+14.9, 0, VH_PIN+.6)); add("grey", box(x_-.7, x_+.7, y-.7, y+4.1, 0, VH_PIN+.6))
    elif i.startswith("BarrelJack"):
        ss = model(f); add("black", ss[0]); add("grey", ss[1])
        add("black", box(x-4.4, x+4.4, y-.0, y+13.4, 0, 1.2))                    # plne dno
        add("grey", box(x-.4, x+.4, y+2.0, y+13.2, 1.0, 6.0))                    # rebro pod kolikom
print("SMD+THT hotovo")

# --- USB-C: 8,94 x 3,2, dlzka 7,3 ---
yc = 36.5
c = cq.Workplane("YZ").center(yc, 1.6).rect(8.94, 3.2).extrude(7.3).edges("|X").fillet(1.35)
c = c.union(cq.Workplane("YZ").center(yc, .5).rect(7.0, 1.0).extrude(7.3))
i_ = cq.Workplane("YZ").center(yc, 1.6).rect(7.8, 2.1).extrude(6).edges("|X").fillet(.9).translate((1.3+.01, 0, 0))
add("grey", c.cut(i_).translate((92.75, 0, T))); add("black", cq.Workplane("YZ").center(yc, 1.25).rect(6.4, 1.5).extrude(5.4).translate((93.8, 0, T)))
add("black", box(93.8, 99.2, yc-.4, yc+.4, 1.9, 2.75))                         # rebro pod stropom
for p in FP["J2"]["pads"]:
    if p["n"] == "S1": add("grey", cbox(p["at"][0], p["at"][1], 1.4, .9, 0, 1.4))
# --- ESP32-WROOM-32E 18 x 25,5 x 3,1 ---
ex0, ex1, ey0, ey1 = 73.5, 91.5, 54.24, 79.74      # kresleny antenou dozadu, potom otoceny o -90 st. (antena vpravo)
RY = 74.44-ey0; RX = 61.75+ex0; n0 = {c: len(C[c]) for c in C}
add("green", box(ex0, ex1, ey0, ey1, 0, .9)); can = box(ex0+1.1, ex1-1.1, ey0+1.1, ey0+18.7, .9, 3.1, .25)
add("grey", can.cut(cyl(ex0+3, ey0+16.6, 1.2, 2.8, 4)))
for p in FP["U3"]["pads"]:
    (x, y), (w, d) = (RX-p["at"][1], p["at"][0]-RY), p["size"]
    if x < ex0+1: add("grey", box(ex0, ex0+1.0, y-.4, y+.4, .9, 1.1))
    elif x > ex1-1: add("grey", box(ex1-1.0, ex1, y-.4, y+.4, .9, 1.1))
    elif y < ey0+1: add("grey", box(x-.4, x+.4, ey0, ey0+1.0, .9, 1.1))
z = ey1-1.0; ax = [ex0+1.5+k*1.9 for k in range(8)]                             # meander anteny
for k, a in enumerate(ax): add("white", box(a, a+.6, z-4.2, z, .9, 1.15))
for k in range(7): add("white", box(ax[k], ax[k+1]+.6, *((z-.6, z) if k % 2 else (z-4.2, z-3.6)), .9, 1.15))
for c in C: C[c][n0.get(c, 0):] = [m.rotate((0, 0, -90)).translate((RY, RX, 0)) for m in C[c][n0.get(c, 0):]]
# --- TMC2209 v paticiach, vysky ODHAD: patica 8,5 + kolik 2,5 + chladic do 20 mm ---
mx0, mx1, my0, my1 = 48.73, 63.97, 46.95, 67.27
for px in (50.0, 62.7): add("black", cbox(px, 57.11, 2.54, 20.32, 0, 11.0))
add("green", box(mx0, mx1, my0, my1, 11.0, 12.6))
for p in FP["U6"]["pads"]: add("grey", cyl(*p["at"], 1.3, 12.6, 13.2))
add("black", cbox(56.35, 57.6, 9, 9, 12.6, 14.6))
for k in range(5): add("black", cbox(56.35-4+k*2, 57.6, 1.0, 9, 14.6, 20.0))
add("grey", cyl(56.35, 49.3, 2.6, 12.6, 13.6).cut(cbox(56.35, 49.3, 2.0, .6, 13.2, 14)))
# --- XL6009 modul 49 x 23,3, vysky ODHAD ---
qx0, qx1, qy0, qy1 = 8.5, 57.5, 5.85, 29.15
add("black", box(qx0, qx1, qy0, qy1, 0, 1.5)); add("green", box(qx0, qx1, qy0, qy1, 1.5, 3.1))
for p in FP["U1"]["pads"]: add("grey", cyl(*p["at"], 2.6, 3.1, 3.9))
for cx in (17.5, 48.0): add("grey", cyl(cx, 17.5, 8, 3.1, 13.6).edges(">Z").chamfer(.5)); add("black", cbox(cx, 17.5, 8.6, 8.6, 3.1, 4.3))
for cy in (12.0, 23.2):                                                             # dve cievky = buck-boost
    add("black", cbox(39.0, cy, 8.5, 8.5, 3.1, 8.0, .8))
add("black", cbox(28.5, 16.2, 10, 9, 3.1, 7.5, .3)); add("grey", cbox(28.5, 21.9, 10, 2.4, 3.1, 4.4))
for k in range(5): add("grey", cbox(28.5-3.4+k*1.7, 10.2, .9, 3.2, 3.1, 3.9))
add("black", cbox(29.5, 26.2, 9.5, 4.4, 3.1, 13.1)); add("grey", cyl(33, 26.2, 2.4, 13.1, 14.1).cut(cbox(33, 26.2, 2, .6, 13.7, 15)))
print("moduly hotovo")

# --- potlac: vacsie pismo, aby sa dalo vytlacit 0,4 mm tryskou ---
def label(t, x, y, h=2.2, rot=0, z=0):
    add("white", cq.Workplane().text(t, h/.72, .4, kind="bold", font="DejaVu Sans").rotate((0,0,0),(0,0,1), rot).translate((x, y, T+z)))
LAB = [("REV G", 24, 2.6, 2.4, 0), ("IN", 7.2, 74, 2.2, 90), ("12V G 5V", 25.9, 64.6, 1.8, 0), ("DN", 38.5, 68.4, 1.9, 0), ("UP", 50.2, 69.0, 1.5, 0),
       ("USB-C", 95.4, 29.8, 1.8, 0), ("MOTOR", 66.5, 38.0, 1.8, 0), ("GPIO", 86.8, 4.0, 1.8, 0)]
for l in LAB: label(*l)

# --- zjednotenie: ziadne prieniky medzi farbami ---
U = lambda l: m3.Manifold.batch_boolean(l, m3.OpType.Add)
part = {c: U(C[c]) for c in C}
# konektory za hranou dosky: spodok skoseny 45 st., inak by visel vo vzduchu
edge = max(p[1] for p in D["outline"])
wedge = man(cq.Workplane("YZ").polyline([(edge, T-.01), (edge+5, T-.01), (edge+5, T+5)]).close().extrude(100).val())
for c in ("black", "grey", "white"): part[c] -= wedge
part["white"] -= part["grey"]; part["black"] = part["black"] - part["grey"] - part["white"]
rest = part["black"] + part["grey"] + part["white"]; part["green"] -= rest
os.makedirs(OUT, exist_ok=True)
def save(m, n):
    g = m.to_mesh(); t = trimesh.Trimesh(np.array(g.vert_properties)[:, :3], np.array(g.tri_verts)); t.export(os.path.join(OUT, n))
    print(n, t.is_watertight, len(t.faces), t.bounds.round(2).tolist(), f"{t.volume/1000:.1f} cm3")
for c, m in part.items(): save(m, f"pcb_{c}.stl")
al = U([m for m in part.values()]); print("samostatnych telies v celku:", len(al.decompose()), [round(x.volume(), 3) for x in al.decompose()][1:6])
save(al, "pcb_replika.stl")
# --- hola doska: skusobne osadenie skutocnych suciastok ---
C.clear(); add("b", board(True))
for t, x, y, h, r in LAB + [("U1", 33, 17.5, 4, 0), ("U3 ESP32", 82.5, 62, 2.2, 0), ("U6", 56.3, 57, 3, 0)]:
    n0 = len(C["b"]); label(t, x, y, h, r); C["b"].append(C["white"].pop()) if C["white"] else None
    C["b"] += C.pop("white", [])
hm = [man(cq.Workplane("XY", origin=(*h["at"], T)).circle(max(h["drill"])/2+.5).extrude(1).val()) for h in D["holes"]]
b0 = C["b"][0]; tx = U(C["b"][1:]) - U(hm)
save(b0 + tx, "pcb_diery.stl")
