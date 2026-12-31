---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 9
lecture: Lecture 9
date: 2023 春季學期（投影片未標日期）
video: https://youtu.be/XFktiVADaBo
notes: 投影片 `pns_modern_ssds_spring2023_9th_after_meeting.pdf` pp. 1–37
---

# 第 9 集 · Lecture 9：FLIN——NVMe SSD 裡公平又快的排程 [▶ 影片](https://youtu.be/XFktiVADaBo)

← 上一集：[08](08-cutting-edge-ssd-research.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[10](10-flash-memory-and-ssds-full-lecture.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 9 集
> **講者**：影片中沒有報名字；依口吻與同系列課程推測為 Dr. Mohammad Sadrosadati（FLIN 論文共同作者）
> **來源**：YouTube 錄影逐字稿（36:40，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_9th_after_meeting.pdf` pp. 1–37（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【推算】` 不是逐字稿內容，是依逐字稿或投影片推論、計算出來的
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep09.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：「P&S」聽成 PM's，「FLIN」聽成 the Flea／Flame／Flin，「MQSim」聽成 EQ Sim，「UMass」聽成 Humans，「NAND」聽成 obtain，「preemptive GC」聽成 start work SPGC，「flash transactions」聽成 fresh transactions，「wait-balancing」聽成 rate balancing，「mitigate all four」聽成 let me take it all for。正文一律依投影片還原，不再逐處標註。

> NVMe 讓程式**跳過作業系統**直接跟 SSD 講話，快很多。但作業系統以前負責的**公平**也一起不見了：一個程式可能被另一個程式拖慢幾百倍。這一集講為什麼，以及 **FLIN**（ISCA 2018）怎麼在 SSD 裡把公平找回來。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. 背景：快了，但沒人管公平](#1-背景快了但沒人管公平)
- [2. 量一量：非常不公平](#2-量一量非常不公平)
  - [2.1 怎麼量](#21-怎麼量)
  - [2.2 結果](#22-結果)
- [3. 四種干擾來源](#3-四種干擾來源)
  - [3.1 I/O 量不同](#31-io-量不同)
  - [3.2 存取樣式不同](#32-存取樣式不同)
  - [3.3 讀寫比例不同](#33-讀寫比例不同)
  - [3.4 垃圾回收的量不同](#34-垃圾回收的量不同)
- [4. FLIN：三關排程](#4-flin三關排程)
  - [4.1 第 1 關：公平地插隊](#41-第-1-關公平地插隊)
  - [4.2 第 2 關：看優先權](#42-第-2-關看優先權)
  - [4.3 第 3 關：平衡等待](#43-第-3-關平衡等待)
  - [4.4 成本](#44-成本)
- [5. 評估](#5-評估)
  - [5.1 設定](#51-設定)
  - [5.2 結果](#52-結果)
  - [5.3 為什麼要在 SSD 裡做？](#53-為什麼要在-ssd-裡做)
- [6. 一頁速查表](#6-一頁速查表)
- [7. 與後續集數的連結](#7-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 摘要 | [▶ 01:28](https://youtu.be/XFktiVADaBo?t=88) | p. 2 |
| 背景：SATA 與 NVMe | [▶ 04:19](https://youtu.be/XFktiVADaBo?t=259) | pp. 4–10 |
| 量一量有多不公平 | [▶ 06:30](https://youtu.be/XFktiVADaBo?t=390) | pp. 12–13 |
| 四種干擾來源 | [▶ 09:43](https://youtu.be/XFktiVADaBo?t=583) | pp. 14–23 |
| FLIN 的三關 | [▶ 21:38](https://youtu.be/XFktiVADaBo?t=1298) | pp. 25–28 |
| 評估 | [▶ 26:34](https://youtu.be/XFktiVADaBo?t=1594) | pp. 30–34 |

---

## 1. 背景：快了，但沒人管公平

[▶ 04:19](https://youtu.be/XFktiVADaBo?t=259)（投影片 pp. 9–10）

- **SATA**：每個程式的請求，先由作業系統的 **I/O scheduler** 收集、排隊，再送到 SSD。每秒只有幾千次 I/O
- **NVMe**：每個程式有自己的佇列，直接給 SSD。每秒幾百萬次

作業系統的 scheduler 原本會照顧公平。跳過它之後，**公平機制也不見了**。那 SSD 自己有做嗎？

---

## 2. 量一量：非常不公平

### 2.1 怎麼量

[▶ 06:39](https://youtu.be/XFktiVADaBo?t=399)（投影片 p. 12）**Flow**：一個程式發出的一串 I/O 請求。

$$
\text{Slowdown} = \frac{\text{跟別人一起跑的回應時間}}{\text{自己單獨跑的回應時間}}
$$

$$
\text{Unfairness} = \frac{\text{最大的 slowdown}}{\text{最小的 slowdown}}
\qquad
\text{Fairness} = \frac{1}{\text{Unfairness}}
$$

Fairness 等於 1 最公平（大家被拖慢一樣多），接近 0 最不公平。

【推算】例：A 慢 2 倍，B 慢 10 倍 → Unfairness $= 10 / 2 = 5$，Fairness $= 0.2$。

### 2.2 結果

[▶ 07:57](https://youtu.be/XFktiVADaBo?t=477)（投影片 p. 13）四顆真的資料中心 NVMe SSD，同時跑 `tpcc` 和 `tpce`：

- `tpce` 的 slowdown 有時高達 **600 倍**
- 平均是 2 到 106 倍（看哪顆 SSD）
- `tpcc` 只慢一點點

結論：**現在的 SSD 不提供公平性。**

---

## 3. 四種干擾來源

（投影片 pp. 14–23）用 [MQSim](06-mqsim-ssd-simulator.md) 一個一個找出來。

![四種干擾](figs/ep09-four-sources.png)

實驗方法都一樣：一個固定的 **base flow**，配一個愈來愈兇的 **interfering flow**，看誰被拖慢。

### 3.1 I/O 量不同

[▶ 09:49](https://youtu.be/XFktiVADaBo?t=589)（投影片 pp. 15–16）I/O 量從 16 MB/s 加到 1024 MB/s：flash 動作和傳輸的時間幾乎不變，但**在晶片佇列裡等待的時間**暴增，最後變成大部分。

所以：**量少的 flow 被量多的 flow 拖慢**，因為隊伍被塞滿了。反過來，量多的幾乎沒感覺。

### 3.2 存取樣式不同

[▶ 12:14](https://youtu.be/XFktiVADaBo?t=734)（投影片 pp. 17–19）

- 樣式好的 flow：4 頁分散在 4 顆晶片，**同時讀**，很快
- 樣式差的 flow：好幾頁擠在同一顆晶片，只能排隊

混在一起時，好的 flow 只要有一頁排在後面，**整個請求就要等那一頁**。所以平行度愈好的，愈容易被害到。

實驗：干擾者的隨機程度從 0% 加到 100%，base flow 愈來愈慢，公平性一路下降。

### 3.3 讀寫比例不同

[▶ 15:03](https://youtu.be/XFktiVADaBo?t=903)（投影片 p. 20）排程器通常**讀取優先**，因為讀比較快，而且程式通常在等讀的結果。

但這樣寫入很多的 flow 會一直被插隊。兩個 flow 讀寫比例差愈多，愈不公平。

### 3.4 垃圾回收的量不同

[▶ 16:41](https://youtu.be/XFktiVADaBo?t=1001)（投影片 pp. 21–22）寫得愈多，GC 愈多（[第 7 集](07-garbage-collection.md)）。GC 會擋住**所有人**的請求，包括沒寫什麼的 flow。

實驗比較三種：完全沒有 GC（理想）、一般 GC、可以**被打斷的 GC（preemptive GC）**。有 GC 時公平性明顯變差。

> 口頭與投影片衝突：[▶ 18:57](https://youtu.be/XFktiVADaBo?t=1137) 字幕說兩個 flow 是「100% **read**」，投影片 p. 22 寫「100%-**write**」。這裡談的是寫入引發的 GC，以投影片為準。

---

## 4. FLIN：三關排程

[▶ 21:48](https://youtu.be/XFktiVADaBo?t=1308)（投影片 pp. 25–28）**FLIN**（Flash-Level INterference-aware scheduler）取代 SSD 裡原本的 **TSU**（排程單元）。

![FLIN 三關](figs/ep09-flin-stages.png)

### 4.1 第 1 關：公平地插隊

[▶ 22:49](https://youtu.be/XFktiVADaBo?t=1369)（投影片 p. 26）對付 ① I/O 量、② 存取樣式。每顆晶片的佇列分成兩段：

- 靠**隊頭**：量少的 flow
- 靠**隊尾**：量多的 flow

新請求先看屬於哪一類，放到那一段的最後。接著 [▶ 24:03](https://youtu.be/XFktiVADaBo?t=1443) 估計每個請求被拖慢多少，在**同一段裡**再調整順序，讓被拖慢最多的往前。

### 4.2 第 2 關：看優先權

[▶ 24:34](https://youtu.be/XFktiVADaBo?t=1474)（投影片 p. 27）NVMe 讓主機替每個 flow 設優先權。每種優先權有自己的佇列，用**加權輪流（weighted round robin）**：優先權高的，輪到的次數多。從隊頭各挑出一個讀、一個寫，交給第 3 關。

### 4.3 第 3 關：平衡等待

[▶ 25:30](https://youtu.be/XFktiVADaBo?t=1530)（投影片 p. 28）對付 ③ 讀寫比例、④ GC。

平常讀取先做；但估計寫入被拖慢得比讀取還嚴重時，就換寫入先。GC 的讀寫也在這關一起安排。

細節（怎麼估計 slowdown）課堂沒講，要看論文。

### 4.4 成本

- 只改韌體，**不改硬體**
- 用不到 SSD 內 DRAM 的 **0.06%**
- 最大吞吐量跟原本的排程器一樣

---

## 5. 評估

### 5.1 設定

[▶ 26:34](https://youtu.be/XFktiVADaBo?t=1594)（投影片 pp. 30–31）MQSim，NVMe 1.2，480 GB；8 個通道、每 die 2 個 plane、每 plane 4,096 個 block、每 block 256 頁、每頁 8 KB。40 組工作，每組隨機挑 4 個真實的企業 trace。

【口頭】[▶ 27:11](https://youtu.be/XFktiVADaBo?t=1631) 現在的頁通常是 16 KB；論文是 2018 年的，設定有點舊。

對手：

| 名稱 | 是什麼 |
|---|---|
| **Sprinkler** | 2014 年的高效能 SSD 排程器，只求快 |
| **Sprinkler＋Fairness** | 再加上原本給作業系統用的公平機制 |

### 5.2 結果

（投影片 pp. 32–34）跟對手比：

| | 改善 | 為什麼 |
|---|---|---|
| 公平性 | 平均 **＋70%** | 四種干擾都處理 |
| 效能（weighted speedup） | 平均 **＋47%** | 用到原本閒著的晶片，量少的 flow 變快 |

- 量多的 trace 愈多，差距愈明顯。100% 都是量多的時候，Sprinkler 的公平性幾乎是 0
- **最糟的 slowdown**：對手有程式超過 500 倍；FLIN 沒有任何一個超過 80 倍
- 【口頭】[▶ 32:42](https://youtu.be/XFktiVADaBo?t=1962) 第 1 關對公平性貢獻最大；第 3 關對降低「最糟 slowdown」很重要，因為最糟的情況通常是 GC 造成的

### 5.3 為什麼要在 SSD 裡做？

[▶ 29:16](https://youtu.be/XFktiVADaBo?t=1756) 作業系統看不到 SSD 裡面：不知道哪顆晶片在忙、有沒有在做 GC。SSD 自己排程，什麼都看得到。

所以講者的結論是 [▶ 34:08](https://youtu.be/XFktiVADaBo?t=2048)：跳過作業系統雖然失去了舊的公平機制，但也是機會，可以在 SSD 裡做得更好。

---

## 6. 一頁速查表

| 概念 | 重點 | 關鍵一步 |
|---|---|---|
| NVMe 的副作用 | 跳過 OS → 公平機制也不見 | SSD 要自己排程 |
| Slowdown | 一起跑 ÷ 單獨跑 | 愈小愈好 |
| Fairness | 最小 slowdown ÷ 最大 slowdown | 1 最公平 |
| 干擾 ① 量 | 隊伍被塞滿 | 第 1 關：量少的排前面 |
| 干擾 ② 樣式 | 一頁卡住，整個請求等 | 第 1 關 |
| 干擾 ③ 讀寫 | 讀取一直插隊 | 第 3 關：等太久就換它 |
| 干擾 ④ GC | 別人的垃圾害你等 | 第 3 關 |
| 優先權 | 主機指定 | 第 2 關：加權輪流 |
| 成果 | 公平 ＋70%，效能 ＋47% | 只改韌體，DRAM < 0.06% |

---

## 7. 與後續集數的連結

| 本集觀念 | 在哪裡用到 |
|---|---|
| NVMe、TSU、MQSim | [第 6 集](06-mqsim-ssd-simulator.md) |
| GC 與 noisy neighbor | [第 7 集](07-garbage-collection.md) |
| 通道、晶片、die 的平行度 | [第 1 集](01-ssd-organization-and-nand-basics.md)、[第 3 集](03-advanced-commands-and-address-mapping.md) |
| 完整回顧 | [第 10 集](10-flash-memory-and-ssds-full-lecture.md) |

---

## 附：本集一句話總結

> **NVMe 跳過作業系統換來速度，也丟掉了公平；FLIN 在 SSD 裡用三關排程（量少的先、看優先權、等太久的先），把四種互相拖累都處理掉，結果又公平又快。**

---

*筆記依據 影片中沒有報名字；依口吻與同系列課程推測為 Dr. Mohammad Sadrosadati（FLIN 論文共同作者）「Lecture 9: Fair & High-Perf. Scheduling in NVMe SSDs」錄影逐字稿（英文自動字幕，36:40）與 投影片 `pns_modern_ssds_spring2023_9th_after_meeting.pdf` pp. 1–37 整理。*
