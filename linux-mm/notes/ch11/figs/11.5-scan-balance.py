import sys
W,H=760,470; L,R,T,B=80,250,60,70
pw,ph=W-L-R,H-T-B
def X(a): return L+a/10*pw
def Y(p): return T+(1-p)*ph
def frf(S,a,f):
    # 照 get_scan_count() 的整數算式（含 +1），但用浮點
    t=a+f; A=t+a; F=t+f; T=A+F
    ap=S*(T+1)/(A+1); fp=(200-S)*(T+1)/(F+1)
    return fp/(ap+fp)
cols={60:"#2563EB",100:"#059669",140:"#DC2626"}
o=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" font-family="Noto Sans CJK TC" font-size="13">',
   '<rect width="100%" height="100%" fill="white"/>',
   f'<text x="{W/2}" y="28" text-anchor="middle" font-size="16">11.5.4 檔案 LRU 分到的掃描比例 vs 匿名 refault（對應原書 Figure 11-15）</text>']
for i in range(0,11):
    p=i/10; y=Y(p)
    o.append(f'<line x1="{L}" y1="{y}" x2="{L+pw}" y2="{y}" stroke="#E5E7EB"/>')
    o.append(f'<text x="{L-8}" y="{y+4}" text-anchor="end">{i*10}%</text>')
for a in range(0,11):
    o.append(f'<text x="{X(a)}" y="{T+ph+20}" text-anchor="middle">{a}</text>')
o.append(f'<line x1="{L}" y1="{T}" x2="{L}" y2="{T+ph}" stroke="#334155"/>')
o.append(f'<line x1="{L}" y1="{T+ph}" x2="{L+pw}" y2="{T+ph}" stroke="#334155"/>')
o.append(f'<text x="{L+pw/2}" y="{H-20}" text-anchor="middle">匿名 refault 成本 a（file 成本 f 固定；照 get_scan_count() 含 +1 的算式）</text>')
o.append(f'<text x="22" y="{T+ph/2}" text-anchor="middle" transform="rotate(-90 22 {T+ph/2})">檔案 LRU 掃描比例 Fr_f</text>')
ly=T+10
for S in (60,100,140):
    for f,dash in ((0,""),(5,' stroke-dasharray="6 4"')):
        pts=" ".join(f"{X(a/10):.1f},{Y(frf(S,a/10,f)):.1f}" for a in range(0,101))
        o.append(f'<polyline points="{pts}" fill="none" stroke="{cols[S]}" stroke-width="2.2"{dash}/>')
        o.append(f'<line x1="{L+pw+15}" y1="{ly}" x2="{L+pw+45}" y2="{ly}" stroke="{cols[S]}" stroke-width="2.2"{dash}/>')
        o.append(f'<text x="{L+pw+52}" y="{ly+4}">swappiness={S}, f={f}</text>')
        ly+=24
    lim=(200-S)/(200-S/2)
    o.append(f'<line x1="{L}" y1="{Y(lim)}" x2="{L+pw}" y2="{Y(lim)}" stroke="{cols[S]}" stroke-width="1" stroke-dasharray="2 3"/>')
ly+=10
for t in ["點線：極限 (200−S)/(200−S/2)","S=100 時上限正好 2/3","→ 任一邊至少分到 1/3 壓力"]:
    o.append(f'<text x="{L+pw+15}" y="{ly}" fill="#475569">{t}</text>'); ly+=20
o.append('</svg>')
open(sys.argv[1],"w").write("\n".join(o))
