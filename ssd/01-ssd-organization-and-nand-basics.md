---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 1
lecture: Lecture 1（Meeting 2）
date: 2023-03-17
video: https://youtu.be/4VTwOMmsnJY
notes: 投影片 `pns_modern_ssds_spring2023_2nd_before_meeting.pdf` pp. 1–24
---

# 第 1 集 · Lecture 1：SSD 的組成、讀寫流程與 NAND flash 的階層 [▶ 影片](https://youtu.be/4VTwOMmsnJY)

← 上一集：無 ｜ [總目錄](PROGRESS.md) ｜ 下一集：[02](02-nand-read-program-and-sensing.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 1 集
> **講者**：Dr. Mohammad Sadrosadati（課程由 Prof. Onur Mutlu 與他共同開設）
> **來源**：YouTube 錄影逐字稿（46:57，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_2nd_before_meeting.pdf` pp. 1–24（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【講義補充】` 投影片有、課堂沒細講
> - `【推算】` 不是逐字稿內容，是用投影片的數字算出來的
> - `⚠️ 逐字稿缺字` 字幕聽錯或掉字；寫出原字幕與修正
> - `⚠️ 待確認` 查不清楚，列在最後的清單
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep01.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：自動字幕把「NAND flash」聽成 non slash／net flash／name flash，「SSD」聽成 SSC／assist，「write buffer」聽成 right buffer，「FTL」聽成 FDA／FTA／FPL，「NVMe」聽成 vertical nvme，「SATA」聽成 subtle／starter，「P/E cycles」聽成 PCC／peace cycling，「wear leveling」聽成 where limiting，「sudden power-off」聽成 southern power，「free pages」聽成 three pages，「NAND string」聽成 industry／not the stream，「bitline」聽成 Baseline／beta，「TLC／QLC」聽成 TFT／three USC。正文一律依投影片還原，不再逐處標註。

> 這一集回答兩個問題：**一筆讀寫請求進到 SSD 之後，經過哪些元件？** 以及 **NAND flash 晶片裡面長什麼樣子？** 記住一條主線就好：flash **不能直接覆寫**，擦除又只能**整塊擦**，所以 SSD 才需要對照表、垃圾回收、寫入緩衝這一大套東西。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. SSD 裡面有什麼](#1-ssd-裡面有什麼)
- [2. 寫入請求怎麼走](#2-寫入請求怎麼走)
  - [2.1 HIL：跟主機講話](#21-hil跟主機講話)
  - [2.2 FTL：寫入緩衝](#22-ftl寫入緩衝)
  - [2.3 FTL：位址轉換與異地更新](#23-ftl位址轉換與異地更新)
  - [2.4 FTL：背景維護工作](#24-ftl背景維護工作)
  - [2.5 Flash controller：隨機化與 ECC](#25-flash-controller隨機化與-ecc)
- [3. 讀取請求怎麼走](#3-讀取請求怎麼走)
- [4. 一顆 flash cell 怎麼存 0 和 1](#4-一顆-flash-cell-怎麼存-0-和-1)
  - [4.1 它是一顆電晶體](#41-它是一顆電晶體)
  - [4.2 多了一層可以關住電子的材料](#42-多了一層可以關住電子的材料)
  - [4.3 寫入、擦除、判讀](#43-寫入擦除判讀)
- [5. Cell 的三個特性](#5-cell-的三個特性)
  - [5.1 一顆 cell 可以存多個 bit（multi-leveling）](#51-一顆-cell-可以存多個-bitmulti-leveling)
  - [5.2 會漏電（retention loss）](#52-會漏電retention-loss)
  - [5.3 會磨損（limited lifetime）](#53-會磨損limited-lifetime)
- [6. 從小到大：NAND flash 的階層](#6-從小到大nand-flash-的階層)
  - [6.1 String](#61-string)
  - [6.2 Page 與 block](#62-page-與-block)
  - [6.3 為什麼不能直接覆寫](#63-為什麼不能直接覆寫)
  - [6.4 Plane](#64-plane)
  - [6.5 Die 與 package](#65-die-與-package)
- [7. 一頁速查表](#7-一頁速查表)
- [8. 與後續集數的連結](#8-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| SSD 的組成 | [▶ 02:27](https://youtu.be/4VTwOMmsnJY?t=147) | pp. 3–4 |
| 寫入請求的處理 | [▶ 05:46](https://youtu.be/4VTwOMmsnJY?t=346) | pp. 5–9 |
| 讀取請求的處理 | [▶ 24:06](https://youtu.be/4VTwOMmsnJY?t=1446) | pp. 10–12 |
| flash cell 的原理 | [▶ 28:14](https://youtu.be/4VTwOMmsnJY?t=1694) | pp. 14–17 |
| cell 的三個特性 | [▶ 33:12](https://youtu.be/4VTwOMmsnJY?t=1992) | p. 18 |
| string、page、block、plane、die | [▶ 37:32](https://youtu.be/4VTwOMmsnJY?t=2252) | pp. 19–24 |

[▶ 45:56](https://youtu.be/4VTwOMmsnJY?t=2756) 原本還要講 NAND flash 的讀寫操作（投影片 pp. 25–53），時間不夠，講者說留到下一次。本集筆記也只寫到 p. 24。

---

## 1. SSD 裡面有什麼

[▶ 02:27](https://youtu.be/4VTwOMmsnJY?t=147) 現代 SSD 不是「一顆記憶體」，而是一台小電腦：有多核心處理器、硬體控制器、DRAM，還有很多顆 NAND flash。

![SSD 全景](figs/ep01-ssd-overview.png)

投影片 p. 3 的例子是 Samsung PM853T：

- **NAND package**：正面 4 顆、背面 4 顆，共 8 顆，每顆 128 GB：

$$
8 \times 128\ \text{GB} = 1{,}024\ \text{GB} = 1\ \text{TB}
$$

- **LPDDR DRAM**：容量通常是 SSD 的 0.1%。1 TB 的 SSD 大約配 1 GB。[2.3 節](#23-ftl位址轉換與異地更新) 會算這個 0.1% 怎麼來的。
- **SSD 控制器（SSD controller）**：多核心處理器，外加硬體 flash controller（處理請求、ECC、隨機化、加密）。

> 註：投影片 p. 3 的圖說寫這顆是 960 GB 的型號，算式則是 1 TB。課堂沒有解釋這個差距。

### 控制器的三層工作

[▶ 04:00](https://youtu.be/4VTwOMmsnJY?t=240)（投影片 p. 4）

| 層 | 做什麼 |
|---|---|
| **HIL**（Host Interface Layer，主機介面層） | 跟主機溝通：收請求、回結果 |
| **FTL**（Flash Translation Layer，快閃轉換層） | 資料快取管理、位址轉換、垃圾回收、磨損平均、refresh |
| **Flash controller** | 隨機化、ECC、對 NAND package 發指令 |

### DRAM 裡放什麼

[▶ 05:01](https://youtu.be/4VTwOMmsnJY?t=301)

1. **主機請求佇列（host request queue）**：請求可能來自不同處理器、不同行程，先排隊。
2. **寫入緩衝（write buffer）**：像 SSD 內部的快取。
3. **L2P 對照表（logical-to-physical mapping table）**：DRAM 大部分都給它用。
4. **中繼資料（metadata）**：例如每個 block 的 P/E 次數（program/erase cycle，寫入加擦除一輪算一次）。

---

## 2. 寫入請求怎麼走

[▶ 05:46](https://youtu.be/4VTwOMmsnJY?t=346) 下圖左半邊是寫入，右半邊是讀取（[第 3 節](#3-讀取請求怎麼走)再看）。

![寫入與讀取路徑](figs/ep01-write-read-path.png)

### 2.1 HIL：跟主機講話

[▶ 05:58](https://youtu.be/4VTwOMmsnJY?t=358)（投影片 p. 5）HIL 可以實作不同的介面協定：

- **SATA**：傳統硬碟（HDD）和早期 SSD 用的。
- **NVMe**：後來發現 SATA 發揮不出 SSD 的高吞吐量（throughput，單位時間能搬多少資料），才發展出來的。現在的 SSD 多半用 NVMe，但還是有用 SATA 的。

[▶ 06:50](https://youtu.be/4VTwOMmsnJY?t=410) 一筆主機請求包含三個資訊：

1. **方向**：讀或寫
2. **offset**：從哪個 sector（磁區）開始
3. **大小**：幾個 sector

請求通常以 **4 KiB** 對齊。

### 2.2 FTL：寫入緩衝

[▶ 07:54](https://youtu.be/4VTwOMmsnJY?t=474)（投影片 p. 6）寫入的資料先放進 DRAM 的寫入緩衝，**SSD 就可以先回報「寫好了」**，之後再在背景寫進 flash。

【口頭】[▶ 08:50](https://youtu.be/4VTwOMmsnJY?t=530) 例外是**同步寫入（synchronous write）**：這種請求一定要真的寫進 flash，才能回報完成。

**寫入緩衝有三個好處：**

| 好處 | 為什麼 |
|---|---|
| 降低寫入延遲 | flash 寫入很慢，先寫 DRAM 就不用等 |
| I/O 排程更有彈性 [▶ 09:15](https://youtu.be/4VTwOMmsnJY?t=555) | flash 讀快寫慢，差距很大。寫入先進緩衝，兩者延遲接近，比較好排 |
| 延長壽命（機會不大）[▶ 09:54](https://youtu.be/4VTwOMmsnJY?t=594) | 同一個位址短時間內又被寫，只要改緩衝裡那份，flash 少寫一次 |

[▶ 11:10](https://youtu.be/4VTwOMmsnJY?t=670) **為什麼第三點「機會不大」？** 會被重複寫的熱資料，大多已經被上層的快取和主機 DRAM 吸收掉了。真正送到 SSD 的位址，區域性（locality，短時間內重複用到同一批位址的特性）已經不多。

**為什麼緩衝只有幾十 MB，不做大一點？** [▶ 11:40](https://youtu.be/4VTwOMmsnJY?t=700)

1. DRAM 會揮發：突然斷電，裡面的資料就沒了。但 SSD 必須保證資料完整。
2. 【口頭】[▶ 12:07](https://youtu.be/4VTwOMmsnJY?t=727) 所以 SSD 裡有電容，存的電剛好夠在斷電時把緩衝內容寫回 flash。
3. 【口頭】[▶ 12:32](https://youtu.be/4VTwOMmsnJY?t=752) 緩衝愈大，還沒寫回的資料（dirty data）愈多，就要愈多電容 → 成本、面積、外型尺寸都變差。

### 2.3 FTL：位址轉換與異地更新

[▶ 13:33](https://youtu.be/4VTwOMmsnJY?t=813)（投影片 p. 7）寫入時**不需要先查表**找舊位置，因為一定會寫到新的地方。但寫完要**更新** L2P 表。

#### 為什麼不在原地改？

[▶ 14:00](https://youtu.be/4VTwOMmsnJY?t=840) flash 要先擦除才能再寫，而擦除的單位是整個 block。硬要原地改一頁，得這樣做：

1. 把整個 block 的資料讀出來，放到暫存空間
2. 擦除整個 block
3. 改掉那一頁
4. 把整個 block 寫回去

太慢了。所以 SSD 用**異地更新（out-of-place update）**：[▶ 15:29](https://youtu.be/4VTwOMmsnJY?t=929) 找一個空白頁（free page，可以在別的 block，也可以在同一個 block）寫進去，再改對照表。

> **例子** [▶ 15:55](https://youtu.be/4VTwOMmsnJY?t=955)：邏輯位址 1 原本對到實體位址 5。更新時把新資料寫到實體位址 7，再把表改成 1 → 7。實體位址 5 的內容就變成無效的舊資料。

![異地更新與 GC](figs/ep01-out-of-place-and-gc.png)

（圖中的 block 只畫 4 頁，是示意；真實數字見[第 6.2 節](#62-page-與-block)。）

【口頭】[▶ 14:47](https://youtu.be/4VTwOMmsnJY?t=887) 有些論文用特殊技巧做原地更新，但還不夠通用，沒辦法用在所有情況。講者說這門課後面會看到。

#### L2P 表有多大？

表裡的一筆，把 **LPA**（Logical Page Address，邏輯頁位址）對到 **PPA**（Physical Page Address，實體頁位址）。[▶ 16:21](https://youtu.be/4VTwOMmsnJY?t=981) 對照的粒度是 **4 KiB**，每筆約 4 byte：

$$
\frac{4\ \text{B}}{4\ \text{KiB}} = \frac{4}{4096} \approx 0.1\%
$$

【推算】1 TiB 的 SSD：

$$
\frac{2^{40}}{2^{12}} \times 4\ \text{B} = 2^{28} \times 2^2\ \text{B} = 2^{30}\ \text{B} = 1\ \text{GiB}
$$

[▶ 17:12](https://youtu.be/4VTwOMmsnJY?t=1032) 這就是「DRAM ≈ 容量的 0.1%」的由來：對照表是 DRAM 裡最大的一塊，寫入緩衝、佇列、中繼資料相比之下都很小。

> ⚠️ 待確認：[▶ 16:26](https://youtu.be/4VTwOMmsnJY?t=986) 講者說有人提議用更粗的粒度來縮小對照表，字幕寫「60 kilobyte」。可能是 16 KiB（剛好一個 page），但投影片只寫 4 KiB，無法核對。

### 2.4 FTL：背景維護工作

（投影片 p. 8）

**(1) 垃圾回收（garbage collection, GC）** [▶ 17:40](https://youtu.be/4VTwOMmsnJY?t=1060)

每次更新都吃掉一個空白頁，空白頁遲早會用完。GC 就是把無效頁變回空白頁：

1. **選犧牲 block（victim block）**：一種選法是挑**無效頁最多**的
2. **搬走**裡面還有效的頁
3. **擦除**整個 block

【口頭】[▶ 19:17](https://youtu.be/4VTwOMmsnJY?t=1157) GC 很花時間，是 SSD 的主要效能瓶頸之一。後面有一整堂課講它。

【推算】為什麼挑無效頁最多的？因為有效頁最少，要搬的就最少，回收到的空間最多。

**(2) 磨損平均（wear leveling, WL）** [▶ 19:33](https://youtu.be/4VTwOMmsnJY?t=1173)

每個 block 能擦寫的次數有限。如果某些 block 一直被更新（hot），某些都沒動（cold），熱的會先壞。所以 FTL 讓熱 block 先休息，多用冷 block，把 P/E 次數攤平。投影片稱為 hot/cold swapping。

**(3) 資料更新（data refresh）** [▶ 20:17](https://youtu.be/4VTwOMmsnJY?t=1217)

flash 雖然是非揮發性，資料也不是永遠都在。放一兩年通常沒問題，但電子會慢慢漏掉（[第 5.2 節](#52-會漏電retention-loss)）。FTL 要找出放太久的頁，重新寫一次。

### 2.5 Flash controller：隨機化與 ECC

（投影片 p. 9）

**隨機化（randomization）** [▶ 21:15](https://youtu.be/4VTwOMmsnJY?t=1275) 寫入前先用一把 key 把資料打散。因為有些「最壞的資料樣式（worst-case data pattern）」會讓 flash 更容易出錯，打散就能避開。

> ⚠️ 逐字稿缺字：[▶ 22:00](https://youtu.be/4VTwOMmsnJY?t=1320) 原字幕「this randomization is also backed for competitive」不成句。依後文「用同一把 key 解隨機化，就能拿回原資料」，意思應是隨機化**可以還原**。

**錯誤更正碼（error-correcting code, ECC）** [▶ 22:20](https://youtu.be/4VTwOMmsnJY?t=1340) 能偵測並修正錯誤。做法是從原始資料算出額外的 **parity**（校驗資料），跟原始資料一起存。投影片的例子：每 1 KiB 資料最多修正 **72 個 bit**。不同的 ECC 能力不同。

**發 flash 指令** [▶ 23:15](https://youtu.be/4VTwOMmsnJY?t=1395) 控制器負責跟 NAND package 溝通，例如告訴它「接下來有資料要寫，位址是這個」。

---

## 3. 讀取請求怎麼走

[▶ 24:06](https://youtu.be/4VTwOMmsnJY?t=1446)（投影片 pp. 10–12，流程圖見[第 2 節](#2-寫入請求怎麼走)）

1. **先查寫入緩衝** [▶ 24:16](https://youtu.be/4VTwOMmsnJY?t=1456)：運氣好，資料還在緩衝裡 → 直接回傳，不用碰 flash。
2. **查 L2P 表** [▶ 25:26](https://youtu.be/4VTwOMmsnJY?t=1526)：用邏輯位址（LPA）找到實體位址（PPA）。
3. **從 flash 讀出原始資料** [▶ 26:00](https://youtu.be/4VTwOMmsnJY?t=1560)
4. **ECC 解碼**：修正錯誤
5. **解隨機化（derandomize）**：還原資料，回傳主機

【推算】順序剛好跟寫入相反：寫入是「先隨機化、再加 ECC」，讀取就是「先 ECC 解碼、再解隨機化」。

### 一筆請求可能包含很多頁

[▶ 24:48](https://youtu.be/4VTwOMmsnJY?t=1488) 要等**全部的頁都準備好**才能回覆主機。例如要讀 16 頁，HIL 會等 16 頁到齊。

【推算】所以一筆讀取的延遲，由**最慢的那一頁**決定。

### ECC 失敗怎麼辦：read-retry

[▶ 26:18](https://youtu.be/4VTwOMmsnJY?t=1578) 錯誤太多、ECC 修不好時，就**調整參考電壓 $V_{\text{REF}}$，再讀一次**。讀 flash 要靠 $V_{\text{REF}}$ 來判斷 0 或 1（[第 4 節](#4-一顆-flash-cell-怎麼存-0-和-1)），電壓選得不好就會讀錯。

【口頭】[▶ 26:53](https://youtu.be/4VTwOMmsnJY?t=1613) 如果只用簡單的 ECC，這種失敗很常見。所以現在的 SSD 會用更強的 ECC 技術（這門課不打算細講）。

---

## 4. 一顆 flash cell 怎麼存 0 和 1

### 4.1 它是一顆電晶體

[▶ 28:29](https://youtu.be/4VTwOMmsnJY?t=1709)（投影片 p. 14）flash cell 基本上就是電晶體，有源極（source）、汲極（drain）、閘極（gate），還有一個**門檻電壓（threshold voltage, $V_{\text{TH}}$）**：

- $V_{\text{GS}} > V_{\text{TH}}$：導通，電流可以流過
- $V_{\text{GS}} < V_{\text{TH}}$：不導通，像斷路

### 4.2 多了一層可以關住電子的材料

[▶ 29:18](https://youtu.be/4VTwOMmsnJY?t=1758)（投影片 p. 15）跟一般電晶體不同，flash cell 在閘極和基板之間多了一層特殊材料：

- 2D NAND：**浮動閘極（floating gate）**
- 3D NAND：**電荷捕捉層（charge trap）**

兩者的概念差不多，課堂只講浮動閘極。被關在裡面的電子，沒電也不會跑掉，所以資料能保存。

![flash cell 的寫入與擦除](figs/ep01-flash-cell-program-erase.png)

### 4.3 寫入、擦除、判讀

| 動作 | 怎麼做 | 結果 | 代表 |
|---|---|---|---|
| **寫入（program）** [▶ 29:59](https://youtu.be/4VTwOMmsnJY?t=1799) | 控制閘極加高電壓（例如 20 V） | 電子穿隧（tunneling）進浮動閘極，$V_{\text{TH}}$ **變高** | `0` |
| **擦除（erase）** [▶ 32:39](https://youtu.be/4VTwOMmsnJY?t=1959) | 反向的高電壓 | 電子回到基板，$V_{\text{TH}}$ **變低** | `1` |

為什麼電子變多，$V_{\text{TH}}$ 就變高？[▶ 30:29](https://youtu.be/4VTwOMmsnJY?t=1829) 閘極裡多了負電荷，抵消掉一部分外加的正電壓，所以要加更高的電壓才能導通。

> **來源不同，兩邊都記**：擦除電壓，講者說是**閘極加 −20 V**（[▶ 32:39](https://youtu.be/4VTwOMmsnJY?t=1959)）；投影片 p. 17 畫的是**閘極接地、基板加 20 V**。兩種說法裡，閘極都比基板低 20 V，電子被推的方向一樣。

**判讀** [▶ 31:04](https://youtu.be/4VTwOMmsnJY?t=1864)：選一個介於「低 $V_{\text{TH}}$」和「高 $V_{\text{TH}}$」中間的參考電壓 $V_{\text{REF}}$，加到閘極：

- $V_{\text{TH}} < V_{\text{REF}}$ → 導通，像一個電阻 → `1`（擦除狀態）
- $V_{\text{TH}} > V_{\text{REF}}$ → 不導通 → `0`（寫入狀態）

> ⚠️ 逐字稿缺字：[▶ 31:21](https://youtu.be/4VTwOMmsnJY?t=1881) 到 [▶ 31:55](https://youtu.be/4VTwOMmsnJY?t=1915) 這段字幕前後矛盾（例如「if it is not programmed … the threshold voltage is high」），上面的判讀規則依投影片 p. 17 整理。

---

## 5. Cell 的三個特性

[▶ 33:12](https://youtu.be/4VTwOMmsnJY?t=1992)（投影片 p. 18）

![Cell 的三個特性](figs/ep01-cell-characteristics.png)

### 5.1 一顆 cell 可以存多個 bit（multi-leveling）

[▶ 33:39](https://youtu.be/4VTwOMmsnJY?t=2019) 如果能更精準地控制電子的量，就能把 $V_{\text{TH}}$ 分成更多級。要存 $m$ 個 bit，需要 $2^m$ 級：

| 級數 | 每顆 cell 的 bit 數 | 常見名稱 |
|---|---|---|
| 2 | 1 | SLC |
| 4 | 2 | MLC |
| 8 | 3 | TLC |
| 16 | 4 | QLC |

（課堂用到的名稱是 TLC、QLC，MLC 見投影片；SLC 是補上的通用名稱。）

**取捨** [▶ 34:12](https://youtu.be/4VTwOMmsnJY?t=2052)：分級愈細，容量愈大，但愈不可靠。[▶ 34:35](https://youtu.be/4VTwOMmsnJY?t=2075) 重視成本和容量的 SSD 用 TLC 或 QLC；重視效能的 SSD 有些只存 1 bit。

### 5.2 會漏電（retention loss）

[▶ 35:02](https://youtu.be/4VTwOMmsnJY?t=2102) 被關住的電子會慢慢漏回基板，$V_{\text{TH}}$ 跟著下降。用投影片的例子，原本存 `10`：

- 1 年後：$V_{\text{TH}}$ 降了一點，還沒跨過界線，讀出來仍是 `10`
- 再 1 年：跨過界線，讀成 `00` → **retention error**

### 5.3 會磨損（limited lifetime）

[▶ 36:03](https://youtu.be/4VTwOMmsnJY?t=2163) P/E 次數愈多，cell 愈老化，**漏得愈快**。同樣放 1 年：

- 1K 次 P/E：漏得不多，讀得對
- 10K 次 P/E：漏得多，容易讀錯

[▶ 36:49](https://youtu.be/4VTwOMmsnJY?t=2209) 所以 **refresh 的頻率要看 P/E 次數**：年輕的 block 可以等久一點，老的 block 要更常 refresh。這就是 FTL 要記錄 P/E 次數的原因之一。

---

## 6. 從小到大：NAND flash 的階層

![NAND flash 的階層](figs/ep01-nand-hierarchy.png)

### 6.1 String

[▶ 37:32](https://youtu.be/4VTwOMmsnJY?t=2252)（投影片 p. 19）很多顆 cell（例如 128 顆）**串聯**起來，接到一條 **bitline（BL）**，叫一條 **NAND string**。

**串在一起，怎麼只讀其中一顆？** [▶ 37:54](https://youtu.be/4VTwOMmsnJY?t=2274)

- **其他 cell** 加 $V_{\text{PASS}}$（投影片寫 > 6 V）：高過所有可能的 $V_{\text{TH}}$，不管存什麼都會導通，像一個普通電阻
- **目標 cell** 加 $V_{\text{REF}}$：整條 string 通不通，就只看它

### 6.2 Page 與 block

[▶ 38:41](https://youtu.be/4VTwOMmsnJY?t=2321)（投影片 p. 20）橫向同一排的 cell 共用一條 **wordline（WL）**，會**一起動作**，數量超過十萬顆。

- **Page**：16 KiB ＋ α。α 是多出來的空間，放 ECC 的 parity 或其他中繼資料。
- 一顆 cell 存幾個 bit，一條 WL 就有幾個 page。[▶ 39:46](https://youtu.be/4VTwOMmsnJY?t=2386) 例如每顆存 2 bit，一條 WL 就有 2 個 page。
- **Block**：一組 WL，頁數是

$$
\text{每個 block 的頁數} = \left(\text{WL 數}\right) \times \left(\text{每顆 cell 的 bit 數}\right)
$$

【推算】用投影片的數字（132,096 條 BL、128 條 WL），假設每顆存 2 bit：

$$
\frac{132{,}096\ \text{bit}}{8} = 16{,}512\ \text{B} = 16\ \text{KiB} + 128\ \text{B}
\qquad\left(\text{圖中的 } \alpha = 128\ \text{B}\right)
$$

$$
128 \times 2 = 256\ \text{頁}, \qquad 256 \times 16\ \text{KiB} = 4\ \text{MiB}\ \text{（每個 block）}
$$

### 6.3 為什麼不能直接覆寫

[▶ 40:23](https://youtu.be/4VTwOMmsnJY?t=2423)（投影片 p. 21）寫入和擦除都是**單向**的：

- 寫入只能讓 $V_{\text{TH}}$ **變高**（`1` → `0`）
- 擦除只能讓 $V_{\text{TH}}$ **變低**（`0` → `1`）

所以寫入一頁時，**沒辦法把 `0` 變回 `1`**，一定要先擦除。這叫 **erase-before-write**。

[▶ 40:47](https://youtu.be/4VTwOMmsnJY?t=2447) 而且單位不一樣：

| 操作 | 單位 |
|---|---|
| 讀、寫 | page |
| 擦除 | block（一次擦很多，提高擦除頻寬） |

把整條因果串起來：

> 寫入只能 `1` → `0` → 要先擦除才能重寫 → 擦除是整個 block → 原地改一頁太貴 → **異地更新** → 需要 **L2P 表**，也會留下無效頁 → 需要 **GC**

### 6.4 Plane

[▶ 41:48](https://youtu.be/4VTwOMmsnJY?t=2508)（投影片 pp. 22–23）很多個 block（超過 1,000 個，圖中是 2,048 個）**共用同一組 bitline**，組成一個 **plane**。

[▶ 42:16](https://youtu.be/4VTwOMmsnJY?t=2536) 既然共用 bitline，就要能選「現在是哪個 block 接上去」。所以每條 string 頭尾各加一顆選擇電晶體：

- **SSL**（String Select Line）：控制 string 和 bitline 之間
- **GSL**（Ground Select Line）：控制 string 和地之間

### 6.5 Die 與 package

[▶ 42:53](https://youtu.be/4VTwOMmsnJY?t=2573)（投影片 p. 24）一個 **die** 有多個 plane（例如 2–4 個），還有 page buffer 和周邊電路。

**同一個 die 的 plane 能不能平行工作？可以，但有條件。** [▶ 43:18](https://youtu.be/4VTwOMmsnJY?t=2598) plane **共用** row/column decoder（把位址轉成選哪條線的電路），所以各 plane 的操作必須在**同樣的 WL offset** 才能同時做。[▶ 44:02](https://youtu.be/4VTwOMmsnJY?t=2642) FTL 的一個最佳化目標，就是盡量湊出這種 plane 層級的平行度。

[▶ 44:17](https://youtu.be/4VTwOMmsnJY?t=2657) 一或多個 die 裝在一起，就是 PCB 上看到的那顆 **chip／package**。[▶ 45:15](https://youtu.be/4VTwOMmsnJY?t=2715) **die 之間完全獨立**，可以同時處理不同的請求。只是在晶片外面會共用傳輸線路，講者說後面會講。

> ⚠️ 逐字稿缺字：[▶ 45:41](https://youtu.be/4VTwOMmsnJY?t=2741) 原字幕「inside the NAND flash chip they **can't** work in pattern」。前一句（[▶ 45:20](https://youtu.be/4VTwOMmsnJY?t=2720)）才說不同 die 可以完全獨立工作，所以應是「they **can** work in **parallel**」。

---

## 7. 一頁速查表

### 控制器

| 元件 | 工作 | 為什麼需要 |
|---|---|---|
| HIL | SATA／NVMe，收發請求 | NVMe 是因為 SATA 限制了 SSD 的吞吐量 |
| 寫入緩衝 | 先收資料、先回報完成 | flash 寫入慢；大小受斷電保護的電容限制 |
| L2P 表 | LPA → PPA，粒度 4 KiB | 異地更新後要知道資料在哪；$4\ \text{B} / 4\ \text{KiB} \approx 0.1\%$ |
| GC | 選 victim → 搬有效頁 → 擦除 | 異地更新留下無效頁 |
| 磨損平均 | 把 P/E 次數攤平 | 每個 block 壽命有限 |
| Refresh | 重寫放太久的頁 | 電子會漏 |
| 隨機化 | 用 key 打散資料 | 避開容易出錯的資料樣式 |
| ECC | 加 parity，例如 72 bit／1 KiB | 修正錯誤；失敗就調 $V_{\text{REF}}$ 重讀 |

### Cell

| | 寫入（program） | 擦除（erase） |
|---|---|---|
| 電子 | 進浮動閘極 | 回到基板 |
| $V_{\text{TH}}$ | 變高 | 變低 |
| 值 | `0` | `1` |
| 加 $V_{\text{REF}}$ 時 | 不導通 | 導通 |
| 單位 | page | block |

### 階層

| 層級 | 組成 | 投影片的例子 | 重點 |
|---|---|---|---|
| String | 串聯的 cell | 128 顆 | 非目標 cell 加 $V_{\text{PASS}}$ |
| Page | 同一條 WL 的 cell | 16 KiB ＋ α | 讀寫單位 |
| Block | 一組 WL | 128 × 每 cell bit 數（頁） | 擦除單位 |
| Plane | 共用 bitline 的 block | 2,048 個 block | 同 WL offset 才能平行 |
| Die | 多個 plane | 2–4 個 plane | 彼此完全獨立 |
| Package | 一或多個 die | — | PCB 上看到的晶片 |

---

## 8. 與後續集數的連結

（集數依影片標題對應，做到該集時再核對。）

| 本集觀念 | 後面在哪裡用到 |
|---|---|
| $V_{\text{TH}}$、$V_{\text{REF}}$、page 讀寫 | 第 2 集：NAND flash 的讀寫操作 |
| L2P 對照表、plane 平行 | 第 3 集：進階 flash 指令與位址對照 |
| String 串聯、一次動作整條 WL | 第 4 集：在 NAND flash 裡面做運算 |
| 控制器的多核心與 DRAM | 第 5 集：在儲存裝置裡面做運算 |
| SSD 整體架構 | 第 6 集：MQSim 模擬器 |
| 異地更新、無效頁 | 第 7 集：垃圾回收 |
| 主機請求佇列、讀寫延遲差距 | 第 9 集：NVMe SSD 的公平排程 |

---

## 附：本集一句話總結

> **flash 不能覆寫，又只能整塊擦除，所以 SSD 靠 FTL 把資料寫到新的地方、用 L2P 表記住位置、再用 GC 回收舊頁；而 cell 會漏電、會磨損，所以還要 ECC、refresh 和磨損平均。**

---

## ⚠️ 待確認清單

1. [▶ 16:26](https://youtu.be/4VTwOMmsnJY?t=986) 較粗的 L2P 對照粒度，字幕寫「60 kilobyte」，可能是 16 KiB，投影片沒有這個數字。

---

*筆記依據 Dr. Mohammad Sadrosadati「Modern Solid-State Drives」Lecture 1 錄影逐字稿（英文自動字幕，46:57）與投影片 `pns_modern_ssds_spring2023_2nd_before_meeting.pdf` pp. 1–24 整理。*
