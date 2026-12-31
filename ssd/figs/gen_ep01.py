#!/usr/bin/env python3
"""產生第 01 集的示意圖（SVG + PNG）。用法：python3 gen_ep01.py"""
from figlib import *

# 1 全景
f = Fig("ep01-ssd-overview", 940, 500, "SSD 全景：控制器三層＋DRAM＋NAND")
f.box(40, 55, 480, 36, "主機（Host）：作業系統送出讀寫請求", C["g"])
f.l(280, 91, 280, 116, arrow=1); f.t(292, 109, "SATA / NVMe", 12, GRAY, "start")
f.r(25, 118, 510, 262, "none", GRAY, "6 4"); f.t(40, 138, "SSD 控制器（多核心＋硬體 flash controller）", 13, GRAY, "start")
f.box(40, 148, 480, 40, "HIL 主機介面層：收請求、回結果", C["hil"], bold=1)
f.r(40, 200, 480, 86, C["ftl"]); f.t(280, 222, "FTL 快閃轉換層（韌體）", 14, bold=1)
for i, x in enumerate(["資料快取管理", "位址轉換", "GC / 磨損平均\n/ refresh"]): f.box(52+i*155, 232, 146, 44, x, size=13)
f.r(40, 298, 480, 72, C["fc"]); f.t(280, 319, "Flash Controller", 14, bold=1)
for i, x in enumerate(["隨機化", "ECC", "發 flash 指令"]): f.box(52+i*155, 328, 146, 32, x, size=13)
f.l(280, 188, 280, 199, arrow=1); f.l(280, 286, 280, 297, arrow=1)
f.r(600, 118, 310, 262, C["dram"]); f.t(755, 142, "LPDDR DRAM（約容量的 0.1%）", 14, bold=1)
for i, (x, h) in enumerate([("主機請求佇列", 34), ("寫入緩衝（幾十 MB）", 34), ("L2P 對照表（佔最多）", 70), ("中繼資料（P/E 次數…）", 34)]):
    y = [155, 197, 239, 317][i]; f.box(615, y, 280, h, x, size=13)
f.l(537, 246, 596, 246, GRAY, arrow=1); f.l(596, 258, 537, 258, GRAY, arrow=1)
for i in range(4): f.box(40+i*125, 420, 105, 50, "NAND\npackage", C["nand"], 13); f.l(92+i*125, 370, 92+i*125, 418, arrow=1)
f.t(600, 440, "例：8 顆 × 128 GB ＝ 1 TB\nDRAM：0.001 × 1,024 ≈ 1 GB", 14, BLUE, "start")
f.save()

# 2 讀寫路徑
f = Fig("ep01-write-read-path", 940, 560, "一筆寫入／一筆讀取怎麼走")
f.t(235, 65, "寫入", 17, RED, bold=1); f.t(705, 65, "讀取", 17, BLUE, bold=1)
W = [("HIL 收到寫入請求", "hil"), ("資料放進寫入緩衝（DRAM）", "dram"), ("FTL 找一個空白 page，更新 L2P 表", "ftl"), ("隨機化（用 key 打散資料）", "fc"), ("ECC 編碼：加上 parity", "fc"), ("寫進 NAND flash", "nand")]
for i, (x, c) in enumerate(W):
    y = 85+i*75; f.box(60, y, 300, 44, x, C[c])
    if i < 5: f.l(210, y+44, 210, y+73, arrow=1)
f.p("M360 182 C410 182 410 107 366 107", GREEN, arrow=1); f.t(405, 140, "這時就先\n回報完成", 13, GREEN, "start")
f.t(372, 262, "之後在背景\n慢慢寫", 13, GRAY, "start")
R = [("HIL 收到讀取請求", "hil"), ("寫入緩衝裡有嗎？", "dram"), ("查 L2P 表：LPA → PPA", "ftl"), ("從 NAND 讀出原始資料", "nand"), ("ECC 解碼", "fc"), ("解隨機化，回傳主機", "fc")]
for i, (x, c) in enumerate(R):
    y = 85+i*75; f.box(560, y, 240, 44, x, C[c])
    if i < 5: f.l(680, y+44, 680, y+73, arrow=1)
f.l(800, 182, 836, 182, GREEN, arrow=1); f.t(842, 178, "有：直接\n回傳", 13, GREEN, "start"); f.t(690, 222, "沒有", 12, GRAY, "start")
f.p("M800 407 C850 407 850 332 806 332", RED, arrow=1); f.t(845, 362, "錯太多：調\nVREF 重讀", 13, RED, "start"); f.t(690, 447, "成功", 12, GRAY, "start")
f.save()

# 3 out-of-place + GC
f = Fig("ep01-out-of-place-and-gc", 940, 470, "異地更新，以及垃圾回收（GC）")
def blk(x, y, name, cells):
    f.r(x, y, 130, 172, "none", INK, sw=2); f.t(x+65, y-8, name, 13, bold=1)
    for i, (tx, c) in enumerate(cells): f.box(x+8, y+8+i*40, 114, 34, tx, C[c], 13)
f.t(235, 65, "① 更新 LPA 1：寫到別頁，再改表", 15, BLUE, bold=1)
blk(40, 105, "Block A", [("PPA 4", "g"), ("PPA 5：舊資料", "bad"), ("PPA 6", "g"), ("PPA 7：新資料", "ok")])
f.p("M170 170 C200 175 200 245 174 249", GREEN, arrow=1)
f.r(230, 130, 200, 112, C["dram"]); f.t(330, 154, "L2P 對照表", 14, bold=1)
f.t(330, 184, "更新前：LPA 1 → PPA 5", 13, RED); f.t(330, 212, "更新後：LPA 1 → PPA 7", 13, GREEN)
f.t(40, 305, "PPA 5 沒被擦掉，只是標成「無效」。\n無效頁愈來愈多，空白頁就會用完。", 13, GRAY, "start")
f.l(465, 55, 465, 330, "#777", 1, dash="4 4")
f.t(700, 65, "② GC：把無效頁變回空白頁", 15, BLUE, bold=1)
blk(500, 105, "犧牲 block", [("無效", "bad"), ("有效 X", "ok"), ("無效", "bad"), ("無效", "bad")])
blk(655, 105, "另一個 block", [("有效 X", "ok"), ("空白", "free"), ("空白", "free"), ("空白", "free")])
blk(800, 105, "擦除後", [("空白", "free")]*4)
f.l(624, 170, 660, 136, GREEN, arrow=1)
f.t(640, 305, "a. 先把有效頁搬走", 13, GREEN); f.t(860, 305, "b. 再整塊擦除", 13, RED)
f.box(40, 360, 860, 84, "為什麼不在原地改？ 擦除一次就是整個 block。原地改一頁＝整塊讀出來 → 擦掉 → 整塊寫回去，太慢。\n所以寫到新的一頁，只改 L2P 表。代價：之後要做 GC。", C["g"], 14)
f.save()

# 4 cell
f = Fig("ep01-flash-cell-program-erase", 940, 480, "一顆 flash cell：電子多寡改變 VTH，用 VREF 判斷 0 或 1")
def cell(x, title, top, bot, up, col):
    f.t(x+100, 70, title, 16, col, bold=1); f.t(x+100, 98, "控制閘極 G："+top, 13)
    f.l(x+100, 104, x+100, 118); f.box(x+45, 118, 110, 16, "", "#ddd"); f.box(x+45, 144, 110, 20, "", "#fbe3df", stroke=RED)
    for i in range(4 if up else 1): f.t(x+62+i*25, 159, "−", 16, RED, bold=1)
    f.t(x+165, 159, "浮動閘極", 12, RED, "start")
    f.box(x, 215, 200, 40, "基板："+bot, C["g"], 13)
    f.l(x+100, *( (213, x+100, 167) if up else (167, x+100, 213) ), col, 3, 1); f.t(x+110, 195, "電子穿隧", 12, col, "start")
cell(50, "寫入（program）", "20 V", "GND", 1, RED); cell(360, "擦除（erase）", "GND", "20 V", 0, BLUE)
f.t(150, 280, "電子進去 → VTH 變高 → ‘0’", 14, RED); f.t(460, 280, "電子出來 → VTH 變低 → ‘1’", 14, BLUE)
ox, oy = 640, 250
f.l(ox, oy, 915, oy, arrow=1); f.l(ox, oy, ox, 80, arrow=1); f.t(ox+8, 84, "汲極電流 ID", 12, GRAY, "start"); f.t(912, oy+18, "VGS", 12, GRAY, "end")
f.p(f"M{ox} {oy-1} L690 {oy-1} C715 {oy-2} 722 180 730 105", BLUE); f.p(f"M690 {oy-1} L810 {oy-1} C835 {oy-2} 842 180 850 105", RED)
f.l(770, 100, 770, oy, "#777", 2, dash="6 4"); f.t(770, 94, "VREF", 13, GRAY, bold=1)
f.t(704, 150, "‘1’", 16, BLUE, bold=1); f.t(880, 150, "‘0’", 16, RED, bold=1); f.t(710, oy+18, "VTH 低", 12, BLUE); f.t(815, oy+18, "VTH 高", 12, RED)
f.box(50, 320, 400, 130, "讀取時加 VREF，VTH < VREF\n電晶體導通（像電阻）→ 有電流\n讀到 ‘1’（擦除狀態）", C["ftl"], 15)
f.box(490, 320, 400, 130, "讀取時加 VREF，VTH > VREF\n電晶體不導通（像斷路）→ 沒電流\n讀到 ‘0’（寫入狀態）", C["bad"], 15)
f.save()

# 5 特性
f = Fig("ep01-cell-characteristics", 940, 420, "Cell 的三個特性（以 2-bit MLC 為例）")
LV = ["11", "01", "00", "10"]
def cup(x, y, lvl, lab="", err=0):
    f.r(x, y, 70, 100, "#fff"); h = lvl*100
    f.b.append(f'<rect x="{x+1}" y="{y+100-h:.0f}" width="68" height="{h:.0f}" fill="#f5b942"/>')
    for i, v in enumerate(LV):
        if i: f.l(x-6, y+100-i*25, x+76, y+100-i*25, GRAY, 1, dash="3 3")
        on = int(min(lvl*4-1e-9, 3)) == i
        f.t(x-10, y+92-i*25, v, 13, (RED if err else INK) if on else "#aaa", "end", bold=on)
    f.t(x+35, y+120, lab, 12, RED if err else GRAY)
f.t(130, 70, "① 一格存多個 bit", 15, BLUE, bold=1); cup(100, 90, .6, "電子量分 4 級 ＝ 2 bit")
f.t(130, 250, "電子愈多，VTH 愈高。\n分級愈細：容量大，\n但愈容易讀錯。", 13, GRAY)
f.l(270, 55, 270, 390, "#777", 1, dash="4 4")
f.t(600, 70, "② 會漏電（retention loss）", 15, BLUE, bold=1)
cup(350, 90, .97, "剛寫入：10"); f.l(435, 140, 515, 140, arrow=1); f.t(475, 130, "1 年", 12)
cup(560, 90, .83, "少了一些，還是 10"); f.l(645, 140, 725, 140, arrow=1); f.t(685, 130, "再 1 年", 12)
cup(770, 90, .68, "跌過界線：讀成 00", 1)
f.t(600, 250, "③ 會磨損（P/E 次數愈多，漏得愈快）", 15, BLUE, bold=1)
cup(440, 270, .83, "1K 次 P/E，放 1 年：正確"); cup(690, 270, .66, "10K 次 P/E，放 1 年：錯", 1)
f.save()

# 6 階層
f = Fig("ep01-nand-hierarchy", 940, 640, "從小到大：cell → string → page → block → plane → die → package")
f.t(250, 65, "一個 block（投影片的例子：128 條 WL）", 15, bold=1)
xs = [110, 190, 270, 400]; ys = [130, 175, 270, 315]
f.r(66, 112, 380, 36, "#fdf0ef", RED, "5 4"); f.t(452, 135, "一條 WL ＝ 一或多個 page", 13, RED, "start")
f.r(252, 84, 38, 276, "none", GREEN, "5 4"); f.t(452, 225, "一條 string\n＝ 直的一串 cell", 13, GREEN, "start"); f.l(448, 228, 294, 228, GREEN, 1.2, 1)
for x, n in zip(xs, ["BL0", "BL1", "BL2", "BL132,095"]):
    f.t(x, 80 if x != 270 else 80, n, 11, BLUE); f.l(x, 86, x, 358, BLUE, 1.2)
    for y in ys: f.r(x-11, y-11, 22, 22, "#ffe9b8")
for y, n in zip(ys, ["WL0", "WL1", "WL126", "WL127"]):
    f.t(58, y+5, n, 12, a="end"); f.l(62, y, 440, y, INK, 1); 
    for x in xs: f.r(x-11, y-11, 22, 22, "#ffe9b8")
    f.t(335, y-3, "…", 14)
f.t(150, 228, "⋮", 16)
f.t(250, 380, "讀、寫的單位：page　　擦除的單位：block", 14, RED, bold=1)
f.box(660, 90, 250, 270, "", C["g"]); f.t(785, 115, "一條 string 的細部", 14, bold=1)
for i, (n, c) in enumerate([("SSL 選擇電晶體", "ftl"), ("WL：加 VPASS（> 6 V）", "free"), ("目標 WL：加 VREF", "ok"), ("WL：加 VPASS（> 6 V）", "free"), ("GSL 選擇電晶體", "ftl")]):
    f.box(690, 128+i*45, 190, 32, n, C[c], 13)
    if i < 4: f.l(785, 160+i*45, 785, 173+i*45)
f.r(30, 410, 880, 210, "none", INK, sw=2); f.t(45, 432, "package（chip）：裝 1 或多個 die，die 之間完全獨立", 14, a="start", bold=1)
for d in range(2):
    X = 50+d*435; f.r(X, 445, 415, 160, C["nand"]); f.t(X+12, 465, f"die {d}", 13, a="start", bold=1)
    for p in range(4):
        x = X+12+p*99; f.r(x, 474, 92, 92, "#fff"); f.t(x+46, 490, f"plane {p}", 12)
        for b, n in enumerate(["block 0", "block 1", "⋮ 2,047"]): f.box(x+8, 497+b*22, 76, 18, n, C["dram"], 11, sw=1)
    f.box(X+12, 573, 389, 24, "plane 共用 row/column decoder", C["g"], 12)
f.save()
