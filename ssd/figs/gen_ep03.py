#!/usr/bin/env python3
"""產生第 03 集的示意圖。用法：python3 gen_ep03.py"""
from figlib import *
def bar(f, x, y, w, txt, c, h=30, size=12): f.box(x, y, w, h, txt, C[c], size)

f = Fig("ep03-latency-breakdown", 940, 330, "一筆 16 KiB 的讀寫，時間花在哪裡（單位：µs，TLC）")
k = 1.05
f.t(30, 80, "讀取：136 µs", 15, BLUE, "start", bold=1)
bar(f, 30, 92, 100*k*3, "tR 感測 100", "ftl", 40, 14); bar(f, 30+100*k*3, 92, 16*k*3, "tDMA 16", "dram", 40, 11); bar(f, 30+116*k*3, 92, 20*k*3, "ECC 20", "ok", 40, 12)
f.t(480, 117, "→ 16 KiB / 136 µs ≈ 120 MB/s", 14, a="start"); f.t(480, 138, "（讀取列放大 3 倍畫）", 12, GRAY, "start")
f.t(30, 175, "寫入：736 µs", 15, RED, "start", bold=1)
bar(f, 30, 187, 20*k, "", "ok", 40); bar(f, 30+20*k, 187, 16*k, "", "dram", 40); bar(f, 30+36*k, 187, 700*k, "tPROG 寫入 700", "bad", 40, 14)
f.t(30, 247, "ECC 20 ＋ tDMA 16", 12, GRAY, "start"); f.t(400, 247, "→ 16 KiB / 736 µs ≈ 22 MB/s", 14, a="start")
f.box(30, 270, 880, 44, "可是整顆 SSD 有 3,500／3,000 MB/s。差距靠：寫入緩衝、進階指令、多通道平行", C["g"], 14)
f.save()

f = Fig("ep03-cache-read", 940, 400, "CACHE READ：把傳輸也疊起來")
def lane(y, seq):
    for x, w, t, c in seq: bar(f, x, y, w, t, c, 32, 13)
f.t(30, 72, "一般 PAGE READ：只有 ECC 能跟下一次感測重疊", 15, RED, "start", bold=1)
f.t(35, 106, "A", 14, bold=1); lane(85, [(60, 300, "tR（A）", "ftl"), (360, 90, "tDMA", "dram"), (450, 90, "tECC", "ok")])
f.t(35, 146, "B", 14, bold=1); lane(125, [(450, 300, "tR（B）", "ftl"), (750, 90, "tDMA", "dram"), (840, 80, "tECC", "ok")])
f.l(450, 82, 450, 162, GRAY, 1.2, dash="4 3")
f.t(30, 202, "CACHE READ：傳輸 A 的時候，就開始感測 B", 15, GREEN, "start", bold=1)
f.t(35, 236, "A", 14, bold=1); lane(215, [(60, 300, "tR（A）", "ftl"), (360, 90, "tDMA", "dram"), (450, 90, "tECC", "ok")])
f.t(35, 276, "B", 14, bold=1); lane(255, [(360, 300, "tR（B）", "ftl"), (660, 90, "tDMA", "dram"), (750, 90, "tECC", "ok")])
f.l(360, 212, 360, 292, GRAY, 1.2, dash="4 3"); f.l(918, 300, 842, 300, GREEN, 2, 1); f.t(880, 318, "省一個 tDMA", 12, GREEN)
f.box(30, 335, 880, 48, "代價：晶片裡要多一個 page buffer。一個放 A 等著傳出去，另一個收 B。", C["g"], 14)
f.save()

f = Fig("ep03-program-suspend", 940, 310, "寫入暫停：讓讀取插隊")
f.t(30, 72, "不暫停：讀取要等寫完", 15, RED, "start", bold=1)
bar(f, 60, 85, 560, "寫入 P（700 µs）", "bad", 36, 14); bar(f, 620, 85, 80, "讀 R", "ftl", 36, 13)
f.l(140, 140, 140, 124, BLUE, 2, 1); f.t(140, 155, "第 100 µs：讀取到了", 12, BLUE); f.t(715, 100, "寫入：700 µs", 13, a="start"); f.t(715, 120, "讀取：約 700 µs", 13, RED, "start")
f.t(30, 190, "暫停：先讀，再回來寫", 15, GREEN, "start", bold=1)
bar(f, 60, 203, 80, "P", "bad", 36, 14); bar(f, 140, 203, 80, "讀 R", "ftl", 36, 13); bar(f, 220, 203, 480, "繼續寫 P（600 µs）", "bad", 36, 14)
f.t(715, 218, "寫入：約 800 µs", 13, a="start"); f.t(715, 238, "讀取：約 100 µs", 13, GREEN, "start", bold=1)
f.t(470, 285, "代價：多一個 page buffer、排程變複雜（寫入可能一直被插隊）、傷耐用度", 13, GRAY)
f.save()

f = Fig("ep03-gc-walkthrough", 940, 600, "投影片的例子：異地更新 → 空白頁用完 → GC")
def st(x, title, blocks):
    f.t(x+140, 66, title, 14, BLUE, bold=1)
    for b, cells in enumerate(blocks):
        f.t(x-4, 102+b*46, f"B{b}", 13, a="end")
        for p, c in enumerate(cells):
            col = "free" if c == "" else "bad" if c.startswith("x") else "ok"
            f.box(x+4+p*68, 82+b*46, 62, 32, c.lstrip("x") or "空", C[col], 13); f.t(x+10+p*68, 93+b*46, str(b*4+p), 8, GRAY, "start")
full = [list("ABCD"), list("EFGH"), list("IJKL")]
st(40, "① 寫完 A～M", full+[["M", "", "", ""], [""]*4])
st(350, "② 一直更新 LPA 0（A → A′）", [["xA", "B", "C", "D"]]+full[1:]+[["M", "xA′", "xA′", "xA′"], ["A′", "", "", ""]])
st(660, "③ GC：搬走 M，擦掉 B3", [["xA", "B", "C", "D"]]+full[1:]+[[""]*4, ["A′", "M", "", ""]])
f.t(470, 335, "綠＝有效　紅＝無效　白＝空白　左上小字＝PPA", 13, GRAY)
f.r(40, 355, 410, 225, C["dram"]); f.t(245, 380, "兩張表怎麼變", 15, bold=1)
f.t(60, 410, "L2P 表\n　LPA 0：0 → 13 → 14 → 15 → 16\n　LPA 15（資料 M）：12 → 17\n狀態表（V 有效、I 無效、F 空白）\n　B3：VIII → IIII → FFFF\n　B4：VFFF → VVFF", 14, a="start")
f.r(480, 355, 430, 225, C["g"]); f.t(695, 380, "GC 的步驟", 15, bold=1)
f.t(500, 410, "1. 挑無效頁最多的：B3（3 頁無效）\n2. 讀 PPA 12，拿到 M\n3. 從 OOB 看到 M 屬於 LPA 15\n4. 寫到 PPA 17，更新兩張表\n5. 等到要用 B3 時才擦（lazy erase）", 14, a="start")
f.save()
