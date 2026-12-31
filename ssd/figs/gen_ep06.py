#!/usr/bin/env python3
"""產生第 06 集的示意圖。用法：python3 gen_ep06.py"""
from figlib import *
f = Fig("ep06-request-latency", 940, 400, "一個 4 KB 讀取要多久？（TLC，MQSim 要模擬每一段）")
S = [("① 放進\nSQ", "< 1 µs", 80, "g"), ("② 經 PCIe\n到 HIL", "< 1 µs", 80, "hil"), ("③ 韌體\n處理", "< 1 µs", 80, "ftl"), ("④ 命令\n送到晶片", "< 1 µs", 80, "fc"), ("⑤ 讀 flash（感測）", "50～110 µs", 330, "bad"), ("⑥ 資料出晶片", "20 µs", 130, "dram"), ("⑦ 經 PCIe\n回主機", "4 µs", 90, "hil")]
x = 35
for n, t, w, c in S:
    f.box(x, 80, w-4, 80, n, C[c], 13, bold=1); f.t(x+w/2-2, 185, t, 14, RED if c in ("bad", "dram") else GRAY, bold=1); x += w
f.l(35, 205, 905, 205, arrow=1); f.t(905, 225, "時間（方塊寬度不照比例）", 12, GRAY, "end")
f.box(35, 245, 870, 56, "⑤ 和 ⑥ 佔了絕大部分。只模擬這兩段，在 TLC 上看起來還可以…", C["g"], 15)
f.box(35, 315, 870, 60, "…但換成很快的記憶體（Z-NAND、3D XPoint），⑤ 只剩約 3 µs，其他段就不能忽略了", C["hil"], 15)
f.save()

f = Fig("ep06-event-engine", 940, 450, "離散事件模擬：時間直接跳到下一件事")
f.t(230, 70, "事件樹（紅黑樹），照完成時間排", 15, BLUE, bold=1)
N = [(230, 120, "10", "ok"), (130, 200, "7", "dram"), (330, 200, "60", "ok"), (270, 280, "25", "ok"), (390, 280, "90", "ok")]
for a, b in [(0, 1), (0, 2), (2, 3), (2, 4)]: f.l(N[a][0], N[a][1]+18, N[b][0], N[b][1]-18, GRAY)
for x, y, t, c in N: f.box(x-42, y-18, 84, 36, "t = "+t, C[c], 14, bold=1)
f.t(130, 240, "最小的\n下一個執行", 12, RED)
for i, (t, c) in enumerate([("① 拿出時間最小的事件", "dram"), ("② 模擬時鐘直接跳到那個時間", "ftl"), ("③ 執行回呼 Execute_simulator_event()", "ok"), ("④ 回呼裡再登記新事件\nRegister_sim_event(現在＋要花的時間, …)", "hil"), ("⑤ 刪掉這個事件，回到 ①", "g")]):
    f.box(500, 60+i*58, 400, 48, t, C[c], 14)
    if i < 4: f.l(700, 108+i*58, 700, 117+i*58, arrow=1)
f.box(40, 370, 860, 56, "例：現在 t=5，開始傳資料，要 5 個單位 → 插入 <10, 回呼>。\n中間沒事發生的時間不用一步一步走，所以模擬很快", C["g"], 14)
f.save()

f = Fig("ep06-code-flow", 940, 330, "一個請求在 MQSim 程式裡走過的路")
S = [("Host", "產生請求\ntrace 或合成", "src/host", "g"), ("Data Cache\nManager", "process_new_\nuser_requests()", "src/ssd", "dram"), ("Address\nMapping Unit", "translate_lpa_to_\nppa_and_dispatch()", "src/ssd", "ftl"), ("TSU\n排程", "Schedule()", "src/ssd", "ftl"), ("Flash\nController", "send_command_\nto_chip()", "src/ssd", "fc"), ("NVM Chip", "die／plane／\nblock／page", "src/nvm_chip", "nand")]
for i, (a, b, d, c) in enumerate(S):
    x = 20+i*152; f.box(x, 70, 136, 60, a, C[c], 14, bold=1); f.t(x+68, 160, b, 12, BLUE); f.t(x+68, 212, d, 12, GRAY)
    if i < 5: f.l(x+137, 100, x+151, 100, arrow=1)
f.box(20, 240, 900, 64, "src/sim 是模擬引擎，在下面推動所有元件。\n要改某個行為，先找那一格的函式", C["g"], 14)
f.save()
