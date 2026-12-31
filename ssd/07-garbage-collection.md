---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 7
lecture: Lecture 7
date: 2023-05-19
video: https://youtu.be/UEsS3BQSDHQ
notes: 投影片 `pns_modern_ssds_spring2023_8th_after_meeting.pdf` pp. 1–83
---

# 第 7 集 · Lecture 7：垃圾回收（garbage collection） [▶ 影片](https://youtu.be/UEsS3BQSDHQ)

← 上一集：[06](06-mqsim-ssd-simulator.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[08](08-cutting-edge-ssd-research.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 7 集
> **講者**：Dr. Mohammad Sadrosadati（ETH Zürich SAFARI 研究群）
> **來源**：YouTube 錄影逐字稿（50:35，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_8th_after_meeting.pdf` pp. 1–83（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep07.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：「P&S modern SSDs」聽成 pianist modern ssds，「SSD」聽成 SSC，「FTL」聽成 fcl／FTA／FDL／ftn，「NAND flash」聽成 net flagships／non-flash，「free pages」聽成 three pages，「TRIM command」聽成 three command／stream command，「KiB」聽成 kilowatt，「multi-plane」聽成 multiplaying／multiplayer，「superblock」聽成 super blood，「invalid」聽成 in value，「DRAM」聽成 theorem／data。正文一律依投影片還原，不再逐處標註。

> flash 不能原地改寫，所以舊資料會留在原地變垃圾。這一集講怎麼**回收垃圾**，為什麼它會讓 SSD 突然變慢，還有兩個實務問題：**小寫入**怎麼不浪費，以及**兩個 plane** 怎麼一起管。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. 為什麼會有垃圾](#1-為什麼會有垃圾)
- [2. 垃圾回收怎麼做](#2-垃圾回收怎麼做)
  - [2.1 流程](#21-流程)
  - [2.2 兩個細節](#22-兩個細節)
  - [2.3 兩種代價](#23-兩種代價)
- [3. GC 對效能的影響](#3-gc-對效能的影響)
  - [3.1 有多慢？](#31-有多慢)
  - [3.2 三個症狀](#32-三個症狀)
  - [3.3 四種對策](#33-四種對策)
- [4. 小寫入的浪費](#4-小寫入的浪費)
  - [4.1 大小對不上](#41-大小對不上)
  - [4.2 用 16 KiB 為單位映射：浪費](#42-用-16-kib-為單位映射浪費)
  - [4.3 解法：細粒度映射 ＋ page buffer](#43-解法細粒度映射--page-buffer)
  - [4.4 代價](#44-代價)
- [5. Multi-plane 與 superblock](#5-multi-plane-與-superblock)
  - [5.1 複習：multi-plane 的條件](#51-複習multi-plane-的條件)
  - [5.2 各挑各的會出事](#52-各挑各的會出事)
  - [5.3 Superblock：綁在一起管](#53-superblock綁在一起管)
  - [5.4 還可以綁更大](#54-還可以綁更大)
- [6. 一頁速查表](#6-一頁速查表)
- [7. 與後續集數的連結](#7-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 複習 | [▶ 00:53](https://youtu.be/UEsS3BQSDHQ?t=53) | pp. 2–4 |
| 寫入與更新的例子 | [▶ 04:23](https://youtu.be/UEsS3BQSDHQ?t=263) | pp. 5–26 |
| 垃圾回收怎麼做 | [▶ 09:45](https://youtu.be/UEsS3BQSDHQ?t=585) | pp. 27–35 |
| 效能問題與對策 | [▶ 15:32](https://youtu.be/UEsS3BQSDHQ?t=932) | pp. 36–37 |
| 小寫入與細粒度映射 | [▶ 22:47](https://youtu.be/UEsS3BQSDHQ?t=1367) | pp. 38–63 |
| Multi-plane 與 superblock | [▶ 38:18](https://youtu.be/UEsS3BQSDHQ?t=2298) | pp. 64–82 |

---

## 1. 為什麼會有垃圾

（投影片 pp. 5–26）例子：16 個邏輯頁，SSD 裡有 5 個 block、每個 4 頁，共 20 頁。多出來的 4 頁是 **over-provisioning（預留空間）**，對效能和壽命很重要。

這一段先假設邏輯 block 和實體頁一樣大（4 KiB）。

1. [▶ 04:32](https://youtu.be/UEsS3BQSDHQ?t=272) 寫位址 0 → 放到第一個空頁 PPA 0
2. [▶ 05:46](https://youtu.be/UEsS3BQSDHQ?t=346) 連續寫位址 4～15 → **不會**放到 PPA 4～15，而是接著寫 PPA 1、2、3…

為什麼不照位址放？只有一個**寫入點（write point）**：一次只開少數 block，而且 block 內要照順序寫（見[第 3 集](03-advanced-commands-and-address-mapping.md)）。

位址對不上了，所以需要**映射表（L2P）**：LPA → PPA。

3. [▶ 08:10](https://youtu.be/UEsS3BQSDHQ?t=490) 把位址 0 更新好幾次 → 每次都寫到新的空頁（**out-of-place write**），舊的標成**無效（invalid）**，改映射表

這樣一直寫，空頁遲早用完。[▶ 09:37](https://youtu.be/UEsS3BQSDHQ?t=577)

---

## 2. 垃圾回收怎麼做

### 2.1 流程

[▶ 09:45](https://youtu.be/UEsS3BQSDHQ?t=585)（投影片 p. 27）**垃圾回收（garbage collection，GC）**：把無效的頁變回空頁。

麻煩在於：擦除是一整個 block。受害的 block 裡可能還有**有效**頁，要先搬走。

![GC 的步驟](figs/ep07-gc-steps.png)

（投影片 pp. 28–35）

1. **挑受害者（victim）**：[▶ 11:31](https://youtu.be/UEsS3BQSDHQ?t=691) **greedy** 策略挑無效頁最多的 block，因為要搬的最少。這需要一張**狀態表（status table）**，記每頁是空（F）、有效（V）、無效（I）
2. **搬有效頁**：讀出來，寫到目前的寫入點
3. **更新映射表**
4. **擦除**，狀態改成全空

### 2.2 兩個細節

**怎麼知道搬走的這頁是哪個邏輯位址？** 【口頭】[▶ 14:13](https://youtu.be/UEsS3BQSDHQ?t=853) 映射表只能從 LPA 查 PPA。反過來查，靠每頁旁邊的**備用區（out-of-band，OOB）**：寫入時順便把 LPA 記在那裡。

**不要馬上擦。** [▶ 14:53](https://youtu.be/UEsS3BQSDHQ?t=893) 擦完如果放著不寫，會有 **open-block 問題**（可靠度變差，見[第 3 集](03-advanced-commands-and-address-mapping.md)）。所以等到真的要寫新資料前才擦，叫 **lazy erase**。

【口頭】[▶ 15:08](https://youtu.be/UEsS3BQSDHQ?t=908) 但最好能預測，稍微提早一點擦，免得讓寫入等擦除。

### 2.3 兩種代價

- **效能**：$\left(t_{\text{READ}} + t_{\text{PROG}}\right) \times \text{有效頁數}$，再加一次擦除
- **壽命**：搬資料也是寫入，消耗 P/E 次數

【口頭】[▶ 10:56](https://youtu.be/UEsS3BQSDHQ?t=656) 用**寫入放大（write amplification）**來量：

$$
\text{寫入放大} = \frac{\text{flash 實際寫入量}}{\text{主機要求的寫入量}}
$$

理想是 1。GC 搬得愈多，數字愈大。

---

## 3. GC 對效能的影響

### 3.1 有多慢？

[▶ 15:32](https://youtu.be/UEsS3BQSDHQ?t=932)（投影片 p. 36）一個 block 576 頁，只有 5% 有效；$t_R = 100$ µs，$t_{\text{PROG}} = 700$ µs，$t_{\text{BERS}} = 5$ ms。

$$
576 \times 0.05 = 28.8 \ \Rightarrow\ \text{約 } 28 \text{ 頁}
$$

$$
28 \times \left(100 + 700\right) + 5000 = 27{,}400\ \mu s \approx 27\ \text{ms}
$$

比一次讀取（0.1 ms）慢**兩個數量級**以上。而且**搬資料**才是大宗（22.4 ms），不是擦除（5 ms）。

### 3.2 三個症狀

如果 GC 一旦開始就不能停（atomic）[▶ 16:59](https://youtu.be/UEsS3BQSDHQ?t=1019)，使用者的請求就得等：

- **長尾延遲（long tail latency）**：大部分很快，少數特別慢
- **效能忽快忽慢**
- **吵鬧的鄰居（noisy neighbor）** [▶ 17:43](https://youtu.be/UEsS3BQSDHQ?t=1063)：A 程式只讀，B 程式一直寫。B 引發的 GC，讓 A 也變慢。這是**公平性**問題

### 3.3 四種對策

（投影片 p. 37）

| 對策 | 怎麼做 | 問題 |
|---|---|---|
| **TRIM**（UNMAP、discard）[▶ 18:42](https://youtu.be/UEsS3BQSDHQ?t=1122) | 作業系統刪檔時，告訴 SSD 這些位址不要了 → GC 不用搬它們 | |
| **Background GC** [▶ 19:52](https://youtu.be/UEsS3BQSDHQ?t=1192) | 趁 SSD 閒著時做 | 閒置時間難預測；**太早做（premature GC）**，剛搬的頁可能馬上就被改掉，白搬 |
| **Progressive GC** [▶ 21:20](https://youtu.be/UEsS3BQSDHQ?t=1280) | 切成小步。搬一頁，服務一個請求，再搬一頁 | |

【口頭】[▶ 21:52](https://youtu.be/UEsS3BQSDHQ?t=1312) progressive GC 對降低長尾延遲很有效，現在的 SSD 大概都有做。

沒有 TRIM 會怎樣？檔案刪了，SSD 不知道，GC 還是會很認真地把垃圾搬來搬去。

---

## 4. 小寫入的浪費

### 4.1 大小對不上

[▶ 22:47](https://youtu.be/UEsS3BQSDHQ?t=1367)（投影片 p. 39）

- flash 的頁：從 256 bytes 一路變大到 **16 KiB**（省面積、頻寬高）
- 檔案系統的 block：從 512 bytes 變成 **4 KiB**

為什麼作業系統不也改成 16 KiB？【口頭】[▶ 23:36](https://youtu.be/UEsS3BQSDHQ?t=1416) 因為它跟記憶體管理的頁（4 KiB）綁在一起。改大會多讀沒用的資料，也會把有用的資料擠出 page cache。

### 4.2 用 16 KiB 為單位映射：浪費

（投影片 pp. 40–52）把 4 KiB 位址拆成兩段：最低 2 bit 是**頁內 offset**，其他是**16 KiB 頁號**。

例：位址 `7` ＝ `0b0111` → 頁號 `01` ＝ 1，offset `11` ＝ 3。

![小寫入](figs/ep07-small-writes.png)

1. A → 位址 4（頁號 1，offset 0）→ 寫 PPA 0，後面 12 KiB 空著
2. B、C → 位址 1、2（頁號 0）→ 寫 PPA 1 的中間兩格
3. D → 位址 7（頁號 1，offset 3）→ 得把 A 讀出來，跟 D 合併，寫到 PPA 2

課堂上的三個問答（講者自問自答）：

| 問題 | 答案 |
|---|---|
| 為什麼 B、C 要寫在頁的**中間**？[▶ 27:49](https://youtu.be/UEsS3BQSDHQ?t=1669) | 映射表只記 16 KiB 頁號，offset 必須保持不變，不然找不到 |
| 為什麼不把 B、C 塞進 PPA 0 的空位？[▶ 28:15](https://youtu.be/UEsS3BQSDHQ?t=1695) | PPA 0 已經代表邏輯位址 4～7，B、C 是 1、2，不屬於它 |
| D 屬於 PPA 0，為什麼不能直接寫進空位？[▶ 29:47](https://youtu.be/UEsS3BQSDHQ?t=1787) | 空位其實已經被**隨機資料**寫過了；而且 PPA 1 已經寫了，回頭寫 PPA 0 違反**寫入順序**。（SLC 可以放寬） |

第 3 步叫 **read-modify-write**：多讀、多寫，浪費壽命。總共 **3 次寫＋1 次讀**，只為了 4 筆 4 KiB。

### 4.3 解法：細粒度映射 ＋ page buffer

[▶ 31:55](https://youtu.be/UEsS3BQSDHQ?t=1915)（投影片 pp. 53–62）

- **映射表改用 4 KiB 為單位**：每一小塊都有自己的實體位址，想放哪就放哪
- **先存在 page buffer**，湊滿 16 KiB 再一次寫進去

結果：同樣的例子，只要 **1 次寫**。

> 注意：這裡的 page buffer 是 SSD 裡用 DRAM／SRAM 做的寫入緩衝，不是 flash 晶片裡每個 plane 的那個 page buffer。

### 4.4 代價

[▶ 34:51](https://youtu.be/UEsS3BQSDHQ?t=2091)（投影片 p. 63）

**映射表變 4 倍大**（每筆 4 bytes）：

$$
\frac{4\ \text{B}}{16\ \text{KiB}} \approx 0.025\%
\qquad
\frac{4\ \text{B}}{4\ \text{KiB}} \approx 0.1\%
$$

所以 2 TB 的 SSD 要 2 GB DRAM，16 TB 就要 16 GB。更貴、更耗電。這就是[第 1 集](01-ssd-organization-and-nand-basics.md)「DRAM 約為容量 0.1%」的由來。

**斷電會掉資料** [▶ 36:01](https://youtu.be/UEsS3BQSDHQ?t=2161)：page buffer 是揮發性的。兩種解法：

- 裝**電容（power-loss capacitor）**，斷電時還有一點電，來得及寫進 flash
- 【口頭】[▶ 37:00](https://youtu.be/UEsS3BQSDHQ?t=2220) 拿一部分 flash 當 **SLC 快取**做緩衝，資料本來就不會掉，再慢慢搬到 TLC／QLC

雖然有代價，好處太大，現代 SSD 幾乎都用細粒度映射。

---

## 5. Multi-plane 與 superblock

### 5.1 複習：multi-plane 的條件

[▶ 38:18](https://youtu.be/UEsS3BQSDHQ?t=2298)（投影片 p. 65）plane 之間共用解碼器，所以要同時做事，必須：

1. **同一種動作**
2. **同樣的頁 offset**

寫入時，先在 buffer 裡湊滿「plane 數」那麼多頁，再一次寫下去。[▶ 40:31](https://youtu.be/UEsS3BQSDHQ?t=2431) 前提是**每個 plane 的寫入點都在同一個 offset**。

### 5.2 各挑各的會出事

（投影片 pp. 73–77）兩個 plane，各自用 greedy 挑受害者：

![superblock GC](figs/ep07-superblock-gc.png)

左邊：plane 0 挑 Block 2（搬 3 頁），plane 1 挑 Block 1（搬 1 頁），共 4 頁。

- 理想：2 次 multi-plane 讀 ＋ 2 次 multi-plane 寫
- 實際：4 次單 plane 讀 ＋ 1 次 multi-plane 寫 ＋ 2 次單 plane 寫

更糟的是**後遺症** [▶ 45:03](https://youtu.be/UEsS3BQSDHQ?t=2703)：

- plane 0 寫到第 4 頁，plane 1 才寫到第 2 頁 → 要再一起寫，plane 1 得丟掉（或先用掉）第 2、3 頁
- 下一輪的開放 block 也不同步

### 5.3 Superblock：綁在一起管

[▶ 46:24](https://youtu.be/UEsS3BQSDHQ?t=2784)（投影片 pp. 78–81）**Superblock**：把不同 plane 裡**編號相同**的 block 綁成一組。挑受害者、寫入、擦除都以組為單位。

Greedy 改成比「整組的無效頁總數」：Superblock 1 有 $2 + 7 = 9$，最多，選它。

| | 各挑各的 | Superblock |
|---|---|---|
| 要搬 | 4 頁 | 7 頁 |
| 讀 | 4 次單 plane | 5 次單 plane ＋ 1 次 multi-plane |
| 寫 | 1 次 multi-plane ＋ 2 次單 plane | 3 次 multi-plane（剩 1 頁留在 buffer） |
| 以後 | 寫入點錯開 | **一直能用 multi-plane 寫** |

這是取捨：眼前搬比較多，長期寫得比較快。[▶ 49:14](https://youtu.be/UEsS3BQSDHQ?t=2954) 現代 FTL 大多選 superblock。

> 投影片 p. 80 圖上寫「3 MRs」，依內容是寫入，應為 3 MWs（p. 81 就寫成 3 MWs）。

### 5.4 還可以綁更大

（投影片 p. 82）superblock 不一定只跨 plane，也可以跨 die、跨晶片。投影片留了一個問題：「offset 要在 die 層級管，還是整顆 SSD 一起管？」課堂沒有給答案，只說這需要 FTL 好好管理。

---

## 6. 一頁速查表

| 概念 | 重點 | 關鍵一步 |
|---|---|---|
| GC | 挑 block → 搬有效頁 → 改映射表 → 擦 | 有效頁愈少愈便宜 |
| Greedy | 挑無效頁最多的 | 要維護狀態表 |
| 反向查 LPA | 記在頁的備用區 | 寫入時一起存 |
| Lazy erase | 要寫之前才擦 | 避免 open-block 問題 |
| 寫入放大 | 實際寫 ÷ 主機寫 | GC 愈多愈大 |
| GC 延遲 | $28 \times 800 + 5000 \approx 27$ ms | 搬資料佔大宗 |
| TRIM | 刪檔時告訴 SSD | 不用搬垃圾 |
| Progressive GC | 切小步，中間服務使用者 | 減少長尾 |
| 細粒度映射 | 4 KiB 一筆，先湊滿再寫 | 3 寫 1 讀 → 1 寫；DRAM 0.1% |
| Superblock | 同編號 block 綁一組 | 寫入點永遠對齊 |

---

## 7. 與後續集數的連結

| 本集觀念 | 後面在哪裡用到 |
|---|---|
| GC 讓別人變慢（noisy neighbor） | [第 9 集](09-flin-fair-nvme-scheduling.md)：FLIN 的 GC 干擾 |
| 每次擦除都有成本 | [第 8 集](08-cutting-edge-ssd-research.md) |
| 完整回顧 SSD 與 flash | [第 10 集](10-flash-memory-and-ssds-full-lecture.md) |

---

## 附：本集一句話總結

> **flash 不能原地改，所以要一直搬家和打掃；打掃的成本在「搬有效頁」，而好的 FTL 靠 TRIM、切小步、湊滿再寫、superblock，把這個成本藏起來。**

---

*筆記依據 Dr. Mohammad Sadrosadati（ETH Zürich SAFARI 研究群）「Lecture 7: Garbage Collection」錄影逐字稿（英文自動字幕，50:35）與 投影片 `pns_modern_ssds_spring2023_8th_after_meeting.pdf` pp. 1–83 整理。*
