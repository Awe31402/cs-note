# The CAN Bus Companion 讀書筆記

《*The CAN Bus Companion — Projects with Arduino Uno & Raspberry Pi*》（Dogan Ibrahim、Ahmet Ibrahim，Elektor，2023，158 頁）的中文導讀筆記。給「嵌入式／Linux 熟、CAN 不熟」的人：CAN 名詞第一次出現就白話解釋，SPI、GPIO、中斷這些直接用。

原書 PDF：[`can-bus-companion.pdf`](can-bus-companion.pdf)。

**規劃 40 篇，一小節一篇**，涵蓋第 1～9 章＋附錄零件表。

> 目前進度：**40 / 40 篇**（全部完成）。

---

## 怎麼讀

| 你想做什麼 | 從哪裡開始 |
| --- | --- |
| 先搞懂車上為什麼要 CAN、跟 LIN／FlexRay 差在哪 | [1.1](notes/ch01/1.1-vehicle-network-systems.md) → [1.3](notes/ch01/1.3-comparison.md) |
| 自己拉一條 CAN 線：終端電阻、長度、電壓量測 | [2.1](notes/ch02/2.1-termination.md) → [2.5](notes/ch02/2.5-node-and-signal-levels.md) |
| 看懂一個 CAN frame 的每個位元 | [3.1](notes/ch03/3.1-data-frame-and-arbitration.md) → [3.1.4](notes/ch03/3.1.4-control-crc-ack-eof.md) |
| 搞懂「沒有位址」的 CAN 怎麼決定誰收 | [4.2](notes/ch04/4.2-data-frame-exchange.md) → [5.2.1](notes/ch05/5.2.1-mcp2515-controller.md) → [6.12](notes/ch06/6.12-masks-and-filters.md) |
| 用 Arduino＋MCP2515 模組做第一個兩節點專案 | [6.2](notes/ch06/6.2-arduino-spi-and-mcp2515-library.md) → [6.3](notes/ch06/6.3-project1-generator-squarer.md) |
| 用中斷收 CAN、不要輪詢 | [6.5](notes/ch06/6.5-project3-interrupts.md) |
| 三個節點、用 ID 分辨是誰送的 | [6.11](notes/ch06/6.11-project9-three-nodes.md) → [6.13](notes/ch06/6.13-project10-three-nodes-buttons.md) |
| 錯誤怎麼偵測、壞節點怎麼自己下線 | [7.2](notes/ch07/7.2-bit-stuffing.md) → [7.4](notes/ch07/7.4-fault-confinement.md) |
| 在匯流排上抓封包（分析儀、自製 sniffer） | [8.2](notes/ch08/8.2-can-bus-analyzers.md) → [8.3](notes/ch08/8.3-project11-sniffer.md) |
| Raspberry Pi 上用 SocketCAN、`can-utils`、python-can | [9.2](notes/ch09/9.2-rpi-setup-and-cansend.md) → [9.5](notes/ch09/9.5-python-can.md) |

---

## 筆記長什麼樣

每篇固定這個結構（完整規範見 [`notes/BRIEF.md`](notes/BRIEF.md)）：

| 區塊 | 內容 |
| --- | --- |
| **開頭（為什麼）** | 1~3 句回答「不這樣做會怎樣」，不放 code |
| **1. 基本概念** | CAN 名詞白話解釋；同類東西 ≥ 4 個用表格 |
| **2. 框架與元件地圖** | 自己畫的 PlantUML 圖（轉 `.png`）＋分層說明＋硬體／程式元件地圖 |
| **3. 總流程** | 縮排流程樹（行尾註解＋編號）＋時序圖或狀態圖 |
| **4. 詳細分析** | 小節標題＝流程樹的一步；每節附**原書英文原文 1~3 句＋頁碼**、加中文註解的程式骨架、一段中文總結 |
| **5. 名詞表** | 本節術語對照 |
| **6. 重點整理** | 3~6 條一句話總結（附一句俗話）＋「所以呢」接下一節 |
| **7. 本章收尾** | 只有每章最後一篇：作者的 Summary（第 7、8 章才有）、附錄 |

---

# 目錄

> 狀態：`[x]` 已完成並附連結；`[ ]` 待寫。頁碼是書本印刷頁碼（PDF 頁＝書本頁）。

### Chapter 1: Automotive Bus Systems（p.10–23）
- [x] [1.1 Overview ＋ 1.2 Vehicle network systems](notes/ch01/1.1-vehicle-network-systems.md)（p.10–15）
- [x] [1.3 Comparison of automotive bus systems](notes/ch01/1.3-comparison.md)（p.15–19）
- [x] [1.4 The basic structure of a CAN bus automotive system](notes/ch01/1.4-basic-structure.md)（p.19–22）
- [x] [1.5–1.8 Advantages, disadvantages, main properties, CANopen](notes/ch01/1.5-pros-cons-properties-canopen.md)（p.22–23）

### Chapter 2: CAN Physical Layer Structure（p.24–35）
- [x] [2.1 Overview ＋ 2.2 CAN bus termination](notes/ch02/2.1-termination.md)（p.24–26）
- [x] [2.3 CAN bus data rate ＋ 2.4 Cable stub length](notes/ch02/2.3-data-rate-and-stubs.md)（p.27–28）
- [x] [2.5 CAN bus node ＋ 2.6 CAN bus signal levels](notes/ch02/2.5-node-and-signal-levels.md)（p.28–31）
- [x] [2.7 CAN connectors](notes/ch02/2.7-connectors.md)（p.31–34）
- [x] [2.8 CAN repeaters ＋ 2.9 CAN PC interface](notes/ch02/2.8-repeaters-and-pc-interface.md)（p.34–35）

### Chapter 3: CAN Bus Frames（p.36–47）
- [x] [3.1 Data Frame（上）：協定特性、SOF、仲裁、RTR](notes/ch03/3.1-data-frame-and-arbitration.md)（p.36–41）
- [x] [3.1.4–3.1.8 Data Frame（下）：Control、Data、CRC、ACK、EOF](notes/ch03/3.1.4-control-crc-ack-eof.md)（p.41–43）
- [x] [3.2 Remote Frame](notes/ch03/3.2-remote-frame.md)（p.44）
- [x] [3.3 Error Frame ＋ 3.4 Overload Frame](notes/ch03/3.3-error-and-overload-frames.md)（p.44–46）
- [x] [3.5 Extended CAN Frames](notes/ch03/3.5-extended-frames.md)（p.46–47）

### Chapter 4: Data Exchange on the CAN Bus（p.48–52）
- [x] [4.1 Overview ＋ 4.2 Data exchange with data frames](notes/ch04/4.2-data-frame-exchange.md)（p.48–51）
- [x] [4.3 Remote frames on the bus](notes/ch04/4.3-remote-frame-exchange.md)（p.51–52）

### Chapter 5: CAN Bus Interface Modules（p.53–58）
- [x] [5.2 MCP2515 CAN bus interface module ＋ 5.2.2 TJA1050](notes/ch05/5.2-mcp2515-module.md)（p.53–55, 58）
- [x] [5.2.1 The MCP2515 CAN controller chip](notes/ch05/5.2.1-mcp2515-controller.md)（p.55–58）

### Chapter 6: Arduino Uno CAN Bus Projects（p.59–116）
- [x] [6.2 Arduino Uno CAN bus interface ＋ MCP2515 函式庫](notes/ch06/6.2-arduino-spi-and-mcp2515-library.md)（p.59–63）
- [x] [6.3 Project 1: Simple Arduino to Arduino CAN bus communication](notes/ch06/6.3-project1-generator-squarer.md)（p.59–67）
- [x] [6.4 Project 2: Pushbutton and LED](notes/ch06/6.4-project2-button-led.md)（p.68–72）
- [x] [6.5 Project 3: Pushbutton and LED with CAN bus interrupts](notes/ch06/6.5-project3-interrupts.md)（p.72–75）
- [x] [6.6 Project 4: Remote temperature alarm](notes/ch06/6.6-project4-temperature-alarm.md)（p.75–79）
- [x] [6.7 Project 5 ＋ 6.8 Project 6: Temperature request（定時／按鈕）](notes/ch06/6.7-project5-6-temperature-request.md)（p.79–85）
- [x] [6.9 Project 7: RGB display with buttons](notes/ch06/6.9-project7-rgb-buttons.md)（p.86–91）
- [x] [6.10 Project 8: Ambient temperature and humidity display on LCD](notes/ch06/6.10-project8-dht11-lcd.md)（p.91–102）
- [x] [6.11 Project 9: CAN bus with 3 nodes](notes/ch06/6.11-project9-three-nodes.md)（p.102–107）
- [x] [6.12 Using acceptance masks and filters](notes/ch06/6.12-masks-and-filters.md)（p.107–109）
- [x] [6.13 Project 10: 3 nodes with pushbuttons](notes/ch06/6.13-project10-three-nodes-buttons.md)（p.109–116）

### Chapter 7: Error Conditions on the CAN Bus（p.117–121）
- [x] [7.1 Overview ＋ 7.2 Bit stuffing](notes/ch07/7.2-bit-stuffing.md)（p.117–118）
- [x] [7.3 CAN Bus error detection](notes/ch07/7.3-error-detection.md)（p.118–119）
- [x] [7.4 CAN bus fault confinement ＋ 7.5 Summary](notes/ch07/7.4-fault-confinement.md)（p.119–121）

### Chapter 8: CAN Bus Analyzers（p.122–134）
- [x] [8.1 Overview ＋ 8.2 CAN Bus analyzers](notes/ch08/8.2-can-bus-analyzers.md)（p.122–129）
- [x] [8.3 Project 11: CAN bus sniffer ＋ 8.4 Summary](notes/ch08/8.3-project11-sniffer.md)（p.129–134）

### Chapter 9: Raspberry Pi CAN Bus Projects（p.135–155）
- [x] [9.2 Project 11: Raspberry Pi – Arduino Uno（接線、SocketCAN、cansend）](notes/ch09/9.2-rpi-setup-and-cansend.md)（p.135–141）
- [x] [9.3 Project 12: Raspberry Pi displaying messages（candump）](notes/ch09/9.3-project12-candump.md)（p.141–143）
- [x] [9.4 Project 13: Controlling LEDs connected to Arduino Uno](notes/ch09/9.4-project13-cansend-leds.md)（p.143–145）
- [x] [9.5 Using Python for CAN bus programs](notes/ch09/9.5-python-can.md)（p.146–147）
- [x] [9.6 Project 14: Controlling LEDs using buttons](notes/ch09/9.6-project14-rpi-buttons.md)（p.147–149）
- [x] [9.7 Project 15: 3 nodes（RPi＋2 Arduino）＋ 附錄零件表](notes/ch09/9.7-project15-three-nodes.md)（p.149–155）

---

## 影片／研討會隨課筆記（`conference/`）

| 影片 | 筆記 | 跟本書的關係 |
| --- | --- | --- |
| [AI CAN Bus Reverse Engineering [Claude Code]](https://youtu.be/jQDqWuL5-nQ)（CSS Electronics，2026，31 分鐘） | [ai-can-reverse-engineering.md](conference/ai-can-reverse-engineering.md) | 書教你「自己定格式」；這支教你從真車的原始框反推別人定的格式（DBC）。接 [8.2](notes/ch08/8.2-can-bus-analyzers.md)、[9.5](notes/ch09/9.5-python-can.md) |
