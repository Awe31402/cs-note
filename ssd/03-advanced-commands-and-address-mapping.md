---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 3
lecture: Lecture 3
date: 2023-03-31
video: https://youtu.be/hUbSU_QxQDk
notes: 投影片 `pns_modern_ssds_spring2023_4th_after_meeting.pdf` pp. 1–56
---

# 第 3 集 · Lecture 3：進階 flash 指令、位址對照與垃圾回收入門 [▶ 影片](https://youtu.be/hUbSU_QxQDk)

← 上一集：[02](02-nand-read-program-and-sensing.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[04](04-flash-cosmos-in-flash-bitwise.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 3 集
> **講者**：Dr. Mohammad Sadrosadati
> **來源**：YouTube 錄影逐字稿（57:32，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_4th_after_meeting.pdf` pp. 1–56（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【講義補充】` 投影片有、課堂沒細講
> - `【推算】` 不是逐字稿內容，是依逐字稿或投影片推論、計算出來的
> - `⚠️ 逐字稿缺字` 字幕聽錯或掉字；寫出原字幕與修正
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep03.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：自動字幕把「advanced NAND flash commands」聽成 comments，「read／write latency」的 write 常聽成 right，「bandwidth」聽成 bandits／pandas／appendix，「IOPS」聽成 iops／audio rate（I/O rate），「internal parallelism」聽成 parallelics，「CACHE READ」聽成 cache street，「free pages」聽成 three pages，「TRIM」聽成 stream，「erase」聽成 arrays，「greedy」聽成 3D／Greater evicting，「obsolete」聽成 opposite，「DFTL」聽成 dftn，「sub-page sensing」聽成 surface sensing，「open block」聽成 open log。正文一律依投影片還原，不再逐處標註。

> 上一集的結論是：單一顆晶片寫入很慢。但市售 SSD 明明很快。這一集前半講**怎麼把慢晶片變成快 SSD**（進階指令），後半用一個 20 頁的迷你 SSD，把**位址對照 → 異地更新 → 垃圾回收**完整走一遍。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. 效能怎麼衡量](#1-效能怎麼衡量)
- [2. 單顆晶片有多慢](#2-單顆晶片有多慢)
  - [2.1 基本參數](#21-基本參數)
  - [2.2 一筆讀寫的總延遲](#22-一筆讀寫的總延遲)
  - [2.3 頻寬對不起來？](#23-頻寬對不起來)
- [3. 小讀取：只要 4 KiB，別讀 16 KiB](#3-小讀取只要-4-kib別讀-16-kib)
- [4. CACHE READ：把連續讀取變成流水線](#4-cache-read把連續讀取變成流水線)
- [5. Multi-plane 操作：好幾個 plane 一起動](#5-multi-plane-操作好幾個-plane-一起動)
- [6. 寫入／擦除暫停：讓讀取插隊](#6-寫入擦除暫停讓讀取插隊)
- [7. 位址對照：用一顆迷你 SSD 走一遍](#7-位址對照用一顆迷你-ssd-走一遍)
  - [7.1 FTL 的工作](#71-ftl-的工作)
  - [7.2 迷你 SSD 的設定](#72-迷你-ssd-的設定)
  - [7.3 寫入：一頁，然後 12 頁](#73-寫入一頁然後-12-頁)
  - [7.4 為什麼一定要有表](#74-為什麼一定要有表)
  - [7.5 更新](#75-更新)
- [8. 垃圾回收（GC）](#8-垃圾回收gc)
  - [8.1 做法](#81-做法)
  - [8.2 問題：FTL 怎麼知道 PPA 12 是誰的？](#82-問題ftl-怎麼知道-ppa-12-是誰的)
  - [8.3 不急著擦：lazy erase](#83-不急著擦lazy-erase)
  - [8.4 GC 有多貴](#84-gc-有多貴)
  - [8.5 對使用者的影響](#85-對使用者的影響)
  - [8.6 怎麼緩解](#86-怎麼緩解)
- [9. 延伸閱讀：DFTL](#9-延伸閱讀dftl)
- [10. 一頁速查表](#10-一頁速查表)
- [11. 與後續集數的連結](#11-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 效能怎麼衡量 | [▶ 02:39](https://youtu.be/hUbSU_QxQDk?t=159) | p. 4 |
| 單顆晶片的延遲與頻寬 | [▶ 05:39](https://youtu.be/hUbSU_QxQDk?t=339) | pp. 5–8 |
| 小讀取的最佳化 | [▶ 13:56](https://youtu.be/hUbSU_QxQDk?t=836) | p. 9 |
| CACHE READ | [▶ 16:13](https://youtu.be/hUbSU_QxQDk?t=973) | pp. 10–12 |
| Multi-plane 操作 | [▶ 19:40](https://youtu.be/hUbSU_QxQDk?t=1180) | pp. 13–14 |
| 寫入／擦除暫停 | [▶ 24:17](https://youtu.be/hUbSU_QxQDk?t=1457) | pp. 15–16 |
| 位址對照 | [▶ 31:41](https://youtu.be/hUbSU_QxQDk?t=1901) | pp. 19–41 |
| 垃圾回收 | [▶ 39:39](https://youtu.be/hUbSU_QxQDk?t=2379) | pp. 42–53 |

---

## 1. 效能怎麼衡量

[▶ 02:39](https://youtu.be/hUbSU_QxQDk?t=159)（投影片 p. 4，例子是 Samsung SSD 980）

| 指標 | 意思 | SSD | HDD |
|---|---|---|---|
| **延遲（latency）** | 一筆請求要等多久 | 4 KiB 讀 67 µs、寫 47 µs | 5–8 ms |
| **吞吐量（throughput）** | 每秒處理幾筆，單位 IOPS | 隨機讀 500K、隨機寫 480K | 約 1K |
| **頻寬（bandwidth）** | 每秒搬多少資料 | 循序讀 3,500 MB/s、寫 3,000 MB/s | 約 100 MB/s |

> HDD 延遲：字幕是「1 to 8 milliseconds」，投影片寫 5～8 ms。

[▶ 04:20](https://youtu.be/hUbSU_QxQDk?t=260) IOPS 只數「幾筆」，而每筆大小可以不同，所以頻寬比較能反映搬了多少資料。

**奇怪的地方**：[▶ 03:06](https://youtu.be/hUbSU_QxQDk?t=186) flash 寫入明明比讀取慢，為什麼 SSD 的平均寫入延遲（47 µs）反而比讀取（67 µs）短？因為寫入大多只寫到**寫入緩衝**就先回報完成了。

---

## 2. 單顆晶片有多慢

### 2.1 基本參數

[▶ 05:39](https://youtu.be/hUbSU_QxQDk?t=339)（投影片 p. 5）

| 符號 | 意思 | 3D TLC 的例子 |
|---|---|---|
| $t_R$ | 感測：從 cell 讀到晶片裡的 page buffer | 50–100 µs |
| $t_{\text{PROG}}$ | 寫入：從 page buffer 寫進 cell | 700–1000 µs |
| $t_{\text{BERS}}$ | 擦除一個 block | 3–5 ms |
| $t_{\text{DMA}}$ | 把一頁在晶片和控制器之間傳輸 | 16 µs |

**$t_{\text{DMA}}$ 怎麼算** [▶ 07:51](https://youtu.be/hUbSU_QxQDk?t=471)：每支 I/O 腳位 1 Gb/s，共 8 支，所以每 1 ns 傳 1 byte：

$$
t_{\text{DMA}} = \frac{16\ \text{KiB}}{1\ \text{B/ns}} = 16{,}384\ \text{ns} \approx 16\ \mu\text{s}
$$

### 2.2 一筆讀寫的總延遲

[▶ 09:07](https://youtu.be/hUbSU_QxQDk?t=547)（投影片 pp. 6–7）

![讀寫延遲的組成](figs/ep03-latency-breakdown.png)

**讀取**：下指令 → 感測 → 傳輸 → ECC 解碼 → 解隨機化

$$
t_{\text{read}} = \left(t_{\text{CMD}}\right) + t_R + t_{\text{DMA}} + t_{\text{ECC,dec}} + \left(t_{\text{RND}}\right) = 100 + 16 + 20 = 136\ \mu\text{s}
$$

**寫入**：隨機化 → ECC 編碼 → 下指令 → 傳輸 → 寫入

$$
t_{\text{write}} = \left(t_{\text{RND}}\right) + t_{\text{ECC,enc}} + \left(t_{\text{CMD}}\right) + t_{\text{DMA}} + t_{\text{PROG}} = 20 + 16 + 700 = 736\ \mu\text{s}
$$

（括號內的項太小，忽略。）

### 2.3 頻寬對不起來？

[▶ 11:30](https://youtu.be/hUbSU_QxQDk?t=690)（投影片 p. 8）

$$
\frac{16\ \text{KiB}}{136\ \mu\text{s}} \approx 120\ \text{MB/s}, \qquad \frac{16\ \text{KiB}}{736\ \mu\text{s}} \approx 22\ \text{MB/s}
$$

但市售 SSD 是 3,500 與 3,000 MB/s，差了幾十倍到上百倍。差距靠三樣東西補回來：

1. **寫入緩衝**：DRAM，或 **SLC 緩衝** [▶ 13:02](https://youtu.be/hUbSU_QxQDk?t=782)。【口頭】TLC 很慢，所以拿一部分 flash 當 SLC 用。SLC 緩衝不怕斷電，所以可以做很大，不像 DRAM 緩衝需要電容保護。
2. **進階指令**：下面第 3～6 節
3. **內部平行**：很多通道、很多晶片同時工作

---

## 3. 小讀取：只要 4 KiB，別讀 16 KiB

[▶ 13:56](https://youtu.be/hUbSU_QxQDk?t=836)（投影片 p. 9）檔案系統（ext4、NTFS）的單位是 4 KiB，flash 一頁是 16 KiB。讀 4 KiB，卻白白多感測、多傳輸了 12 KiB。

| 做法 | 省什麼 | 怎麼做 |
|---|---|---|
| **Sub-page sensing** | $t_R$ | 只感測一頁的一部分，要改晶片微架構（例：Micron SNAP READ） |
| **Random Data Out（RDO）** [▶ 15:15](https://youtu.be/hUbSU_QxQDk?t=915) | $t_{\text{DMA}}$、$t_{\text{ECC,dec}}$ | 整頁感測進 buffer，但只傳需要的那一段（任意起點、任意長度） |

---

## 4. CACHE READ：把連續讀取變成流水線

[▶ 16:13](https://youtu.be/hUbSU_QxQDk?t=973)（投影片 pp. 10–12）

![CACHE READ](figs/ep03-cache-read.png)

- **一般讀取**：晶片只有一個 page buffer。A 還沒傳完，buffer 就不能拿來收 B。所以只有 ECC（在控制器做）能跟下一次感測重疊。
- **CACHE READ**：多一個 page buffer。先下 `READ A`，再下 `CACHE READ B`，晶片就知道 A 感測完要馬上接著感測 B。

**好處**：$t_{\text{DMA}}$ 從關鍵路徑（critical path，決定總時間的那條路）消失。

【推算】連續讀很多頁時，每頁的平均時間從 $t_R + t_{\text{DMA}} = 116\ \mu\text{s}$ 降到 $t_R = 100\ \mu\text{s}$，頻寬約多 16%。

**代價**：晶片裡要多一個 page buffer。

---

## 5. Multi-plane 操作：好幾個 plane 一起動

[▶ 19:40](https://youtu.be/hUbSU_QxQDk?t=1180)（投影片 pp. 13–14）同一個 die 的 plane 共用 row/column decoder。既然目標 WL 加 $V_{\text{REF}}$、其他 WL 加 $V_{\text{PASS}}$ 的電壓都一樣，那就同一組電壓順便送給好幾個 plane。

**限制**：只能是**同一種操作**，而且在**同樣的 page offset**。不能一個 plane 讀、另一個寫。

**寫入的效果** [▶ 21:16](https://youtu.be/hUbSU_QxQDk?t=1276)：2 個 plane 一起寫，$t_{\text{PROG}}$ 重疊，但 ECC 和傳輸要排隊：

$$
t = N_{\text{plane}} \times \left(t_{\text{ECC}} + t_{\text{DMA}}\right) + t_{\text{PROG}} = 2 \times 36 + 700 = 772\ \mu\text{s}
$$

$$
\text{頻寬} = \frac{32\ \text{KiB}}{772\ \mu\text{s}} \approx 41.5\ \text{MB/s}\quad\text{（單一 plane 是 22 MB/s，快將近 2 倍）}
$$

（投影片的 41.5 是用 32,000 byte 算的；用 32,768 byte 算是 42.4，差別不重要。）

三個提醒：

1. **單一操作的延遲變長**：736 → 772 µs。賺的是吞吐量，不是延遲。
2. 【口頭】[▶ 22:29](https://youtu.be/hUbSU_QxQDk?t=1349) TLC 的 $t_{\text{PROG}}$ 佔大多數，所以幾乎能線性加速。效能型 SSD 的寫入很快，$t_{\text{DMA}}$ 可能變成瓶頸，效果就沒那麼好。
3. [▶ 23:59](https://youtu.be/hUbSU_QxQDk?t=1439) 能不能用上，看存取樣式和 **FTL 把資料放哪裡**。隨機存取時很難湊成對。

---

## 6. 寫入／擦除暫停：讓讀取插隊

[▶ 24:17](https://youtu.be/hUbSU_QxQDk?t=1457)（投影片 pp. 15–16）

**為什麼讀取比較重要？**

- 寫入可以先進緩衝、先回報完成
- 讀取一定要等資料真的拿到，常在系統效能的關鍵路徑上

**問題**：延遲很不對稱。讀取 100 µs，但如果晶片正在擦除（5 ms），讀取就得等。最差的情況比最好的情況慢 **50 倍**。

> 【講義補充】p. 15：如果晶片設計成一次寫完同一條 WL 的所有頁（TLC 是 3 頁），實際寫入延遲是 $3 \times 700 = 2{,}100$ µs，等更久。

**做法**：讀取一到，就先暫停正在做的寫入（或擦除），讀完再繼續。

![寫入暫停](figs/ep03-program-suspend.png)

| | 寫入延遲 | 讀取延遲 |
|---|---|---|
| 不暫停 | 700 µs | 約 700 µs（等 600 ＋ 讀 100） |
| 暫停 | 約 800 µs | 約 100 µs |

寫入只多一點點，讀取快很多。

**代價**：

- 多一個 page buffer，存還沒寫完的資料
- 排程變複雜 [▶ 28:07](https://youtu.be/hUbSU_QxQDk?t=1687)：讀取一直來，寫入可能永遠做不完（**飢餓，starvation**），要決定最多暫停到什麼時候
- 傷耐用度

【口頭】講者說不確定市售 SSD 是否都已經實作，但學術界有很多研究。

---

## 7. 位址對照：用一顆迷你 SSD 走一遍

### 7.1 FTL 的工作

[▶ 30:07](https://youtu.be/hUbSU_QxQDk?t=1807)（投影片 p. 19）FTL 把 flash 的怪脾氣藏起來，讓作業系統以為它就是一顆普通硬碟。工作有：位址轉換＋GC、磨損平均、refresh、I/O 排程。

### 7.2 迷你 SSD 的設定

[▶ 31:41](https://youtu.be/hUbSU_QxQDk?t=1901)（投影片 pp. 21–22）

- 主機看到：16 個邏輯區塊（**LBA**，Logical Block Address）0～15
- SSD 內部：5 個 block × 4 頁 ＝ 20 個實體頁（**PPA**）0～19

[▶ 32:21](https://youtu.be/hUbSU_QxQDk?t=1941) 實體比邏輯**多**，這叫**預留空間（over-provisioning）**，為了效能和壽命。

> 為了簡單，假設邏輯區塊和實體頁一樣大。實際上是 4 KiB 對 16 KiB，後面的課再處理。

![位址對照與 GC 走一遍](figs/ep03-gc-walkthrough.png)

### 7.3 寫入：一頁，然後 12 頁

[▶ 32:48](https://youtu.be/hUbSU_QxQDk?t=1968)（投影片 pp. 24–30）

1. 主機寫 LBA 0（資料 A）→ FTL 挑空白頁 PPA 0
2. 主機寫 LBA 4～15（資料 B～M，共 12 頁）→ 你可能以為會寫到 PPA 4～15，但 FTL 是**接著 PPA 1 往下寫**：B → 1、C → 2、…、M → 12

為什麼要接著寫？兩個規則：

- **一次只開一個 active block**（或 write point）[▶ 35:21](https://youtu.be/hUbSU_QxQDk?t=2121)：寫到一半的 block 叫 **open block**，裡面已寫的資料比較不可靠，所以要趕快寫滿。
- **block 內要照順序寫（program-sequence constraint）** [▶ 36:06](https://youtu.be/hUbSU_QxQDk?t=2166)：因為 cell 之間會互相干擾（cell-to-cell interference），跳著寫會讓已寫好的資料出錯。這是 flash 規格書的要求。

### 7.4 為什麼一定要有表

[▶ 36:48](https://youtu.be/hUbSU_QxQDk?t=2208) LBA 4 的資料在 PPA 1，號碼對不起來。所以要在 DRAM 裡放 **L2P 對照表**：查 LPA 4 → 得到 PPA 1 → 讀 PPA 1。

### 7.5 更新

[▶ 37:47](https://youtu.be/hUbSU_QxQDk?t=2267)（投影片 pp. 36–41）主機把 LBA 0 改成 A′：

1. 挑下一個空白頁 PPA 13，寫入 A′
2. 把舊的 PPA 0 標成**無效**
3. 改表：LPA 0 → 13

再更新幾次：14、15、16……空白頁愈來愈少。[▶ 39:01](https://youtu.be/hUbSU_QxQDk?t=2341) 預留空間可以拖延，但躲不掉，最後一定要 GC。

---

## 8. 垃圾回收（GC）

### 8.1 做法

[▶ 39:39](https://youtu.be/hUbSU_QxQDk?t=2379)（投影片 pp. 42–51）擦除的單位是 block。選中的犧牲 block（victim）裡如果還有有效頁，要先搬走。

**不能等到完全沒有空白頁才開始** [▶ 40:08](https://youtu.be/hUbSU_QxQDk?t=2408)：搬資料也需要空白頁。所以要設一個門檻，低於門檻就啟動 GC。

**Greedy（貪婪）選法** [▶ 42:02](https://youtu.be/hUbSU_QxQDk?t=2522)：挑**無效頁最多**的 block，要搬的最少。為此 FTL 要多維護一張**狀態表（status table）**，記錄每一頁是有效（V）、無效（I）還是空白（F）。

套到上圖：Block 3 的狀態是 `VIII`，無效頁最多，選它。

1. 讀 PPA 12（資料 M）
2. 寫到 PPA 17
3. 更新狀態表
4. 更新 L2P 表：LPA 15 → 17
5. 擦除 Block 3 → `FFFF`

### 8.2 問題：FTL 怎麼知道 PPA 12 是誰的？

[▶ 44:45](https://youtu.be/hUbSU_QxQDk?t=2685)（投影片 p. 48）L2P 表是「邏輯 → 實體」。GC 手上只有實體位址，要反過來查。

**答案**：每個實體頁除了 16 KiB 資料，還有一塊額外空間叫 **OOB（Out-of-Band）區**。寫入時順便把「我是哪個 LPA」（**P2L**）存進去。ECC 的 parity 也放在這裡。

### 8.3 不急著擦：lazy erase

[▶ 46:39](https://youtu.be/hUbSU_QxQDk?t=2799)（投影片 p. 51）Block 3 全部無效之後，不馬上擦，**等真的要寫新資料時才擦**。因為擦完就變成 open block，放著不好。

### 8.4 GC 有多貴

[▶ 47:43](https://youtu.be/hUbSU_QxQDk?t=2863)（投影片 p. 52）假設一個 block 有 576 頁，其中**只有 5%** 還有效：

$$
576 \times 0.05 = 28.8 \;\to\; \text{搬 } 28 \text{ 頁}
$$

$$
t_{\text{GC}} > 28 \times \left(100 + 700\right) + 5{,}000 = 27{,}400\ \mu\text{s} \approx 27\ \text{ms}
$$

> ⚠️ 逐字稿缺字：[▶ 47:51](https://youtu.be/hUbSU_QxQDk?t=2871) 原字幕「five percent of the pages in the victim block are **red**」，投影片是「are **valid**」。

其中搬資料佔 22.4 ms，擦除只佔 5 ms。**貴在搬，不在擦。** 這就是 greedy 有效的原因。

另外還傷壽命：主機寫了一定的量，SSD 內部實際寫得更多，這叫**寫入放大（write amplification）** [▶ 41:24](https://youtu.be/hUbSU_QxQDk?t=2484)。

### 8.5 對使用者的影響

[▶ 49:44](https://youtu.be/hUbSU_QxQDk?t=2984)

- **長尾延遲（long tail latency）**：如果 GC 一口氣做完（atomic），剛好撞上的請求要等好幾十毫秒。大多數請求很快，少數非常慢。
- **吵鬧鄰居（noisy neighbor）** [▶ 50:37](https://youtu.be/hUbSU_QxQDk?t=3037)：某個程式一直寫，引發 GC，害另一個只是讀資料的程式變慢。

### 8.6 怎麼緩解

（投影片 p. 53）

| 做法 | 原理 | 難處 |
|---|---|---|
| **TRIM**（UNMAP／discard）[▶ 51:11](https://youtu.be/hUbSU_QxQDk?t=3071) | 刪檔案時，作業系統通常只改中繼資料，SSD 不知道資料沒用了，GC 還會傻傻搬它。TRIM 就是通知 FTL「這塊不要了」 | 需要作業系統配合 |
| **背景 GC** [▶ 52:34](https://youtu.be/hUbSU_QxQDk?t=3154) | 趁 SSD 閒著的時候做 | 要猜準閒置時間；做太早會搬到「本來馬上就要無效」的頁（premature GC） |
| **漸進式 GC（progressive GC）** [▶ 53:45](https://youtu.be/hUbSU_QxQDk?t=3225) | 拆成小步：搬 1 頁 → 服務一個使用者請求 → 搬 1 頁 … ×28 | 【口頭】已用在現代 SSD，減少長尾很有效 |

【口頭】[▶ 54:27](https://youtu.be/hUbSU_QxQDk?t=3267) 有了這些，現在的 SSD 做 GC 時已經不太會看到效能突然掉下來。

---

## 9. 延伸閱讀：DFTL

[▶ 55:00](https://youtu.be/hUbSU_QxQDk?t=3300) 早期大家用 **block 為單位**的對照表，因為表比較小。後來的 **DFTL** 論文指出：用 **page 為單位**的對照表，再拿 DRAM 當快取、只放常用的部分，就能兼顧兩者。講者說這篇很重要，建議讀。

---

## 10. 一頁速查表

| 概念 | 公式／重點 | 關鍵一步 |
|---|---|---|
| 傳輸時間 | $t_{\text{DMA}} = 16\ \text{KiB} \div 1\ \text{GB/s} \approx 16\ \mu\text{s}$ | 8 支腳各 1 Gb/s |
| 讀取延遲 | $100 + 16 + 20 = 136\ \mu\text{s}$ | $t_R$ 最大 |
| 寫入延遲 | $20 + 16 + 700 = 736\ \mu\text{s}$ | $t_{\text{PROG}}$ 最大 |
| Sub-page sensing／RDO | 省 $t_R$／省 $t_{\text{DMA}}$ | 4 KiB 對 16 KiB 的落差 |
| CACHE READ | 傳 A 時感測 B | 多一個 page buffer |
| Multi-plane | $N\left(t_{\text{ECC}} + t_{\text{DMA}}\right) + t_{\text{PROG}}$ | 同操作、同 offset |
| 暫停 | 讀取 700 → 100 µs；寫入 700 → 800 µs | 小心飢餓 |
| Open block | 一次只寫一個、照順序寫 | 可靠度 |
| GC 成本 | $N_{\text{valid}}\left(t_R + t_{\text{PROG}}\right) + t_{\text{BERS}}$ | 貴在搬有效頁 |
| P2L | 存在每頁的 OOB 區 | GC 要反查 |
| 緩解 GC | TRIM、背景、漸進 | 少搬、閒時搬、分次搬 |

---

## 11. 與後續集數的連結

| 本集觀念 | 後面在哪裡用到 |
|---|---|
| CACHE READ、延遲的組成 | [第 8 集](08-cutting-edge-ssd-research.md)：加速 read-retry |
| GC、寫入放大、TRIM | [第 7 集](07-garbage-collection.md)：整堂講 GC |
| 吵鬧鄰居、I/O 排程公平 | [第 9 集](09-flin-fair-nvme-scheduling.md)：FLIN |
| 通道、晶片、plane 的平行 | [第 6 集](06-mqsim-ssd-simulator.md)：MQSim |

---

## 附：本集一句話總結

> **單顆 flash 很慢，SSD 靠緩衝、流水線、平行和插隊變快；而異地更新遲早要靠 GC 還債，還債的成本幾乎都花在搬有效頁。**

---

*筆記依據 Dr. Mohammad Sadrosadati「Lecture 3: Advanced NAND Flash Commands & Mapping」錄影逐字稿（英文自動字幕，57:32）與 投影片 `pns_modern_ssds_spring2023_4th_after_meeting.pdf` pp. 1–56 整理。*
