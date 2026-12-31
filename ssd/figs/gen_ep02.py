#!/usr/bin/env python3
"""產生第 02 集的示意圖。用法：python3 gen_ep02.py"""
from figlib import *
def hump(f, x, y, w, h, color, sw=2): f.p(f"M{x-w/2} {y} C{x-w/4} {y} {x-w/4} {y-h} {x} {y-h} C{x+w/4} {y-h} {x+w/4} {y} {x+w/2} {y}", color, sw)

f = Fig("ep02-ispp", 940, 400, "ISPP：一次推一點，推到位的就停手")
for i, (t, note) in enumerate([("第 0 步：全部是擦除狀態", "都是 ‘1’"), ("第 1 步：加 VPROG0，再驗證", "跑得快的已經過 VREF → 鎖住"), ("第 2 步起：加更高的 VPROG1…", "只推還沒到的 cell"), ("完成：分布又窄又整齊", "兩群分得很開")]):
    x = 25+i*230; y = 240
    f.t(x+100, 75, t, 13, bold=1); f.l(x, y, x+208, y, arrow=1); f.l(x+105, 110, x+105, y, GRAY, 1.5, dash="5 4"); f.t(x+105, 104, "VREF", 12, GRAY)
    hump(f, x+45, y, 70, 100 if i == 0 else 65, BLUE)
    if i == 1: hump(f, x+100, y, 170, 30, RED)
    if i == 2: hump(f, x+118, y, 130, 42, RED); f.l(x+95, 180, x+150, 180, RED, 2, 1)
    if i == 3: hump(f, x+155, y, 60, 65, RED)
    f.t(x+100, 270, note, 13, GRAY); f.t(x+45, 257, "‘1’", 12, BLUE)
    if i == 3: f.t(x+155, 257, "‘0’", 12, RED)
f.box(40, 300, 860, 80, "藍：不用寫的 cell（bitline 接 VCC，被抑制）　紅：要寫成 ‘0’ 的 cell（bitline 接 GND）\n每一步：加一個脈衝 → 讀出來驗證 → 已經寫好的改成抑制 → 電壓調高，再來一次", C["g"], 14)
f.save()

f = Fig("ep02-tlc-csb-read", 940, 520, "TLC 讀 CSB：在會翻轉的 3 個界線各讀一次，再 XOR")
S = ["111", "110", "100", "000", "010", "011", "001", "101"]
y = 210
f.l(30, y, 915, y, arrow=1); f.t(905, y+20, "VTH", 12, GRAY)
for i, v in enumerate(S):
    x = 80+i*108; hump(f, x, y, 84, 75, INK); f.t(x, y+20, "E" if i == 0 else f"P{i}", 13, GRAY)
    f.t(x-11, y-20, v[0], 16, GRAY); f.t(x, y-20, v[1], 18, RED, bold=1); f.t(x+11, y-20, v[2], 16, GRAY)
    if i < 7:
        hot = i in (1, 3, 5); f.l(x+54, 95, x+54, y, RED if hot else "#777", 2.5 if hot else 1, dash="" if hot else "4 4"); f.t(x+54, 87, f"VREF{i}", 13 if hot else 11, RED if hot else GRAY, bold=hot)
f.t(470, 62, "三個 bit 依序是 MSB、CSB（紅）、LSB", 13, GRAY)
rows = [("VREF5", 5), ("VREF3", 3), ("VREF1", 1)]
for r, (n, k) in enumerate(rows):
    yy = 275+r*36; f.t(28, yy, n, 12, RED, "middle")
    for i in range(8): f.box(56+i*108, yy-20, 48, 28, "1" if i <= k else "0", C["ok"] if i <= k else C["bad"], 15)
f.t(28, 397, "XOR", 13, BLUE, bold=1)
for i, v in enumerate(S): f.box(56+i*108, 376, 48, 32, v[1], C["ftl"], 17, bold=1, stroke=BLUE)
f.box(40, 430, 860, 70, "每一格：VTH 比 VREF 低 → 導通 → 1；比 VREF 高 → 0\n三次結果 XOR 起來，剛好等於每個狀態的 CSB（中間那個 bit）", C["g"], 14)
f.save()

f = Fig("ep02-encoding-tradeoff", 940, 400, "編碼方式決定每種 page 要感測幾次")
def enc(y, name, S, col):
    f.t(30, y, name, 15, BLUE, "start", bold=1)
    for i, v in enumerate(S): f.box(40+i*82, y+14, 62, 34, v, "#fff", 16)
    f.t(735, y-2, "MSB", 13, bold=1); f.t(800, y-2, "CSB", 13, bold=1); f.t(865, y-2, "LSB", 13, bold=1)
    for b in range(3):
        k = [i for i in range(7) if S[i][b] != S[i+1][b]]
        for i in k: f.box(105+i*82-3, y+54+b*20, 20, 16, "", [RED, GREEN, BLUE][b], stroke="none")
        f.t(33, y+67+b*20, ["M", "C", "L"][b], 12, [RED, GREEN, BLUE][b], bold=1)
        f.box(712+b*65, y+14, 46, 34, str(len(k)), C["ok"] if len(k) == 1 else C["bad"] if len(k) == 4 else C["g"], 17, bold=1)
    f.t(800, y+72, "感測次數", 12, GRAY)
enc(75, "編碼 A：比較平均（2-3-2）", S, 0)
enc(210, "編碼 B：MSB 很快、LSB 很慢（1-2-4）", ["111", "110", "100", "101", "001", "000", "010", "011"], 0)
f.box(40, 340, 860, 44, "色塊＝這個 bit 在兩個相鄰狀態之間翻轉，也就是要在這個 VREF 感測一次（M＝MSB、C＝CSB、L＝LSB）", C["g"], 14)
f.save()

f = Fig("ep02-sensing-steps", 940, 470, "讀取的三個步驟，以及 latch 的變化")
T = [("① Precharge 預充電", "MPRE 開：把 BL 和 CSO 充滿\nM1 開：latch 設成 OUT = 1", "dram"), ("② Evaluation 判斷", "MPRE、M1 關；M2 開\n看 CSO 的電有沒有跑掉", "ftl"), ("③ Discharge 放電", "關掉 latch，把 BL 放電\n回到初始狀態，準備下一次", "g")]
for i, (a, b, c) in enumerate(T):
    x = 30+i*305; f.r(x, 60, 270, 100, C[c]); f.t(x+135, 86, a, 15, bold=1); f.t(x+135, 114, b, 13)
    if i < 2: f.l(x+272, 110, x+302, 110, arrow=1)
def case(x, ttl, col, L):
    f.r(x, 185, 425, 175, "#fff", col, sw=2); f.t(x+212, 210, ttl, 15, col, bold=1)
    for i, t in enumerate(L): f.box(x+30, 222+i*33, 365, 27, t, C["ok"] if i == 3 else C["g"], 13)
case(30, "VTH ≤ VREF（擦除的 cell）", BLUE, ["cell 導通，CSO 的電流光：SO 1 → 0", "SO 控制的電晶體關上", "OUT 沒有通到地，維持 1", "讀到 ‘1’"])
case(485, "VTH > VREF（寫入的 cell）", RED, ["cell 不通，CSO 的電留著：SO 維持 1", "SO 控制的電晶體打開", "OUT 經 M2 接到地，變成 0", "讀到 ‘0’"])
f.box(30, 380, 880, 70, "反向讀取（inverse read）：把 M1、M2 的順序對調。預充電時開 M2（OUT 先變 0），判斷時開 M1。\n結果剛好相反：存 1 讀到 0，存 0 讀到 1。這就是免費的 NOT。", C["hil"], 14)
f.save()
