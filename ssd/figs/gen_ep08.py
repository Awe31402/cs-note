#!/usr/bin/env python3
"""產生第 08 集的示意圖。用法：python3 gen_ep08.py"""
from figlib import *
f = Fig("ep08-read-retry", 940, 540, "Read-retry：讀錯了就換個電壓再讀，怎麼讓它變快")
def leg(x, t, c): f.box(x, 50, 26, 20, "", c); f.t(x+34, 65, t, 13, a="start")
leg(250, "感測 tR", C["ftl"]); leg(390, "傳資料 tDMA", C["dram"]); leg(560, "ECC 解碼 tECC", C["fc"])
def step(x, y, tr, name, ok):
    f.box(x, y, tr, 26, name, C["ftl"], 12); f.box(x+tr, y, 34, 26, "", C["dram"]); f.box(x+tr+34, y, 26, 26, "✓" if ok else "✗", C["ok"] if ok else C["bad"], 13)
    return x+tr+60
y = 95; f.t(30, y+18, "原本", 15, RED, "start", bold=1); x = 130
for i in range(4): x = step(x, y+(i%2)*30, 110, f"重試 {i+1}", i == 3)
f.t(130, y+82, "上一步全部做完，才開始下一步", 13, GRAY, "start"); f.l(x, y, x, 440, RED, 1.5, dash="4 4")
y = 205; f.t(30, y+18, "PR²", 15, BLUE, "start", bold=1); x = 130
for i in range(4): e = step(x, y+(i%2)*30, 110, f"重試 {i+1}", i == 3); x += 114
f.t(130, y+82, "感測一結束就先開始下一次（猜它還會失敗）", 13, GRAY, "start"); f.l(e, y, e, 440, BLUE, 1.5, dash="4 4")
y = 315; f.t(30, y+18, "PR²＋AR²", 15, GREEN, "start", bold=1); x = 130
for i in range(4): e = step(x, y+(i%2)*30, 82, f"重試 {i+1}", i == 3); x += 86
f.t(130, y+82, "每次感測也縮短 25%：多錯幾個 bit，但 ECC 餘裕夠用", 13, GRAY, "start"); f.l(e, y, e, 440, GREEN, 1.5, dash="4 4")
f.l(130, 440, 900, 440, arrow=1); f.t(900, 460, "時間", 12, GRAY, "end")
f.box(30, 475, 880, 48, "例：最後一次重試只剩 23 個錯，ECC 能修 72 個 → 餘裕很大，可以拿來換速度", C["g"], 14)
f.save()

f = Fig("ep08-evanesco", 940, 500, "刪掉的資料還在 SSD 裡：三種處理方法")
M = [("立刻擦掉整個 block", "bad", ["擦", "擦", "擦", "擦"], "要先把其他有效頁全部搬走\n一個 block 超過 1,000 頁\n\n✗ 太慢　✗ 傷壽命"), ("Scrubbing：重寫成全 0", "dram", ["毀", "毀", "毀", "有效"], "TLC 一條 WL 有 3 頁，會一起毀掉\n→ 還是要先搬；而且會干擾隔壁 WL\n\n✗ 要搬　✗ 可靠度變差"), ("Evanesco：上鎖", "ok", ["🔒", "有效", "有效", "有效"], "不動資料，只改備用區的旗標\n晶片自己拒絕讀取，回傳全 0\n\n✓ 不用搬　✓ 不干擾　✓ 拆晶片也讀不到")]
for i, (n, c, cells, note) in enumerate(M):
    x = 25+i*303; f.t(x+142, 72, n, 15, bold=1)
    for j, t in enumerate(cells):
        lock = t == "🔒"; f.box(x+40, 90+j*38, 150, 34, "刪除的頁" if j == 0 else "鄰居頁", "#fff", 13); f.box(x+195, 90+j*38, 60, 34, "上鎖" if lock else t, C["bad"] if t in ("擦", "毀") else C["ok"] if lock else "#fff", 13)
    f.box(x, 255, 285, 130, note, C[c], 13)
f.box(25, 405, 890, 74, "pLock 鎖一頁（100 µs）、bLock 鎖整個 block（300 µs）\n資料最後還是由垃圾回收擦掉，只是在那之前沒人讀得到", C["hil"], 14)
f.save()

f = Fig("ep08-dedup-delta", 940, 430, "三招減少寫入量，一招不行換下一招")
f.box(20, 90, 130, 80, "新的 4 KiB\n資料塊", C["hil"], 14, bold=1)
S = [("① 去重複", "有一模一樣的嗎？\n比指紋（強雜湊）", "有 → 只記「跟 A 一樣」", "ftl"), ("② 差異壓縮", "有很像的嗎？\n比 sketch（相似雜湊）", "有 → 只存「跟 B 差在哪」", "dram"), ("③ 無損壓縮", "都沒有\n就自己壓（LZ4）", "存壓縮後的資料", "g")]
for i, (a, b, c, col) in enumerate(S):
    x = 190+i*245; f.r(x, 70, 220, 120, C[col]); f.t(x+110, 98, a, 16, bold=1); f.t(x+110, 130, b, 13); f.l(x+110, 192, x+110, 228, GREEN, 2, 1); f.box(x, 232, 220, 46, c, C["ok"], 13)
    f.l(152 if i == 0 else x-24, 130, x-2, 130, arrow=1)
    if i: f.t(x-12, 118, "無", 12, RED)
f.box(20, 305, 900, 100, "難的是 ②：怎麼在一大堆舊資料裡，快速找到「很像」的那塊？\n舊方法：用幾個小片段的雜湊當 sketch → 非常像才找得到，有點像的會漏掉\nDeepSketch：用神經網路產生 sketch → 有點像的也找得到", C["g"], 14)
f.save()
