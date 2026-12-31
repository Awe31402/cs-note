#!/usr/bin/env python3
"""產生第 04 集的示意圖。用法：python3 gen_ep04.py"""
from figlib import *
f = Fig("ep04-osp-isp-ifp", 940, 470, "在哪裡算？三種做法和它們的瓶頸")
cols = [("主機 CPU／GPU", 40), ("主記憶體", 235), ("SSD 控制器", 430), ("NAND 晶片", 625)]
for t, x in cols: f.t(x+75, 68, t, 14, bold=1)
for a, b, s in [(190, 235, "數十～數百 GB/s"), (385, 430, "約 8 GB/s"), (580, 625, "約 9.6 GB/s")]: f.t((a+b)/2, 90, s, 11, GRAY)
R = [("OSP 在 SSD 外面算", 0, 1, "資料全搬出去\n→ 卡在對外頻寬"), ("ISP 在控制器算", 2, 2, "只送結果給主機\n→ 卡在內部通道"), ("IFP 在 flash 晶片算", 3, 3, "只送結果出晶片\n→ 卡在一頁一頁感測")]
for i, (n, at, bad, note) in enumerate(R):
    y = 125+i*90; f.t(40, y-8, n, 13, BLUE, "start", bold=1)
    for j, (_, x) in enumerate(cols): f.box(x, y, 150, 40, "★ 運算" if j == at else "", C["ok"] if j == at else C["g"], 14, bold=1)
    for j in range(3):
        big = j >= at; f.l(cols[j+1][1]-2, y+20, cols[j][1]+153, y+20, RED if big else GREEN, 7 if big else 2, 0)
    f.t(792, y+16, note, 13, RED, "start")
f.t(40, 390, "粗紅線＝搬全部運算元　細綠線＝只搬結果", 13, GRAY, "start")
f.box(40, 405, 860, 46, "Flash-Cosmos 也是 IFP，但一次感測就讀完全部運算元，把最後那個瓶頸也拿掉", C["hil"], 14)
f.save()

def cellv(f, x, y, v):
    f.r(x-20, y-14, 40, 28, C["ftl"] if v else C["bad"]); f.t(x, y+5, str(v), 15, bold=1)
f = Fig("ep04-multi-wordline-sensing", 940, 440, "多條 WL 一次感測（MWS）：串聯＝AND，並聯＝OR")
f.t(230, 68, "同一個 block 裡（intra-block）：AND", 15, BLUE, bold=1)
A, B = [0, 0, 1, 1], [0, 1, 0, 1]
for i in range(4):
    x = 120+i*80; f.l(x, 85, x, 285, GRAY, 2); cellv(f, x, 120, A[i]); cellv(f, x, 170, B[i]); f.box(x-20, 206, 40, 28, "通", "#fff", 12)
    f.t(x, 312, str(A[i] & B[i]), 20, GREEN, bold=1)
for y, t in [(125, "WL1：A"), (175, "WL2：B"), (225, "其他 WL")]: f.t(90, y, t, 12, a="end")
f.t(90, 312, "結果", 13, a="end", bold=1); f.t(230, 345, "串在一起，全部導通才有電流\n→ 全部是 1 才讀到 1", 13, GRAY)
f.l(470, 60, 470, 375, "#777", 1, dash="4 4")
f.t(705, 68, "不同 block（inter-block）：OR", 15, RED, bold=1)
for i in range(4):
    x = 600+i*80; f.l(x-28, 90, x-28, 285, GRAY, 2)
    for y, v in ((130, A[i]), (215, B[i])): f.p(f"M{x-28} {y-26} L{x} {y-26} L{x} {y+26}", GRAY); f.l(x, y+26, x, y+34, GRAY, 2, 1); cellv(f, x, y, v)
    f.t(x-10, 312, str(A[i] | B[i]), 20, GREEN, bold=1)
f.t(560, 135, "Blk1：A", 12, a="end"); f.t(560, 220, "Blk2：B", 12, a="end"); f.t(560, 312, "結果", 13, a="end", bold=1)
f.t(705, 345, "掛在同一條 bitline，有一條通就有電流\n→ 有一個 1 就讀到 1", 13, GRAY)
f.box(40, 385, 860, 42, "1＝擦除狀態，導通（電阻）　0＝寫入狀態，不通（斷路）", C["g"], 14)
f.save()

f = Fig("ep04-command-example", 940, 480, "例子：{A1 + (B1·B2·B3·B4)}·(C1+C3)·(D2+D4) 只要感測兩次")
for i, (n, hot1, hot2) in enumerate([("Blk1：A", [], [1]), ("Blk2：B", [], [1, 2, 3, 4]), ("Blk3：存 C 的反相", [1, 3], []), ("Blk4：存 D 的反相", [2, 4], [])]):
    x = 60+i*215; f.t(x+80, 72, n, 13, bold=1)
    for w in range(1, 5):
        c = C["dram"] if w in hot1 else C["ok"] if w in hot2 else "#fff"; f.box(x, 82+(w-1)*30, 160, 26, f"WL{w}", c, 12)
f.box(40, 220, 420, 150, "① 黃色的 WL 一次感測，開反向讀取\nMWS  ISCM=1111\nBlk3 的 WL1、3 ＋ Blk4 的 WL2、4\n\nNOT( C1′·C3′ + D2′·D4′ ) = (C1+C3)·(D2+D4)", C["dram"], 14)
f.box(480, 220, 420, 150, "② 綠色的 WL 一次感測，不反向\nMWS  ISCM=0001（不重設 latch）\nBlk1 的 WL1 ＋ Blk2 的 WL1～4\n\nA1 + (B1·B2·B3·B4)，再跟 ① 的結果 AND", C["ok"], 14)
f.l(461, 295, 478, 295, arrow=1)
f.box(40, 390, 860, 72, "同一個 block 內是 AND，跨 block 是 OR。① 為什麼存反相？把 OR 變成 AND，比較省電（′ 表示反相）。\nlatch 不重設，第二次的結果就會自動跟第一次 AND 起來。", C["g"], 14)
f.save()
