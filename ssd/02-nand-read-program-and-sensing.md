---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 2
lecture: Lecture 2
date: 2023-03-24
video: https://youtu.be/sEs4MMQZqv4
notes: 投影片 `pns_modern_ssds_spring2023_3rd_after_meeting.pdf` pp. 1–51
---

# 第 2 集 · Lecture 2：NAND flash 的寫入（ISPP）、讀取（SLC／TLC）與感測電路 [▶ 影片](https://youtu.be/sEs4MMQZqv4)

← 上一集：[01](01-ssd-organization-and-nand-basics.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[03](03-advanced-commands-and-address-mapping.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 2 集
> **講者**：Dr. Mohammad Sadrosadati
> **來源**：YouTube 錄影逐字稿（42:32，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_3rd_after_meeting.pdf` pp. 1–51（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【推算】` 不是逐字稿內容，是依逐字稿或投影片推論、計算出來的
> - `⚠️ 逐字稿缺字` 字幕聽錯或掉字；寫出原字幕與修正
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep02.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：自動字幕把「NAND flash」聽成 net flash／nand flex，「program」聽成 flag／reprogram，「bitline」聽成 business／Baseline，「wordline」聽成 outline，「CSB」聽成 CSV／CSP，「LSB／MSB」聽成 LSP／MSP，「XOR」聽成 explore／export，「latching circuitry」聽成 legendary circuit，「sensing circuitry」聽成 sensing secretary，「inverse read」聽成 inversities，「TLC」聽成 TSC／TSE。正文一律依投影片還原，不再逐處標註。

> 上一集講晶片長什麼樣子，這一集講**怎麼動它**。三個重點：**寫入不能一次到位，要一小步一小步推（ISPP）**；**一顆 cell 存多個 bit 時，讀一頁要感測好幾次**；最後看晶片裡的感測電路，怎麼把「有沒有電流」變成 0 和 1。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. $V_{\text{TH}}$ 是一群，不是一個值](#1-v_textth-是一群不是一個值)
  - [1.1 為什麼是分布](#11-為什麼是分布)
  - [1.2 存愈多 bit，山跟山愈擠](#12-存愈多-bit山跟山愈擠)
  - [1.3 時間一久，山會移動，還會變胖](#13-時間一久山會移動還會變胖)
  - [1.4 取捨](#14-取捨)
- [2. 寫入一頁](#2-寫入一頁)
  - [2.1 兩個方向的控制](#21-兩個方向的控制)
  - [2.2 問題：一次大電壓，結果很難看](#22-問題一次大電壓結果很難看)
  - [2.3 解法：ISPP](#23-解法ispp)
  - [2.4 TLC 的寫入](#24-tlc-的寫入)
- [3. 讀取一頁：SLC](#3-讀取一頁slc)
- [4. 讀取一頁：TLC](#4-讀取一頁tlc)
  - [4.1 先找出「會翻轉」的界線](#41-先找出會翻轉的界線)
  - [4.2 每個界線讀一次，再 XOR](#42-每個界線讀一次再-xor)
  - [4.3 為什麼 XOR 會對](#43-為什麼-xor-會對)
- [5. 編碼方式影響讀取延遲](#5-編碼方式影響讀取延遲)
- [6. 感測電路](#6-感測電路)
  - [6.1 三個步驟](#61-三個步驟)
  - [6.2 Latch 怎麼記下結果](#62-latch-怎麼記下結果)
  - [6.3 反向讀取：免費的 NOT](#63-反向讀取免費的-not)
  - [6.4 預告：在 flash 裡做運算](#64-預告在-flash-裡做運算)
- [7. 一頁速查表](#7-一頁速查表)
- [8. 與後續集數的連結](#8-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 複習：flash cell | [▶ 02:31](https://youtu.be/sEs4MMQZqv4?t=151) | pp. 5–8 |
| $V_{\text{TH}}$ 分布 | [▶ 05:57](https://youtu.be/sEs4MMQZqv4?t=357) | pp. 9–11 |
| 寫入一頁、ISPP | [▶ 12:04](https://youtu.be/sEs4MMQZqv4?t=724) | pp. 12–22 |
| 讀取一頁：SLC | [▶ 20:18](https://youtu.be/sEs4MMQZqv4?t=1218) | pp. 23–25 |
| 讀取一頁：TLC | [▶ 22:29](https://youtu.be/sEs4MMQZqv4?t=1349) | pp. 26–32 |
| 編碼方式影響讀取延遲 | [▶ 26:20](https://youtu.be/sEs4MMQZqv4?t=1580) | pp. 33–36 |
| 感測電路 | [▶ 31:07](https://youtu.be/sEs4MMQZqv4?t=1867) | pp. 38–47 |

（一開始宣傳一場研討會，日期投影片與口頭有更正，跟課程內容無關，略過。）

### 上一集的重點，一分鐘複習

[▶ 02:31](https://youtu.be/sEs4MMQZqv4?t=151) flash cell 是多了「浮動閘極」的電晶體。關住的電子愈多，**門檻電壓 $V_{\text{TH}}$** 愈高。

- 寫入（program）：電子進去，$V_{\text{TH}}$ 變高，代表 `0`
- 擦除（erase）：電子出來，$V_{\text{TH}}$ 變低，代表 `1`
- 判讀：加參考電壓 $V_{\text{REF}}$，導通 → `1`，不導通 → `0`

---

## 1. $V_{\text{TH}}$ 是一群，不是一個值

### 1.1 為什麼是分布

[▶ 05:57](https://youtu.be/sEs4MMQZqv4?t=357)（投影片 p. 9）把一整頁（或整個 block）寫好後，每顆 cell 的 $V_{\text{TH}}$ **不會剛好一樣**，而是分散成一座小山。圖的意思是：橫軸是電壓 $x$，縱軸是「有幾顆 cell 的 $V_{\text{TH}} = x$」。

[▶ 06:59](https://youtu.be/sEs4MMQZqv4?t=419) 原因是**製程變異（process variation）**：每顆 cell 天生有點不同，有的容易寫、有的難寫。

### 1.2 存愈多 bit，山跟山愈擠

[▶ 08:07](https://youtu.be/sEs4MMQZqv4?t=487)（投影片 p. 10）要存 $m$ 個 bit，就要在同一個電壓範圍裡塞 $2^m$ 座山。以 TLC（3 bit）為例：8 個狀態（E、P1～P7），需要 7 個參考電壓（$V_{\text{REF0}}$～$V_{\text{REF6}}$）來分。

整個電壓範圍的寬度是固定的，所以：

1. 每座山要**更窄**
2. 相鄰的山之間要留**安全間隔（margin）**

> 註：投影片標題寫「MLC」，畫的是 3 bit、8 個狀態。這裡的 MLC 是「多階 cell」的總稱，課堂上直接稱為 TLC。

### 1.3 時間一久，山會移動，還會變胖

[▶ 10:24](https://youtu.be/sEs4MMQZqv4?t=624)（投影片 p. 11）寫完之後，$V_{\text{TH}}$ 會隨時間變化：

- **位移（shift）**：電子漏掉，整座山往低電壓移
- **變寬（widen）** [▶ 10:57](https://youtu.be/sEs4MMQZqv4?t=657)：每顆 cell 漏的速度不同，山就變胖

**哪個比較麻煩？變寬。** 如果只是位移，把 $V_{\text{REF}}$ 跟著移就好。但山變胖後，相鄰兩座山會**重疊**，不管 $V_{\text{REF}}$ 放哪裡都會有 cell 被讀錯。

### 1.4 取捨

[▶ 11:06](https://youtu.be/sEs4MMQZqv4?t=666)

| | SLC | TLC／QLC |
|---|---|---|
| 容量 | 低 | 高 |
| 可靠度、耐用度 | 高 | 低（間隔小） |
| 效能 | 高 | 低（讀一頁要感測較多次，見[第 4 節](#4-讀取一頁tlc)） |

兩種 SSD 市面上都有。

---

## 2. 寫入一頁

### 2.1 兩個方向的控制

[▶ 12:04](https://youtu.be/sEs4MMQZqv4?t=724)（投影片 pp. 12–15）flash 是格子狀的：橫的是 wordline（WL），直的是 bitline（BL）。寫入一頁要同時控制兩邊。

**橫的（WL）：選哪一頁**

| 線 | 電壓 | 目的 |
|---|---|---|
| 目標 WL | $V_{\text{PROG}}$（很高，例如 20 V） | 把電子推進去 |
| 其他 WL | $V_{\text{PASS}}$ | 不管存什麼都導通，當電阻用 |
| SSL、GSL | $V_{\text{CC}}$ | 打開選擇電晶體，把這個 block 接上 bitline |

> 口頭與投影片的小差異：[▶ 12:04](https://youtu.be/sEs4MMQZqv4?t=724) 講者一開始說對目標頁加「reference voltage」，後面改說加寫入電壓；投影片 p. 13 是 $V_{\text{PROG}}$。

**直的（BL）：這一頁裡哪些 cell 要寫** [▶ 13:36](https://youtu.be/sEs4MMQZqv4?t=816)

擦除後全部都是 `1`，所以**只有要存 `0` 的 cell 才需要寫**，要存 `1` 的要「保持不動」：

- 要寫 `0`：BL 接 **GND**
- 要保持 `1`：BL 接 **$V_{\text{CC}}$** → **抑制（inhibit）**寫入

### 2.2 問題：一次大電壓，結果很難看

[▶ 16:00](https://youtu.be/sEs4MMQZqv4?t=960)（投影片 p. 18）如果直接加一次最高電壓，cell 會散得很開：

- **好寫的 cell** 一下就衝過 $V_{\text{REF}}$
- **難寫的 cell** 還在原地，需要更久或更高的電壓

### 2.3 解法：ISPP

[▶ 16:27](https://youtu.be/sEs4MMQZqv4?t=987)（投影片 pp. 19–22）**增量步進脈衝寫入（Incremental Step-Pulse Programming, ISPP）**：

![ISPP 的步驟](figs/ep02-ispp.png)

1. 加一個較低的脈衝 $V_{\text{PROG0}}$
2. **驗證（verify）** [▶ 17:11](https://youtu.be/sEs4MMQZqv4?t=1031)：把資料讀出來，看哪些 cell 已經到位
3. 已到位的 cell：BL 改接 $V_{\text{CC}}$，**之後不再推它**
4. 對剩下的 cell 加更高的 $V_{\text{PROG1}}$
5. 重複，直到全部到位

【推算】這也解釋了為什麼**寫入比讀取慢很多**：一次寫入裡面，包含很多輪「加脈衝＋讀出來驗證」。

### 2.4 TLC 的寫入

[▶ 18:33](https://youtu.be/sEs4MMQZqv4?t=1113) 上面都用 SLC 講。TLC 的原理一樣，只是目標狀態變多、要求更精準，步進要更細，更難做。課堂沒有細講。

[▶ 19:30](https://youtu.be/sEs4MMQZqv4?t=1170) TLC 一條 WL 有**三個 page**，每一顆 cell 的三個 bit 分屬不同 page：

- **MSB**（most significant bit，最高位）→ 一個 page
- **CSB**（central significant bit，中間位）→ 一個 page
- **LSB**（least significant bit，最低位）→ 一個 page

---

## 3. 讀取一頁：SLC

[▶ 20:18](https://youtu.be/sEs4MMQZqv4?t=1218)（投影片 pp. 23–25）

1. **WL 控制**：目標 WL 加 $V_{\text{REF}}$，其他 WL 加 $V_{\text{PASS}}$
2. **BL 控制**：把所有 BL 充到 $V_{\text{CC}}$
3. **感測電流**：
   - 沒電流 → cell 不導通 → $V_{\text{TH}} > V_{\text{REF}}$ → `0`
   - 有電流 → cell 導通 → $V_{\text{TH}} < V_{\text{REF}}$ → `1`

---

## 4. 讀取一頁：TLC

### 4.1 先找出「會翻轉」的界線

[▶ 22:29](https://youtu.be/sEs4MMQZqv4?t=1349)（投影片 pp. 26–32）假設要讀 **CSB**。從低電壓走到高電壓，看相鄰兩個狀態的 CSB 有沒有變：

| 狀態 | E | P1 | P2 | P3 | P4 | P5 | P6 | P7 |
|---|---|---|---|---|---|---|---|---|
| 編碼（MSB CSB LSB） | 111 | 110 | 100 | 000 | 010 | 011 | 001 | 101 |
| CSB | 1 | 1 | 0 | 0 | 1 | 1 | 0 | 0 |

[▶ 23:21](https://youtu.be/sEs4MMQZqv4?t=1401) CSB 在 P1/P2、P3/P4、P5/P6 之間翻轉，也就是 $V_{\text{REF1}}$、$V_{\text{REF3}}$、$V_{\text{REF5}}$。其他界線不用管，因為 CSB 在那裡沒變。

### 4.2 每個界線讀一次，再 XOR

![TLC 讀 CSB](figs/ep02-tlc-csb-read.png)

**只讀一次不夠。** 用存 `000`（P3）的 cell 看：

| 感測電壓 | 比較 | 結果 |
|---|---|---|
| $V_{\text{REF5}}$ | $V_{\text{TH}}$ 較低 | 1 |
| $V_{\text{REF3}}$ | $V_{\text{TH}}$ 較低 | 1 |
| $V_{\text{REF1}}$ | $V_{\text{TH}}$ 較高 | 0 |

$$
1 \oplus 1 \oplus 0 = 0 \quad\text{（CSB 正確答案就是 0）}
$$

> ⚠️ 逐字稿缺字：[▶ 24:28](https://youtu.be/sEs4MMQZqv4?t=1468) 講到 `000` 這顆用 $V_{\text{REF5}}$ 讀到 1 時，原字幕說「this is wrong, right, we need to read **one** here」。`000` 的 CSB 是 0，應為「we need to read **zero** here」。
>
> 投影片 p. 32 右邊代表 `0` 的方塊寫「$V_{\text{TH}} < V_{\text{REF}}$」，依電路與 p. 25，應為「$V_{\text{TH}} > V_{\text{REF}}$」。

### 4.3 為什麼 XOR 會對

[▶ 25:45](https://youtu.be/sEs4MMQZqv4?t=1545) 講者說這件事可以證明，留作作業。

以下**不是逐字稿內容**，是【推算】的證明：

1. 一次感測的結果是 1，當且僅當 $V_{\text{TH}} < V_{\text{REF}}$。
2. 所以 XOR 的結果，就是「在這顆 cell **上方**的翻轉界線有幾個」的奇偶：奇數個 → 1，偶數個 → 0。
3. 最高的狀態 P7 上方有 0 個界線，XOR ＝ 0，而 P7 的 CSB 正是 0。✓
4. 從 P7 往低處走，每跨過一個翻轉界線，CSB 會翻一次，XOR 也剛好多一個 1、翻一次。兩者同步，所以永遠相等。∎

**同樣的推論也說明一個細節**：如果最高狀態的那個 bit 是 1（例如這個編碼的 MSB、LSB，P7 ＝ `101`），XOR 出來會剛好相反，要再反相一次。課堂只說「這個編碼的 CSB」用 XOR 就對，沒有提到其他 bit。

---

## 5. 編碼方式影響讀取延遲

[▶ 26:20](https://youtu.be/sEs4MMQZqv4?t=1580)（投影片 pp. 33–36）一個 bit 翻轉幾次，就要感測幾次；感測次數愈多，讀得愈慢。

![兩種編碼的感測次數](figs/ep02-encoding-tradeoff.png)

| | MSB | CSB | LSB | 特色 |
|---|---|---|---|---|
| 編碼 A | 2 | 3 | 2 | 平均 |
| 編碼 B | **1** | 2 | **4** | MSB 跟 SLC 一樣快，LSB 很慢 |

（MSB、LSB 的次數課堂有講；編碼 B 的 CSB 是【推算】，依投影片的編碼表數出來的。）

[▶ 29:03](https://youtu.be/sEs4MMQZqv4?t=1743) 沒有「最好」的編碼，不同廠商用不同的。[▶ 30:13](https://youtu.be/sEs4MMQZqv4?t=1813) 【口頭】編碼 B 的 MSB page 特別快，可以**當快取用**：常用的資料放 MSB page，少用的放 LSB page。講者說這是有趣的研究方向。

【推算】不管怎麼編，三種 page 的感測次數加起來都是 $2+3+2 = 1+2+4 = 7$。因為相鄰狀態只差一個 bit（這兩個編碼都是），7 個界線剛好每個翻一次，只是分給誰的問題。

---

## 6. 感測電路

### 6.1 三個步驟

[▶ 31:07](https://youtu.be/sEs4MMQZqv4?t=1867)（投影片 p. 38）

![讀取三步驟與 latch](figs/ep02-sensing-steps.png)

元件先認識一下：

- **$M_{\text{PRE}}$**：預充電用的開關
- **$C_{\text{SO}}$**（sense-out 電容）：暫時存電，用「電還在不在」判斷結果
- **Latch（閂鎖）**：兩個反相器互相接，能記住 1 個 bit。輸出是 OUT 和 $\overline{\text{OUT}}$
- **$M_1$、$M_2$**：分別接 $\overline{\text{OUT}}$ 和 OUT。兩條路都再經過一顆**由 SO 控制的電晶體**才到地

| 步驟 | 做什麼 |
|---|---|
| ① **Precharge** [▶ 32:03](https://youtu.be/sEs4MMQZqv4?t=1923) | 打開 $M_{\text{PRE}}$，把 BL 和 $C_{\text{SO}}$ 充到 $V_{\text{PRE}}$ |
| ② **Evaluation** [▶ 32:36](https://youtu.be/sEs4MMQZqv4?t=1956) | 關掉 $M_{\text{PRE}}$，啟用 latch，看 $C_{\text{SO}}$ 的電有沒有從 string 流走 |
| ③ **Discharge** [▶ 33:38](https://youtu.be/sEs4MMQZqv4?t=2018) | BL 放電，關掉 latch，回到初始狀態 |

### 6.2 Latch 怎麼記下結果

**初始化（在判斷之前）** [▶ 34:07](https://youtu.be/sEs4MMQZqv4?t=2047)（投影片 p. 45）：$C_{\text{SO}}$ 已充電，所以 SO 控制的電晶體是開的。這時打開 $M_1$，$\overline{\text{OUT}}$ 就通到地：

$$
V_{\overline{\text{OUT}}} = 0,\qquad V_{\text{OUT}} = 1
$$

**判斷** [▶ 36:21](https://youtu.be/sEs4MMQZqv4?t=2181)（投影片 p. 46）：關掉 $M_{\text{PRE}}$ 和 $M_1$，打開 $M_2$。

| | 擦除的 cell（$V_{\text{TH}} \le V_{\text{REF}}$） | 寫入的 cell（$V_{\text{TH}} > V_{\text{REF}}$） |
|---|---|---|
| string | 導通 | 不通 |
| $C_{\text{SO}}$ | 放電，SO：1 → 0 | 留著，SO：1 → 1 |
| SO 控制的電晶體 | 關 | 開 |
| OUT 到地的路 | 斷 | 通（經 $M_2$） |
| $V_{\text{OUT}}$ | 維持 **1** | 變成 **0** |

讀出來的值，剛好就是我們的編碼。

### 6.3 反向讀取：免費的 NOT

[▶ 38:50](https://youtu.be/sEs4MMQZqv4?t=2330)（投影片 p. 47）只要把 $M_1$、$M_2$ 的**順序對調**，讀出來就是相反的值：

1. Precharge 時打開 $M_2$
2. Evaluation 時關掉 $M_2$、打開 $M_1$

講者把驗證留作作業。以下是【推算】：

- 初始化：$M_2$ 開，OUT 通到地 → $V_{\text{OUT}} = 0$
- 擦除的 cell（存 1）：SO 變 0，路斷了，OUT 維持 **0**
- 寫入的 cell（存 0）：SO 維持 1，$\overline{\text{OUT}}$ 經 $M_1$ 通到地 → $V_{\text{OUT}}$ 變 **1**

存 1 讀到 0，存 0 讀到 1。✓（[第 4 集](04-flash-cosmos-in-flash-bitwise.md)投影片的備用頁 pp. 93–94 畫出了同樣的結果。）

> 投影片 p. 47 圖上標的數值（OUT：1 → 1、1 → 0）跟 p. 46 正常讀取的一模一樣，跟「反向讀取」的文字說明對不起來，看起來是沿用舊圖。這裡依文字說明的開關順序推導。

### 6.4 預告：在 flash 裡做運算

[▶ 40:13](https://youtu.be/sEs4MMQZqv4?t=2413)（投影片 p. 48）既然反向讀取就是 NOT，那**同時感測多條 WL** 呢？講者預告 **Flash-Cosmos**（MICRO 2022）：

- 同時感測多條 WL，會自然得到 AND 或 OR [▶ 40:54](https://youtu.be/sEs4MMQZqv4?t=2454)，看這些 WL 是在同一個 block 裡，還是在不同 block
- 配上反向讀取的 NOT，就能組出 NAND、NOR、XOR、XNOR

下一次會有專門一堂課（[第 4 集](04-flash-cosmos-in-flash-bitwise.md)）。

---

## 7. 一頁速查表

| 概念 | 重點 | 關鍵一步 |
|---|---|---|
| $V_{\text{TH}}$ 分布 | 一群 cell 是一座山 | 製程變異 |
| 存 $m$ bit | $2^m$ 個狀態、$2^m - 1$ 個 $V_{\text{REF}}$ | 範圍固定 → 間隔變小 → 可靠度下降 |
| 位移 vs 變寬 | 變寬才麻煩 | 山重疊，移動 $V_{\text{REF}}$ 救不了 |
| 寫入：WL | 目標 $V_{\text{PROG}}$，其他 $V_{\text{PASS}}$ | |
| 寫入：BL | 寫 `0` 接 GND；保持 `1` 接 $V_{\text{CC}}$ | 擦除後本來就是 `1` |
| ISPP | 脈衝 → 驗證 → 抑制到位的 → 加電壓 | 處理好寫／難寫的差異 |
| TLC 讀某個 bit | 在它翻轉的每個 $V_{\text{REF}}$ 感測，再 XOR | 結果＝上方翻轉界線數的奇偶 |
| 感測次數 | ＝該 bit 的翻轉次數 | A：2-3-2；B：1-2-4 |
| 感測電路 | Precharge → Evaluation → Discharge | 看 $C_{\text{SO}}$ 的電在不在 |
| 反向讀取 | 對調 $M_1$、$M_2$ 的順序 | 初始值與拉低的那一邊都對調 |

---

## 8. 與後續集數的連結

| 本集觀念 | 後面在哪裡用到 |
|---|---|
| 讀取、寫入的延遲差距 | [第 3 集](03-advanced-commands-and-address-mapping.md)：各種加速指令 |
| 同時感測多條 WL、反向讀取 | [第 4 集](04-flash-cosmos-in-flash-bitwise.md)：Flash-Cosmos |
| $V_{\text{TH}}$ 位移、調整 $V_{\text{REF}}$ | [第 8 集](08-cutting-edge-ssd-research.md)：read-retry |

---

## 附：本集一句話總結

> **寫入靠 ISPP 一小步一小步推到位；讀取是在「bit 會翻轉的界線」各感測一次再 XOR，所以一顆 cell 存愈多 bit，愈慢也愈容易錯。**

---

*筆記依據 Dr. Mohammad Sadrosadati「Lecture 2: NAND Flash Read/Write Operations」錄影逐字稿（英文自動字幕，42:32）與 投影片 `pns_modern_ssds_spring2023_3rd_after_meeting.pdf` pp. 1–51 整理。*
