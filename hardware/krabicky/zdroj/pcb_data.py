#!/usr/bin/env python3
"""Vytiahne z KiCad dosky polohy, plosky, diery a obrys do JSON (spustat pythonom, ktory ma pcbnew).
Suradnice: lavy predny roh dosky = 0,0; x doprava, y dozadu (ku konektorom)."""
import json, sys, pcbnew
src, dst = sys.argv[1:3]
b = pcbnew.LoadBoard(src); mm = pcbnew.ToMM
P = lambda v: [round(mm(v.x) - 50, 3), round(130 - mm(v.y), 3)]
out = {"fp": [], "holes": [], "text": []}
for f in b.GetFootprints():
    pads = []
    for p in f.Pads():
        s = p.GetSize(); a = p.GetOrientationDegrees() % 180
        w, h = mm(s.x), mm(s.y)
        if abs(a - 90) < 1: w, h = h, w
        d = p.GetDrillSize(); dw, dh = mm(d.x), mm(d.y)
        if abs(a - 90) < 1: dw, dh = dh, dw
        pads.append({"n": p.GetNumber(), "at": P(p.GetPosition()), "size": [w, h], "drill": [dw, dh]})
        if dw > 0: out["holes"].append({"ref": f.GetReference(), "at": P(p.GetPosition()), "drill": [dw, dh]})
    out["fp"].append({"ref": f.GetReference(), "val": f.GetValue(), "id": f.GetFPIDAsString().split(":")[1],
                      "at": P(f.GetPosition()), "rot": f.GetOrientationDegrees(), "pads": pads,
                      "models": [[m.m_Filename.split("}/")[-1], [m.m_Offset.x, m.m_Offset.y, m.m_Offset.z],
                                  [m.m_Rotation.x, m.m_Rotation.y, m.m_Rotation.z]] for m in f.Models()]})
for d in b.GetDrawings():
    if d.GetClass() == "PCB_TEXT" and "Silk" in d.GetLayerName(): out["text"].append([d.GetText(), P(d.GetPosition())])
poly = pcbnew.SHAPE_POLY_SET(); b.GetBoardPolygonOutlines(poly); o = poly.Outline(0)
out["outline"] = [P(o.CPoint(i)) for i in range(o.PointCount())]
json.dump(out, open(dst, "w"), ensure_ascii=False, indent=0)
