#!/usr/bin/env python3
"""產生第 05 集的示意圖。用法：python3 gen_ep05.py"""
from figlib import *
f = Fig("ep05-read-mapping", 940, 420, "Read mapping：把碎片對回參考基因體，三個步驟")
S = [("① Seeding 找候選", "把 read 切成短短的 k-mer\n查索引，找出可能的位置（seed）", "ftl", "便宜"), ("② Seed filtering／chaining", "用簡單的分數刪掉不像的位置\n全部被刪掉 → 不用做第 3 步", "dram", "中等"), ("③ Alignment 仔細比對", "近似字串比對（ASM）\n找出每一個不同的地方", "bad", "很貴")]
for i, (a, b, c, d) in enumerate(S):
    x = 30+i*305; f.r(x, 60, 270, 110, C[c]); f.t(x+135, 86, a, 15, bold=1); f.t(x+135, 114, b, 13); f.t(x+135, 160, d, 13, RED if i == 2 else GRAY, bold=1)
    if i < 2: f.l(x+272, 115, x+302, 115, arrow=1)
f.t(470, 205, "兩種 read 其實不用做第 ③ 步", 16, BLUE, bold=1)
f.r(30, 222, 430, 110, C["ok"]); f.t(245, 246, "完全吻合的 read（exact match）", 14, bold=1); f.t(245, 272, "一字不差，沒什麼好比的\n常見於：短 read、變異少（例如人類，約 80%）\n→ GenStore-EM 處理", 13)
f.r(480, 222, 430, 110, C["ok"]); f.t(695, 246, "完全對不上的 read（non-matching）", 14, bold=1); f.t(695, 272, "沒有任何可能的位置\n常見於：長 read、變異多（例如病毒）、混到別的物種\n→ GenStore-NM 處理", 13)
f.box(30, 350, 880, 50, "在 SSD 裡面就先把這兩種濾掉：少搬資料，也少做貴的比對", C["hil"], 15)
f.save()

f = Fig("ep05-genstore-em-scan", 940, 480, "GenStore-EM：兩張排好序的表，從頭掃到尾")
f.t(170, 70, "排序的 read 表", 15, bold=1); f.t(480, 70, "排序的 k-mer 索引", 15, bold=1)
r = ["AAAAAAAAAA", "AAAAAAAAAG", "AAAAAAAACT"]; k = ["AAAAAAAAAA", "AAAAAAAAAC", "AAAAAAAAAT"]
for i in range(3):
    f.box(60, 85+i*44, 220, 34, r[i], [C["ok"], C["bad"], "#fff"][i], 15); f.box(370, 85+i*44, 220, 34, k[i], "#fff", 15)
    f.t(48, 107+i*44, f"r{i+1}", 13, GRAY, "end"); f.t(602, 107+i*44, f"k{i+1}", 13, GRAY, "start")
f.box(660, 95, 240, 100, "比較器\n一次比一對\n只往下走，不回頭", C["ftl"], 14)
f.r(40, 235, 860, 150, C["g"])
f.t(60, 262, "r1 = k1　→ 完全吻合，濾掉。兩邊都往下一格\nr2 > k2　→ k2 太小，後面的 read 也不會用到它。索引往下一格\nr2 < k3　→ 已經超過了，r2 不可能吻合。送去主機仔細比對，read 往下一格\nr3 …　　→ 繼續", 15, a="start")
f.box(40, 400, 860, 62, "兩張表都只要循序讀：剛好是 flash 最擅長的。邏輯只要一個比較器。\n實際上存的是雜湊值，不是整串字母：索引從 126 GB 縮到 32 GB（3.9 倍）", C["hil"], 14)
f.save()

f = Fig("ep05-genstore-nm-threshold", 940, 380, "GenStore-NM：只挑「不確定」的來算")
Z = [("seed 很少", "少於下限（例如 2～3 個）", "不可能對上\n直接濾掉", "bad", 30, 200), ("seed 中等", "兩個門檻之間", "在 SSD 裡做 chaining\n分數低就濾掉，分數高送主機", "dram", 230, 420), ("seed 很多", "超過上限（例如 64 個）", "幾乎一定對得上，濾不掉\n直接送主機，不浪費力氣", "ok", 650, 260)]
f.l(30, 230, 915, 230, arrow=1); f.t(910, 252, "每條 read 的 seed 數", 13, GRAY, "end")
for a, b, c, col, x, w in Z:
    f.r(x, 75, w-6, 150, C[col]); f.t(x+w/2, 102, a, 16, bold=1); f.t(x+w/2, 126, b, 12, GRAY); f.t(x+w/2, 162, c, 13)
f.t(228, 252, "下限 M", 13, RED, bold=1); f.t(647, 252, "上限 N", 13, RED, bold=1)
f.box(30, 280, 880, 76, "chaining 要跑動態規劃，seed 愈多愈貴（長 read 可能非常多）。\n好消息：最貴的那些，剛好也是最不需要濾的。所以 SSD 裡只要很小的硬體。", C["g"], 14)
f.save()
