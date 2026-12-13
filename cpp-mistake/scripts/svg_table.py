#!/usr/bin/env python3
"""用 JSON 畫簡單的表格 SVG（白底、Noto Sans CJK TC），再用 inkscape 轉 PNG。
用法：python3 -I scripts/svg_table.py spec.json out.svg
spec: {"title": "...", "note": "...", "widths": [..], "header": [..], "rows": [[..],..],
       "mono_cols": [0], "row_colors": {"2": "#FDEDEC"}}"""
import json, sys
from xml.sax.saxutils import escape

spec = json.load(open(sys.argv[1], encoding='utf-8'))
W = spec['widths']; H = 40; left = 20; top = 70
width = left * 2 + sum(W)
rows = spec['rows']
height = top + H * (len(rows) + 1) + (50 if spec.get('note') else 20)
mono = set(spec.get('mono_cols', []))
rc = spec.get('row_colors', {})
o = [f'<svg xmlns="http://www.w3.org/2000/svg" xml:space="preserve" width="{width}" height="{height}" viewBox="0 0 {width} {height}" font-family="Noto Sans CJK TC" font-size="14">',
     f'<rect width="{width}" height="{height}" fill="#fff"/>',
     f'<text x="{width/2}" y="36" text-anchor="middle" font-size="18" font-weight="bold">{escape(spec["title"])}</text>']
def row(y, cells, fill, bold=False):
    x = left
    for i, (c, w) in enumerate(zip(cells, W)):
        o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{H}" fill="{fill}" stroke="#999"/>')
        ff = ' font-family="Noto Sans Mono CJK TC"' if (i in mono and not bold) else ''
        fw = ' font-weight="bold"' if bold else ''
        o.append(f'<text x="{x+10}" y="{y+26}"{ff}{fw}>{escape(c)}</text>')
        x += w
row(top, spec['header'], '#eeeeee', True)
for k, r in enumerate(rows):
    row(top + H * (k + 1), r, rc.get(str(k), '#ffffff' if k % 2 == 0 else '#f7f9fc'))
if spec.get('note'):
    o.append(f'<text x="{width/2}" y="{height-18}" text-anchor="middle" font-size="13" fill="#555">{escape(spec["note"])}</text>')
o.append('</svg>')
open(sys.argv[2], 'w', encoding='utf-8').write('\n'.join(o))
