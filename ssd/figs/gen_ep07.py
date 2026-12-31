#!/usr/bin/env python3
"""產生第 07 集的示意圖。用法：python3 gen_ep07.py"""
from figlib import *
V, I, F = C["ok"], "#bbb", "#fff"
def blk(f, x, y, name, cells, w=80, h=26):
    f.t(x+w/2, y-8, name, 13, bold=1)
    for i, (t, c) in enumerate(cells): f.r(x, y+i*h, w, h, c); f.t(x+w/2, y+i*h+18, t, 13)
f = Fig("ep07-gc-steps", 940, 500, "垃圾回收：搬走有效的，再擦掉整個 block")
def row(y, lab, b3, b4, note):
    f.t(30, y+50, lab, 15, BLUE, "start", bold=1)
    blk(f, 190, y, "Block 0", [("A", I), ("B", V), ("C", V), ("D", V)]); blk(f, 300, y, "Block 3", b3); blk(f, 410, y, "Block 4", b4)
    f.box(530, y, 380, 104, note, C["g"], 14)
row(80, "挑受害者", [("M", V), ("A′", I), ("A′", I), ("A′", I)], [("A′", V), ("", F), ("", F), ("", F)], "Block 3 有 3 個無效頁，最多\n→ 選它（greedy）\n要搬的只有 M 一頁，最便宜")
row(225, "搬有效頁", [("M", I), ("A′", I), ("A′", I), ("A′", I)], [("A′", V), ("M", V), ("", F), ("", F)], "讀 PPA 12，寫到 PPA 17\n映射表：LPA 15 從 12 改成 17\nBlock 3 全部無效了")
row(370, "擦除", [("", F)]*4, [("A′", V), ("M", V), ("", F), ("", F)], "真的要寫新資料之前才擦（lazy erase）\n太早擦會有 open-block 問題")
f.t(110, 488, "", 12)
for i, (t, c) in enumerate([("有效", V), ("無效", I), ("空", F)]): f.box(30+i*48, 440, 44, 26, t, c, 12)
f.save()

f = Fig("ep07-small-writes", 940, 520, "小寫入：4 KiB 的請求，16 KiB 的頁")
f.t(30, 65, "請求依序來：A → 位址 4　　B、C → 位址 1、2　　D → 位址 7", 14, a="start")
f.t(235, 100, "用 16 KiB 為單位的映射", 15, RED, bold=1); f.t(705, 100, "用 4 KiB 為單位的映射 ＋ page buffer", 15, GREEN, bold=1)
f.l(470, 85, 470, 440, GRAY, 1, dash="4 4")
def page(x, y, cells, lab):
    f.t(x-8, y+22, lab, 12, GRAY, "end")
    for i, (t, c) in enumerate(cells): f.r(x+i*80, y, 80, 32, c); f.t(x+i*80+40, y+21, t, 14, bold=1)
W = "#e6e6e6"
page(100, 125, [("A", I), ("浪費", W), ("浪費", W), ("浪費", W)], "頁 0")
page(100, 170, [("浪費", W), ("B", V), ("C", V), ("浪費", W)], "頁 1")
page(100, 215, [("A", V), ("浪費", W), ("浪費", W), ("D", V)], "頁 2")
f.t(260, 280, "每個請求各寫一頁\nD 跟 A 同屬一個 16 KiB 邏輯頁\n→ 得把 A 讀出來，跟 D 一起重寫", 13, GRAY)
f.box(100, 350, 320, 60, "3 次寫 ＋ 1 次讀", C["bad"], 18, bold=1)
page(560, 125, [("A", C["dram"]), ("B", C["dram"]), ("C", C["dram"]), ("D", C["dram"])], "buffer")
f.l(720, 160, 720, 210, arrow=1); f.t(735, 190, "湊滿 16 KiB 才寫", 13, a="start")
page(560, 215, [("A", V), ("B", V), ("C", V), ("D", V)], "頁 0")
f.t(720, 280, "每個 4 KiB 都有自己的位址\n不同邏輯頁的資料可以放同一頁", 13, GRAY)
f.box(560, 350, 320, 60, "1 次寫", C["ok"], 18, bold=1)
f.box(30, 445, 880, 56, "代價：映射表變 4 倍大（0.025% → 0.1%，2 TB 的 SSD 要 2 GB DRAM）\n而且 buffer 是揮發性的，突然斷電要靠電容撐住", C["g"], 14)
f.save()

f = Fig("ep07-superblock-gc", 940, 520, "兩個 plane 一起管（superblock），才能一直用 multi-plane 寫入")
inv0, inv1 = [3, 2, 5, 1], [0, 7, 3, 2]
def die(x, sel, title, col):
    f.t(x+145, 70, title, 15, col, bold=1); f.t(x+85, 95, "Plane 0", 12, GRAY); f.t(x+215, 95, "Plane 1", 12, GRAY)
    for i in range(4):
        y = 105+i*46; f.t(x+20, y+23, ["Blk 0", "Blk 1", "Blk 2", "Blk N-2"][i], 12, a="end")
        f.box(x+30, y, 110, 36, f"無效 {inv0[i]}", C["bad"] if (0, i) in sel else F, 14); f.box(x+160, y, 110, 36, f"無效 {inv1[i]}", C["bad"] if (1, i) in sel else F, 14)
die(80, {(0, 2), (1, 1)}, "各 plane 自己挑（greedy）", RED); die(560, {(0, 1), (1, 1)}, "以 superblock 挑", GREEN)
f.t(885, 175, "合計 9\n最多", 13, RED)
f.l(470, 60, 470, 440, GRAY, 1, dash="4 4")
f.box(40, 305, 400, 130, "要搬 4 頁（3＋1）\n4 次單 plane 讀\n＋1 次 multi-plane 寫 ＋2 次單 plane 寫\n\n兩邊寫入位置錯開 → 以後很難再一起寫", C["bad"], 14)
f.box(500, 305, 400, 130, "要搬 7 頁（6＋1），比較多\n5 次單 plane 讀 ＋1 次 multi-plane 讀\n＋3 次 multi-plane 寫（剩 1 頁先留 buffer）\n\n兩邊寫入位置永遠一樣 → 一直能一起寫", C["ok"], 14)
f.box(40, 455, 860, 44, "multi-plane 的條件：同一種動作、頁的 offset 相同（圖中每個 block 有 8 頁）", C["g"], 14)
f.save()
