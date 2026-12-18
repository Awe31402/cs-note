# 產生 3.5-extended.svg：python3 3.5-extended.py 3.5-extended.svg
# 轉 PNG：inkscape 3.5-extended.svg --export-type=png --export-filename=3.5-extended.png --export-dpi=110
import sys
C = dict(SOF="#E5E7EB", ID="#FEF3C7", RTR="#FDE68A", SRR="#FCD34D", IDE="#DCFCE7", r="#BBF7D0",
         DLC="#D6C4A8", DATA="#DBEAFE", CRC="#EDE3C8", CDEL="#E7D9B0", ACK="#FECACA", ADEL="#FCA5A5",
         EOF="#F3F4F6", ITM="#FFFFFF")
TAIL = [("DLC","4 bits",80,C["DLC"]),("DATA","0–8 Bytes",180,C["DATA"]),("CRC","15 bits",100,C["CRC"]),
        ("DEL","1",36,C["CDEL"]),("ACK","1",36,C["ACK"]),("DEL","1",36,C["ADEL"]),
        ("EOF","7 bits",80,C["EOF"]),("ITM","3 bits",60,C["ITM"])]
STD = [("SOF","1",36,C["SOF"]),("ID10–0","11 bits",150,C["ID"]),("RTR","1",36,C["RTR"]),
       ("IDE","1",36,C["IDE"]),("r0","1",36,C["r"])] + TAIL
EXT = [("SOF","1",36,C["SOF"]),("ID28–18","11 bits",150,C["ID"]),("SRR","1",36,C["SRR"]),
       ("IDE","1",36,C["IDE"]),("ID17–0","18 bits",200,C["ID"]),("RTR","1",36,C["RTR"]),
       ("r1","1",36,C["r"]),("r0","1",36,C["r"])] + TAIL
# (名稱, 第一格, 最後一格)
GSTD = [("仲裁 Arbitration（12 bit）",1,2),("控制 Control",3,5),("資料 Data",6,6),("檢查 Check",7,8),("ACK",9,10)]
GEXT = [("仲裁 Arbitration（32 bit）",1,5),("控制 Control",6,8),("資料 Data",9,9),("檢查 Check",10,11),("ACK",12,13)]
X0, H = 20, 46
out = []
def row(fields, groups, y, title, sub, bits):
    xs = [X0]
    for f in fields: xs.append(xs[-1] + f[2])
    out.append(f'<text x="{X0}" y="{y-12}" font-size="16" font-weight="bold">{title}</text>')
    out.append(f'<text x="{X0+300}" y="{y-12}" font-size="13" fill="#475569">{sub}</text>')
    for i, (n, b, w, c) in enumerate(fields):
        x = xs[i]; cx = x + w/2; cy = y + H/2
        out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{H}" fill="{c}" stroke="#333"/>')
        if w <= 40:
            out.append(f'<text x="{cx}" y="{cy}" font-size="13" font-weight="bold" text-anchor="middle" dominant-baseline="middle" transform="rotate(-90 {cx} {cy})">{n}</text>')
        else:
            out.append(f'<text x="{cx}" y="{cy+5}" font-size="14" font-weight="bold" text-anchor="middle">{n}</text>')
        out.append(f'<line x1="{x}" y1="{y+H}" x2="{x}" y2="{y+H+40}" stroke="#555" stroke-dasharray="3,3"/>')
        out.append(f'<text x="{cx}" y="{y+H+28}" font-size="13" text-anchor="middle">{b}</text>')
    out.append(f'<line x1="{xs[-1]}" y1="{y+H}" x2="{xs[-1]}" y2="{y+H+40}" stroke="#555" stroke-dasharray="3,3"/>')
    by = y + H + 50
    for n, a, b in groups:
        x1, x2 = xs[a] + 3, xs[b+1] - 3; m = (x1 + x2) / 2
        out.append(f'<path d="M{x1},{by} q0,10 10,10 L{m-6},{by+10} q6,0 6,10 q0,-10 6,-10 L{x2-10},{by+10} q10,0 10,-10" fill="none" stroke="#111" stroke-width="1.5"/>')
        out.append(f'<text x="{m}" y="{by+40}" font-size="14" font-weight="bold" text-anchor="middle">{n}</text>')
    return xs
W = X0 + sum(f[2] for f in EXT) + 20
Y1, Y2 = 80, 330
xs1 = row(STD, GSTD, Y1, "CAN 2.0A 標準框", "IDE＝0（顯性），ID 11 bit", None)
xs2 = row(EXT, GEXT, Y2, "CAN 2.0B 延伸框", "SRR、IDE 都是 1（隱性），ID 11＋18＝29 bit", None)
# 第 12 位：兩列對齊，框起來
x12 = xs1[2]
for yy in (Y1, Y2):
    out.append(f'<rect x="{x12-3}" y="{yy-3}" width="42" height="{H+6}" fill="none" stroke="#DC2626" stroke-width="2.5" stroke-dasharray="6,3"/>')
    out.append(f'<text x="{x12+18}" y="{yy-8}" font-size="12" fill="#DC2626" font-weight="bold" text-anchor="middle">第 12 位</text>')
ry = Y2 - 62
out.append(f'<text x="{W-20}" y="{ry}" font-size="13" fill="#DC2626" font-weight="bold" text-anchor="end">前 11 位 ID 一樣時，比到第 12 位：標準框 RTR＝0（資料框）、延伸框 SRR＝1</text>')
out.append(f'<text x="{W-20}" y="{ry+20}" font-size="13" fill="#DC2626" font-weight="bold" text-anchor="end">→ 0 蓋過 1，延伸框退出，標準框贏</text>')
ty = Y2 + H + 115
out.append(f'<rect x="{X0}" y="{ty}" width="{W-2*X0}" height="50" fill="#F8FAFC" stroke="#334155"/>')
out.append(f'<text x="{X0+10}" y="{ty+20}" font-size="13"><tspan font-weight="bold">其餘欄位</tspan>：DLC 以後兩種框一樣（p.47）。延伸框的 r1、r0 是保留位；書沒畫出，依 CAN 2.0B 規格補上。</text>')
out.append(f'<text x="{X0+10}" y="{ty+40}" font-size="13"><tspan font-weight="bold">代價</tspan>：框變長 → 延遲變長、頻寬多約 20%、錯誤偵測變差（p.47）</text>')
H_ALL = ty + 70
svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H_ALL}" font-family="Noto Sans CJK TC, sans-serif">',
       '<rect width="100%" height="100%" fill="white"/>',
       f'<text x="{W/2}" y="24" font-size="14" text-anchor="middle" fill="#334155">標準框 vs 延伸框（對應原書 Figure 3.10／3.11，p.47）</text>'] + out + ['</svg>']
open(sys.argv[1], "w").write("\n".join(svg))
