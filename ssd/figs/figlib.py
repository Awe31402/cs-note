#!/usr/bin/env python3
"""示意圖共用函式：畫 SVG，並用 rsvg-convert 或 inkscape 轉 PNG。各集的 gen_epNN.py 會 import 它。"""
import os, subprocess
from html import escape
D = os.path.dirname(os.path.abspath(__file__))
INK, GRAY, RED, BLUE, GREEN = "#222", "#777", "#c0392b", "#2563a8", "#2e7d4f"
C = dict(hil="#d5f0ea", ftl="#dcebfa", fc="#e4e4f7", dram="#fdebc0", nand="#f4d9f5", ok="#dff2df", bad="#f8d4d0", free="#fff", g="#f3f3f3")

class Fig:
    def __init__(s, name, w, h, title):
        s.name, s.w, s.h, s.b = name, w, h, []
        s.t(w/2, 30, title, 20, bold=1)
    def r(s, x, y, w, h, fill="#fff", stroke=INK, dash="", sw=1.5):
        s.b.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="6" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"' + (f' stroke-dasharray="{dash}"' if dash else "") + "/>")
    def t(s, x, y, txt, size=14, color=INK, a="middle", bold=0):
        for i, l in enumerate(txt.split("\n")):
            s.b.append(f'<text x="{x}" y="{y+i*size*1.4:.1f}" font-size="{size}" fill="{color}" text-anchor="{a}" font-weight="{"bold" if bold else "normal"}">{escape(l)}</text>')
    def box(s, x, y, w, h, txt, fill="#fff", size=14, bold=0, **k):
        s.r(x, y, w, h, fill, **k)
        n = txt.count("\n") + 1
        s.t(x+w/2, y+h/2-(n-1)*size*.7+size*.35, txt, size, bold=bold)
    def l(s, x1, y1, x2, y2, color=INK, sw=1.8, arrow=0, dash=""):
        m = f' marker-end="url(#a{color[1:]})"' if arrow else ""
        s.b.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{color}" stroke-width="{sw}"{m}' + (f' stroke-dasharray="{dash}"' if dash else "") + "/>")
    def p(s, d, color=INK, sw=2, fill="none", arrow=0):
        m = f' marker-end="url(#a{color[1:]})"' if arrow else ""
        s.b.append(f'<path d="{d}" stroke="{color}" stroke-width="{sw}" fill="{fill}"{m}/>')
    def save(s):
        defs = "".join(f'<marker id="a{c[1:]}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto"><path d="M0 0L10 5L0 10z" fill="{c}"/></marker>' for c in (INK, GRAY, RED, BLUE, GREEN))
        f = os.path.join(D, s.name)
        with open(f + ".svg", "w", encoding="utf-8") as o:
            o.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{s.w}" height="{s.h}" viewBox="0 0 {s.w} {s.h}" font-family="Noto Sans CJK TC, sans-serif"><defs>{defs}</defs><rect width="100%" height="100%" fill="#fff"/>' + "\n".join(s.b) + "</svg>\n")
        subprocess.run(["rsvg-convert", "-z", "1.6", f + ".svg", "-o", f + ".png"] if RSVG else ["inkscape", f + ".svg", "-d", "154", "-o", f + ".png"], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
import shutil
RSVG = shutil.which("rsvg-convert")

