#!/usr/bin/env python3
"""產生第 10 集的示意圖。用法：python3 gen_ep10.py"""
from figlib import *
def hump(f, x, y, w, h, color, sw=2, fill="none"): f.p(f"M{x-w/2} {y} C{x-w/4} {y} {x-w/4} {y-h} {x} {y-h} C{x+w/4} {y-h} {x+w/4} {y} {x+w/2} {y}", color, sw, fill)

f = Fig("ep10-error-map", 940, 500, "flash 的錯誤從哪來，各用什麼辦法對付")
R = [("擦除、寫入磨損（P/E cycling）", "絕緣層變差，分布變寬", "wear leveling、分開冷熱資料", "g"), ("程式干擾（program interference）", "寫隔壁的 WL，電壓被推高 →", "預測 VREF、鄰居輔助修正（NAC）", "dram"), ("漏電（retention loss）★ 最主要", "放久了電子跑掉，電壓下降 ←", "定期刷新（FCR）、預測 VREF（ROR）、RFR", "bad"), ("讀取干擾（read disturb）", "同 block 一直讀，電壓被推高 →", "調低 Vpass、RDR", "ftl")]
for x, t in [(165, "錯誤種類"), (450, "發生什麼事"), (755, "對策")]: f.t(x, 65, t, 15, bold=1)
for i, (a, b, c, col) in enumerate(R):
    y = 80+i*72; f.box(25, y, 285, 58, a, C[col], 14, bold=1); f.box(330, y, 245, 58, b, "#fff", 13); f.box(595, y, 320, 58, c, C["ok"], 13)
    f.l(311, y+29, 328, y+29, arrow=1); f.l(576, y+29, 593, y+29, arrow=1)
f.box(25, 385, 890, 92, "→ 表示電壓變高　← 表示電壓變低\n最後一道防線是 ECC，但 ECC 很貴。能用便宜方法修的，就不要留給 ECC。\n每一種錯誤「長得不一樣」，所以要先量、建模型，再對症下藥", C["g"], 14)
f.save()

f = Fig("ep10-vref-shift", 940, 400, "分布會移動，參考電壓要跟著走")
for k, (x0, t, d, bad) in enumerate([(20, "剛寫好", 0, 0), (330, "漏電後，VREF 不變", -32, 1), (640, "漏電後，VREF 跟著改", -32, 0)]):
    f.t(x0+140, 70, t, 15, RED if bad else INK, bold=1); y = 240; f.l(x0, y, x0+285, y, arrow=1)
    wd = 130 if k else 110; h = 95 if k else 115
    hump(f, x0+75+d*.4, y, wd, h, BLUE); hump(f, x0+205+d, y, wd, h, RED)
    v = x0+140 if k < 2 else x0+140+d*.7
    if bad: f.p(f"M{x0+108} {y} Q{x0+125} {y-10} {v} {y-46} L{v} {y} Z", RED, 1, "#f1948a"); f.t(x0+140, 290, "塗紅的 cell 讀錯", 13, RED)
    f.l(v, 100, v, y, INK, 2, dash="5 4"); f.t(v, 93, "VREF", 12); f.t(x0+280, y+18, "VTH", 12, GRAY, "end")
    if k == 2: f.t(x0+140, 290, "放在兩個分布的交點，錯最少", 13, GREEN)
f.box(20, 320, 900, 60, "難的是：交點每天都在動。與其讀錯了再重試（慢），不如先在背景量好、預測好（快）", C["g"], 14)
f.save()

f = Fig("ep10-refresh-types", 940, 400, "刷新（FCR）的兩種做法")
f.box(330, 55, 280, 60, "先讀出來，用 ECC 修正錯誤", C["ftl"], 14, bold=1); f.l(400, 116, 235, 148, arrow=1); f.l(540, 116, 705, 148, arrow=1)
f.box(40, 150, 400, 150, "原地補電（in-place reprogramming）\n\n漏電只會讓電壓變低，補電只會變高\n→ 剛好可以原地補回去\n✓ 不用擦除　✗ 會干擾隔壁", C["ok"], 14)
f.box(500, 150, 400, 150, "搬到新的頁（remapping）\n\n寫到另一個空頁，改映射表\n✓ 乾淨，順便清掉干擾的錯誤\n✗ 多花 P/E 次數、比較耗電", C["dram"], 14)
f.box(40, 320, 860, 62, "混合：平常原地補，錯誤累積太多才搬。\n頻率也要調：新的 flash 幾乎不用刷新，愈舊刷愈勤", C["g"], 14)
f.save()

f = Fig("ep10-nac", 940, 440, "鄰居輔助修正（NAC）：先看鄰居的值，再選參考電壓")
y = 235
f.t(235, 70, "全部 cell 一起看", 15, RED, bold=1); f.t(705, 70, "只看「鄰居都是 11」的 cell", 15, GREEN, bold=1)
f.l(20, y, 450, y, arrow=1); f.l(490, y, 920, y, arrow=1); f.l(470, 60, 470, 330, GRAY, 1, dash="4 4")
for c, col in ((130, BLUE), (315, RED)):
    for d in (-45, -15, 15, 45): hump(f, c+d, y, 70, 55, "#bbb", 1.2)
    hump(f, c, y, 215, 115, col)
f.l(222, 100, 222, y, INK, 2, dash="5 4"); f.t(222, 93, "VREF", 12); f.t(222, 270, "分布寬，兩邊幾乎碰到 → 容易錯", 13, GRAY)
hump(f, 600-45, y, 75, 115, BLUE); hump(f, 785-45, y, 75, 115, RED)
f.l(648, 100, 648, y, INK, 2, dash="5 4"); f.t(648, 93, "這群專用的 VREF", 12); f.t(705, 270, "分布窄，中間很空 → 幾乎不會錯", 13, GRAY)
f.box(30, 295, 415, 46, "平常就這樣讀，只讀一次，快", "#fff", 13); f.box(495, 295, 415, 46, "ECC 失敗才用：每種鄰居值各讀一次", "#fff", 13)
f.box(30, 360, 880, 60, "鄰居（上面那條 WL）後寫，寫多高就把你推多少。\n所以知道鄰居的值，就知道自己被推了多少", C["g"], 14)
f.save()

f = Fig("ep10-read-disturb", 940, 420, "讀取干擾：讀第 3 頁，其他頁都被輕輕「寫」了一下")
for i in range(5):
    y = 75+i*44; t = i == 2
    f.box(40, y, 250, 36, f"第 {i+1} 頁" + ("（正在讀）" if t else ""), C["dram"] if t else "#fff", 14, bold=t)
    f.t(305, y+23, "VREAD = 2.5 V" if t else "Vpass = 5 V　← 高電壓，微弱的寫入效果", 13, INK if t else RED, "start")
f.box(610, 75, 300, 95, "讀很多次之後\nVTH 2.4 V → 2.6 V，超過 2.5 V\n第 2 頁的這個 bit 就讀錯了", C["bad"], 14)
f.box(610, 185, 300, 104, "把 Vpass 降 6%\n能忍受的讀取次數變約 1,300 倍\n（但降太多，會擋住別頁的讀取）", C["ok"], 14)
f.box(40, 315, 870, 84, "怎麼知道能降多少？看 ECC 還有多少「沒用到的力氣」。\n剛寫好的資料錯很少，ECC 很閒 → Vpass 可以多降一點。每天重新量一次", C["g"], 14)
f.save()

f = Fig("ep10-3d-layers", 940, 500, "3D NAND 的新問題：中間的層特別容易錯")
W = [30, 60, 150, 215, 170, 130, 120]; cl = ["ok", "ok", "dram", "bad", "bad", "dram", "dram"]
f.t(200, 70, "每一層的錯誤率（示意）", 15, bold=1)
for i, w in enumerate(W): f.box(90, 85+i*32, w, 25, "", C[cl[i]])
f.t(80, 103, "頂層", 12, a="end"); f.t(80, 199, "中間", 12, a="end"); f.t(80, 295, "底層", 12, a="end"); f.t(200, 330, "最差和最好差 21 倍", 14, RED, bold=1)
f.t(500, 70, "普通分組", 15, RED, bold=1); f.t(780, 70, "LI-RAID 分組", 15, GREEN, bold=1)
G = [C["hil"], C["dram"], C["bad"], C["ftl"]]; nm = ["甲", "乙", "丙", "丁"]
for x0, li in ((385, 0), (665, 1)):
    for c in range(4): f.t(x0+30+c*60, 100, f"晶片{c}", 11, GRAY)
    for r in range(4):
        for c in range(4):
            g = (r+c) % 4 if li else r; f.box(x0+5+c*60, 110+r*44, 50, 36, nm[g], G[g], 14)
for r in range(4): f.t(645, 134+r*44, ["層 0", "層 1", "層 2✗", "層 3"][r], 11, RED if r == 2 else GRAY)
f.t(500, 312, "丙組全在最差的那一層\n→ 一起壞，救不回來", 13, RED); f.t(785, 312, "每組只有一頁在最差的層\n→ 壞一頁，用另外三頁算回來", 13, GREEN)
f.box(30, 365, 880, 112, "三招一起用，壽命延長 85%，或 ECC 儲存成本少 79%\nLaVAR：每一層用自己的 VREF\nLI-RAID：好層和壞層混在一組\nReMAR：預測漏電，調整 VREF（3D 剛寫完 3 小時，錯誤就變 10 倍）", C["g"], 14)
f.save()
