#!/usr/bin/env python3
"""產生第 09 集的示意圖。用法：python3 gen_ep09.py"""
from figlib import *
f = Fig("ep09-four-sources", 940, 560, "同時跑兩個程式，為什麼一個會被拖慢？四種干擾")
def q(x, y, cols, lab):
    f.t(x, y+17, lab, 12, GRAY, "end")
    for i, c in enumerate(cols): f.r(x+8+i*30, y, 26, 24, {"r": C["bad"], "b": C["ftl"], "g": "#bbb", ".": "#fff"}[c])
def panel(x, y, t, note):
    f.r(x, y, 435, 200, "#fff", GRAY); f.t(x+218, y+26, t, 15, bold=1); f.t(x+218, y+160, note, 13, GRAY)
panel(25, 60, "① I/O 量不同", "紅色一直塞，藍色只有一個\n→ 藍色排在很後面，等很久"); q(110, 130, "rrrrrrrrrb", "晶片佇列")
panel(480, 60, "② 存取樣式不同", "藍色分散到 4 顆晶片，本來可以同時做\n但有一顆被紅色塞住 → 整個請求都要等")
for i, s in enumerate(["rrrrb", "b", "rb", "b"]): q(620, 100+i*27, s, f"晶片 {i}")
panel(25, 280, "③ 讀寫比例不同", "排程器習慣「讀取優先」\n→ 寫入多的程式一直被插隊"); q(110, 345, "bbbbb", "讀 先做"); q(110, 378, "rrr", "寫 一直等")
panel(480, 280, "④ 垃圾回收（GC）量不同", "紅色寫很多，引發很多 GC（灰色）\n→ 藍色沒做錯事，也要等 GC"); q(600, 350, "gggggggb", "晶片佇列")
f.box(25, 495, 890, 48, "紅色＝吵鬧的鄰居　藍色＝被拖累的人　灰色＝GC 的搬移與擦除", C["g"], 14)
f.save()

f = Fig("ep09-flin-stages", 940, 440, "FLIN：三關排程，解決四種干擾")
S = [("第 1 關\n公平地插隊", "Fairness-aware\nQueue Insertion", "量少的 flow 排前面\n量多的排後面\n同一類裡再依「被拖慢多少」調整", "解決 ①② 量、樣式", "ftl"), ("第 2 關\n看優先權", "Priority-aware\nQueue Arbitration", "每種優先權各有一條佇列\n用加權輪流，從隊頭各挑一個", "遵守 NVMe 優先權", "dram"), ("第 3 關\n平衡等待", "Wait-balancing\nTransaction Selection", "平常讀取先\n但寫入（或 GC）等太久時\n就換它先", "解決 ③④ 讀寫、GC", "ok")]
for i, (a, b, c, d, col) in enumerate(S):
    x = 60+i*285; f.r(x, 60, 250, 250, C[col]); f.t(x+125, 90, a, 17, bold=1); f.t(x+125, 142, b, 12, GRAY); f.t(x+125, 195, c, 13); f.t(x+125, 290, d, 14, RED, bold=1)
    f.l(x-34, 185, x-2, 185, arrow=1)
f.l(880, 185, 915, 185, arrow=1); f.t(30, 170, "請求", 12); f.t(905, 170, "到 FCC", 12)
f.box(60, 335, 820, 80, "全部寫在 SSD 韌體裡，不改硬體，只用不到 0.06% 的 SSD DRAM\n為什麼在 SSD 裡做比作業系統好？因為只有 SSD 知道哪顆晶片在忙、有沒有在做 GC", C["g"], 14)
f.save()
