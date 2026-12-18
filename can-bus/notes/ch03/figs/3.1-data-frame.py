# 產生 3.1-data-frame.svg：python3 3.1-data-frame.py 3.1-data-frame.svg
# 轉 PNG：inkscape 3.1-data-frame.svg --export-type=png --export-filename=3.1-data-frame.png --export-dpi=110
import sys
F = [  # name, bits label, width, color
 ("SOF","1",36,"#E5E7EB"),("Identifier","11 bits",150,"#FEF3C7"),("RTR","1",36,"#FDE68A"),
 ("IDE","1",36,"#DCFCE7"),("r0","1",36,"#BBF7D0"),("DLC","4 bits",80,"#D6C4A8"),
 ("DATA","0–8 Bytes",210,"#DBEAFE"),("CRC","15 bits",100,"#EDE3C8"),("DEL","1",36,"#E7D9B0"),
 ("ACK","1",36,"#FECACA"),("DEL","1",36,"#FCA5A5"),("EOF","7 bits",90,"#F3F4F6"),("ITM","3 bits",60,"#FFFFFF")]
G = [("仲裁 Arbitration",1,2),("控制 Control",3,5),("資料 Data",6,6),("檢查 Check",7,8),("ACK",9,10)]
X0, Y0, H = 20, 70, 46
xs=[X0]
for f in F: xs.append(xs[-1]+f[2])
W = xs[-1]+20; frame_end = xs[11]  # Data Frame arrow ends at EOF end
o=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="330" font-family="Noto Sans CJK TC, sans-serif">',
 '<rect width="100%" height="100%" fill="white"/>',
 '<defs><marker id="a" markerWidth="10" markerHeight="10" refX="9" refY="5" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="#111"/></marker></defs>',
 f'<text x="{W/2}" y="22" font-size="14" text-anchor="middle" fill="#334155">CAN 2.0A 標準資料框（對應原書 Figure 3.1／3.2，p.38–43）</text>',
 f'<line x1="{X0+4}" y1="45" x2="{frame_end-4}" y2="45" stroke="#111" stroke-width="3" marker-start="url(#a)" marker-end="url(#a)"/>',
 f'<rect x="{(X0+frame_end)/2-75}" y="33" width="150" height="24" fill="white"/>',
 f'<text x="{(X0+frame_end)/2}" y="51" font-size="18" font-weight="bold" text-anchor="middle">Data Frame</text>']
for i,(n,b,w,c) in enumerate(F):
    x=xs[i]; cx=x+w/2
    o.append(f'<rect x="{x}" y="{Y0}" width="{w}" height="{H}" fill="{c}" stroke="#333"/>')
    if w<=40:
        o.append(f'<text x="{cx}" y="{Y0+H/2}" font-size="13" font-weight="bold" text-anchor="middle" dominant-baseline="middle" transform="rotate(-90 {cx} {Y0+H/2})">{n}</text>')
    else:
        o.append(f'<text x="{cx}" y="{Y0+H/2+5}" font-size="14" font-weight="bold" text-anchor="middle">{n}</text>')
    o.append(f'<line x1="{x}" y1="{Y0+H}" x2="{x}" y2="{Y0+H+40}" stroke="#555" stroke-dasharray="3,3"/>')
    o.append(f'<text x="{cx}" y="{Y0+H+28}" font-size="13" text-anchor="middle">{b}</text>')
o.append(f'<line x1="{xs[-1]}" y1="{Y0+H}" x2="{xs[-1]}" y2="{Y0+H+40}" stroke="#555" stroke-dasharray="3,3"/>')
by=Y0+H+52
for n,a,b in G:
    x1,x2=xs[a]+3,xs[b+1]-3; m=(x1+x2)/2
    o.append(f'<path d="M{x1},{by} q0,10 10,10 L{m-6},{by+10} q6,0 6,10 q0,-10 6,-10 L{x2-10},{by+10} q10,0 10,-10" fill="none" stroke="#111" stroke-width="1.5"/>')
    o.append(f'<text x="{m}" y="{by+40}" font-size="14" font-weight="bold" text-anchor="middle">{n}</text>')
ty=by+70
o.append(f'<rect x="{X0}" y="{ty}" width="560" height="50" fill="#F8FAFC" stroke="#334155"/>')
o.append(f'<text x="{X0+10}" y="{ty+20}" font-size="13"><tspan font-weight="bold">位準</tspan>：SOF、資料框的 RTR 是顯性 0；CRC DEL、ACK DEL、EOF、ITM 是隱性 1</text>')
o.append(f'<text x="{X0+10}" y="{ty+40}" font-size="13">ACK slot：發送端送 1，收對的節點把它拉成 0</text>')
o.append(f'<rect x="{X0+580}" y="{ty}" width="{xs[-1]-X0-580}" height="50" fill="#DCFCE7" stroke="#334155"/>')
o.append(f'<text x="{X0+590}" y="{ty+20}" font-size="13"><tspan font-weight="bold">總長</tspan>（連送時，不含 bit stuffing）</text>')
o.append(f'<text x="{X0+590}" y="{ty+40}" font-size="13">無資料 47 bit；8 bytes＝47＋64＝111 bit</text>')
o.append('</svg>')
open(sys.argv[1],"w").write("\n".join(o))
