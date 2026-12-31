---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 8
lecture: Lecture 8
date: 2023-05-26
video: https://youtu.be/x_lAfyA1wPQ
notes: 投影片 `pns_modern_ssds_spring2023_m8a`、`m8b`、`m8c`、`m8d`（皆為 `_before_meeting.pdf`，共 117 頁）
---

# 第 8 集 · Lecture 8：SSD 前沿研究——Read-Retry、Evanesco、DeepSketch [▶ 影片](https://youtu.be/x_lAfyA1wPQ)

← 上一集：[07](07-garbage-collection.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[09](09-flin-fair-nvme-scheduling.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 8 集
> **講者**：Dr. Jisung Park（ETH Zürich SAFARI 研究群）
> **來源**：YouTube 錄影逐字稿（49:15，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_m8a`、`m8b`、`m8c`、`m8d`（皆為 `_before_meeting.pdf`，共 117 頁）（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【推算】` 不是逐字稿內容，是依逐字稿或投影片推論、計算出來的
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep08.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：這集字幕品質較好，零星錯誤有「PR²」聽成 PR square／PR scale，「AR²」聽成 AR square／ARSC／AR scale，「Evanesco」聽成 FNS code，「Finesse」聽成 PhishNet／Phoenix，「pLock／bLock」聽成 P lock／B lock，「DNN model」聽成 DNA model，「10K P/E cycles」聽成 10 KPE cycle，「LZ4」等工具名未唸出。正文一律依投影片還原，不再逐處標註。

> 這一集講三篇論文，解決三個不同的問題：
>
> 1. **讀取有時突然變慢** → 讓 read-retry 更快
> 2. **刪掉的資料其實還在** → 讓晶片自己拒絕讀取
> 3. **寫入的資料太多** → 用機器學習找出相似的資料，只存差異

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. 複習：flash 的幾個怪脾氣](#1-複習flash-的幾個怪脾氣)
- [2. 研究一：讓 Read-Retry 更快](#2-研究一讓-read-retry-更快)
  - [2.1 問題：讀取有時慢 10 倍](#21-問題讀取有時慢-10-倍)
  - [2.2 為什麼需要重讀](#22-為什麼需要重讀)
  - [2.3 PR²：管線化](#23-pr²管線化)
  - [2.4 AR²：縮短感測時間](#24-ar²縮短感測時間)
  - [2.5 整體設計與結果](#25-整體設計與結果)
- [3. 研究二：Evanesco，讓刪掉的資料真的消失](#3-研究二evanesco讓刪掉的資料真的消失)
  - [3.1 問題：刪掉不等於不見](#31-問題刪掉不等於不見)
  - [3.2 舊方法為什麼不行](#32-舊方法為什麼不行)
  - [3.3 Evanesco：不毀資料，改成上鎖](#33-evanesco不毀資料改成上鎖)
  - [3.4 SecureSSD：系統層級再省一點](#34-securessd系統層級再省一點)
  - [3.5 結果](#35-結果)
- [4. 研究三：DeepSketch，用機器學習找相似資料](#4-研究三deepsketch用機器學習找相似資料)
  - [4.1 背景：少寫一點](#41-背景少寫一點)
  - [4.2 難題：怎麼找到「很像」的那塊？](#42-難題怎麼找到很像的那塊)
  - [4.3 做法：learning to hash](#43-做法learning-to-hash)
  - [4.4 難處：資料沒有標籤](#44-難處資料沒有標籤)
  - [4.5 結果](#45-結果)
- [5. 一頁速查表](#5-一頁速查表)
- [6. 與後續集數的連結](#6-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 複習 flash 基礎 | [▶ 00:52](https://youtu.be/x_lAfyA1wPQ?t=52) | m8a |
| 研究一：Read-Retry（ASPLOS 2021） | [▶ 05:30](https://youtu.be/x_lAfyA1wPQ?t=330) | m8b |
| 研究二：Evanesco（ASPLOS 2020） | [▶ 18:23](https://youtu.be/x_lAfyA1wPQ?t=1103) | m8c |
| 研究三：DeepSketch（FAST 2022） | [▶ 34:42](https://youtu.be/x_lAfyA1wPQ?t=2082) | m8d |

> 口頭與投影片衝突：講者說 Evanesco「發表於 FAST 2020」[▶ 18:32](https://youtu.be/x_lAfyA1wPQ?t=1112)，投影片（m8a p. 2、m8c p. 2）寫 **ASPLOS 2020**，以投影片為準。

影片後段的 DeepSketch 是一段完整的研討會演講，有自己的開場。

---

## 1. 複習：flash 的幾個怪脾氣

（投影片 m8a）細節在[第 1 集](01-ssd-organization-and-nand-basics.md)和[第 2 集](02-nand-read-program-and-sensing.md)，這裡只列三篇論文會用到的：

| 特性 | 說明 |
|---|---|
| 電壓存資料 | $V_{\text{TH}}$ 低於參考電壓讀到 `1`，高於讀到 `0` |
| 多 bit | TLC 一顆存 3 bit，**一條 WL 有 3 頁** |
| **漏電（retention loss）** [▶ 02:01](https://youtu.be/x_lAfyA1wPQ?t=121) | 電子會慢慢跑掉，$V_{\text{TH}}$ 下降，久了就讀錯 |
| **壽命** [▶ 02:32](https://youtu.be/x_lAfyA1wPQ?t=152) | P/E 次數多了更會漏。1K 次時放一年沒事，10K 次時放一年很可能出錯 |
| 先擦才能寫 [▶ 00:22](https://youtu.be/x_lAfyA1wPQ?t=22) | 寫入只能讓電壓**升高**，所以可以把 `1` 改成 `0`，不能把 `0` 改回 `1` |

最後一點請記住，第 3 節會用到。

---

## 2. 研究一：讓 Read-Retry 更快

### 2.1 問題：讀取有時慢 10 倍

[▶ 05:41](https://youtu.be/x_lAfyA1wPQ?t=341)（m8b pp. 3–4）讀 4 KiB 通常約 100 µs，但有時超過 **1 ms**。原因之一是 SSD 內部的 **read-retry（重讀）**。

### 2.2 為什麼需要重讀

[▶ 08:20](https://youtu.be/x_lAfyA1wPQ?t=500)（m8b pp. 5–12）

1. 漏電、干擾讓 $V_{\text{TH}}$ 分布**移動、變寬**，跨過參考電壓的 cell 就會讀錯
2. **ECC**（在控制器裡）可以修一些錯。TLC 的狀態擠得很近，很容易錯，所以 ECC 要很強
3. 但 ECC 愈強愈慢、愈大、愈耗電，不能無限加強
4. 錯太多，ECC 修不了 → **換一組參考電壓再讀一次**

> 口頭與投影片衝突：[▶ 10:11](https://youtu.be/x_lAfyA1wPQ?t=611) 字幕是「每 1 KB 修 8 個 bit」，投影片 p. 10 是「約 **80** 個」，應為聽寫錯誤。

一次重讀有三步：感測（$t_R$）→ 傳到控制器（$t_{\text{DMA}}$）→ ECC 解碼（$t_{\text{ECC}}$）。重讀 $N$ 次：

$$
t_{\text{RETRY}} = N \times \left(t_R + t_{\text{DMA}} + t_{\text{ECC}}\right)
$$

$N$ 最多可以到 25（m8b p. 16）。

![Read-retry 的加速](figs/ep08-read-retry.png)

### 2.3 PR²：管線化

[▶ 12:30](https://youtu.be/x_lAfyA1wPQ?t=750)（m8b pp. 16–18）**觀察**：第一次讀失敗後，通常要重讀好幾次。

**做法**：不等 ECC 結果，感測一結束就**先開始下一次**（speculative，先猜它會失敗）。傳資料和 ECC 就跟下一次感測重疊：

$$
t_{\text{RETRY}}' = N \times t_R + t_{\text{DMA}} + t_{\text{ECC}}
$$

每一步大約省 **30%**。

### 2.4 AR²：縮短感測時間

[▶ 13:11](https://youtu.be/x_lAfyA1wPQ?t=791)（m8b pp. 20–25）**觀察**：重讀成功的那一次，用的參考電壓已經很接近最好的，錯誤很少。例如只有 23 個錯，而 ECC 能修 72 個。**餘裕很大。**

**做法**：把餘裕拿去換速度。感測做快一點（$t_R \to \alpha \cdot t_R$，$\alpha < 1$），會多錯幾個 bit，但沒關係：

$$
t_{\text{RETRY}}'' = N \times \alpha \times t_R + t_{\text{DMA}} + t_{\text{ECC}}
$$

[▶ 15:05](https://youtu.be/x_lAfyA1wPQ?t=905) 唯一的條件：**最後一次**的錯誤數仍要低於 ECC 能力。前面幾次本來就會失敗，多錯幾個沒差。但如果害最後一次也失敗，就要多重讀一次，反而更慢。

160 顆真晶片測試 [▶ 15:24](https://youtu.be/x_lAfyA1wPQ?t=924)：最糟的條件下，$t_R$ 也能安全減少至少 **25%**。

### 2.5 整體設計與結果

[▶ 16:16](https://youtu.be/x_lAfyA1wPQ?t=976)（m8b pp. 27–30）廠商先測好一張表：P/E 次數 × 放多久 → 最佳 $t_R$。讀失敗時，韌體查表，用這個 $t_R$ 做 AR²＋PR²。

> 講者認為最有趣的一點 [▶ 17:12](https://youtu.be/x_lAfyA1wPQ?t=1032)：強 ECC 本來是為了**避免**重讀；但真的要重讀時，它又提供了餘裕，讓重讀**變快**。

結果（MQSim，12 種工作，m8b p. 32）：

| 跟誰比 | 回應時間最多縮短 | 平均縮短 |
|---|---|---|
| 沒有任何重讀優化的高階 SSD | 51% | 35% |
| 當時最好的重讀優化 | 32% | 17% |

---

## 3. 研究二：Evanesco，讓刪掉的資料真的消失

### 3.1 問題：刪掉不等於不見

[▶ 18:37](https://youtu.be/x_lAfyA1wPQ?t=1117)（m8c pp. 3–7）改檔案或刪檔案時，舊的頁只是標成**無效**，資料還在。要等垃圾回收才會真的擦掉；如果之後都沒再寫東西，就會**一直留著**。

攻擊方法 [▶ 20:26](https://youtu.be/x_lAfyA1wPQ?t=1226)：拆下 SSD → 把晶片拆焊下來 → 用自製的控制器直接讀 → 用鑑識工具還原所有刪過的版本。

![三種處理方法](figs/ep08-evanesco.png)

### 3.2 舊方法為什麼不行

**立刻擦掉** [▶ 20:58](https://youtu.be/x_lAfyA1wPQ?t=1258)（m8c pp. 8–9）：擦除是一整個 block（超過 1,000 頁），要先搬走所有有效頁。太慢，也傷壽命；還沒用的空頁也白白被擦掉。

**Scrubbing（重寫）** [▶ 21:48](https://youtu.be/x_lAfyA1wPQ?t=1308)（m8c pp. 10–17）：把那一頁全部寫成 `0`。寫入只能升電壓，所以「全部變 0」做得到，不用擦。FAST 2011 提出時看似解決了，但現在的晶片：

1. 一條 WL 有好幾頁。重寫會把**同一條 WL 的其他頁一起毀掉**，還是要先搬
2. 會**干擾隔壁的 WL**，讓它更容易出錯

### 3.3 Evanesco：不毀資料，改成上鎖

[▶ 24:29](https://youtu.be/x_lAfyA1wPQ?t=1469)（m8c pp. 19–20）讓晶片**自己知道**哪些頁無效，自己拒絕讀取。兩個新命令：

| 命令 | 鎖什麼 | 時間 |
|---|---|---|
| **pLock** | 一頁 | 100 µs |
| **bLock** | 整個 block | 300 µs |

讀到鎖住的頁，晶片只回傳全 `0`。

為什麼要做在晶片裡？[▶ 25:44](https://youtu.be/x_lAfyA1wPQ?t=1544) 因為攻擊者可以換掉控制器和韌體。旗標也必須是**非揮發性**的，拔電還在。

**怎麼做得很便宜**（m8c pp. 21–27）：

- **旗標放在備用 cell** [▶ 26:37](https://youtu.be/x_lAfyA1wPQ?t=1597)：每條 WL 本來就有備用 cell（放 ECC 等）。拿幾顆當旗標：擦除狀態＝可讀，寫過＝上鎖。旗標用 SLC 模式，抗干擾
- **資料出口加一個開關** [▶ 28:22](https://youtu.be/x_lAfyA1wPQ?t=1702)：讀到旗標是「上鎖」，就切斷 page buffer 和輸出之間的連線

不碰資料 cell，所以不用搬資料、也不干擾別人。

【推算】鎖不會打不開嗎？旗標跟資料在同一個 block，垃圾回收擦掉整個 block 時，旗標跟著變回「可讀」，但那時資料也已經擦掉了。

（bLock 的電路課堂沒細講，要看論文。）

### 3.4 SecureSSD：系統層級再省一點

[▶ 29:57](https://youtu.be/x_lAfyA1wPQ?t=1797)（m8c pp. 28–30）pLock 要 100 µs，跟讀一頁差不多，不能亂用：

1. **Lock Manager 挑命令**：block 裡還有很多有效頁 → 一頁頁 pLock；全部都是無效頁 → 一次 bLock
2. **只鎖需要保密的資料**：應用程式開檔時標示「這個不敏感」（投影片用 `O_INSEC` 旗標），一路傳到 SSD，刪除時就不用鎖

### 3.5 結果

（m8c pp. 32–33）跟完全沒有保護的 SSD 比：

| | 效能 | 寫入放大（WAF） |
|---|---|---|
| 立刻擦除（erSSD） | 只剩 0.07%～3.4% | 約 185～320 倍 |
| Scrubbing（scrSSD） | 只剩 20%～56% | 約 1.5～4.4 倍 |
| **SecureSSD** | **89%～98%**（最多慢 11%） | 1 倍，沒有增加 |

【口頭】[▶ 32:50](https://youtu.be/x_lAfyA1wPQ?t=1970) 講者說 WAF 那張圖的刻度有錯，並為此道歉。

---

## 4. 研究三：DeepSketch，用機器學習找相似資料

### 4.1 背景：少寫一點

[▶ 35:09](https://youtu.be/x_lAfyA1wPQ?t=2109)（m8d pp. 4–14）資料中心資料太多（例：Facebook 每天新增 4 PB），所以寫入前先縮小：

![三種資料縮減](figs/ep08-dedup-delta.png)

1. **去重複（deduplication）**：完全一樣就不存，只記位置
2. **差異壓縮（delta compression）**：很像就只存差異。要記得參考的是哪一塊，讀的時候才能還原
3. **無損壓縮（lossless compression）**：都沒有就單純壓縮

三招合起來，比只用 1＋3 可以多縮 **2 倍**以上。

### 4.2 難題：怎麼找到「很像」的那塊？

[▶ 38:29](https://youtu.be/x_lAfyA1wPQ?t=2309)（m8d pp. 15–17）全部掃一遍太慢。

- 去重複可以用**指紋（fingerprint）**：強雜湊（SHA1、MD5）。但差一個 bit，指紋就完全不同，**找不到相似的**
- 所以要用 **sketch**：相似的資料，sketch 也相似

舊方法叫 **super-feature**：從資料中取幾個小片段算雜湊，組合起來。

[▶ 40:23](https://youtu.be/x_lAfyA1wPQ?t=2423) 問題：**很像**的找得到，**有點像**的會漏掉。在一般 PC 的工作上，效果只有「全部掃一遍」的 60%。

### 4.3 做法：learning to hash

[▶ 40:54](https://youtu.be/x_lAfyA1wPQ?t=2454)（m8d pp. 19–23）從圖片搜尋借來的技巧：

1. 訓練神經網路幫圖片分類
2. 兩張圖分到同一類 → 網路**最後一層隱藏層**的反應也很像
3. 把那一層變成 0／1 → 就是相似雜湊

DeepSketch 把「產生 sketch」換成這種網路。

### 4.4 難處：資料沒有標籤

[▶ 41:53](https://youtu.be/x_lAfyA1wPQ?t=2513)（m8d p. 24）圖片有「貓、狗」等類別；但這裡是任意的 4 KiB 二進位資料，沒有類別，可能的樣子有 $2^{4096 \times 8}$ 種。

所以要**自己先分群，再訓練**（m8d pp. 25–31）：

**① 分群：DK-Clustering** [▶ 43:25](https://youtu.be/x_lAfyA1wPQ?t=2605)
- K-means 要先決定分幾群 $K$，但不知道；階層式分群太慢太吃記憶體
- 改成**動態調整 $K$**，重複兩步：先粗分並丟掉沒有同伴的 → 找每群最好的代表，不像的踢出去，下一輪重分

**② 讓每群一樣大** [▶ 44:07](https://youtu.be/x_lAfyA1wPQ?t=2647)
- 最大的 10% 群佔了 48% 的資料，會讓網路偏心
- 太大的群隨機抽；太小的群加入「稍微改過」的資料

**③ 兩步訓練** [▶ 44:53](https://youtu.be/x_lAfyA1wPQ?t=2693)
- 先訓練分類，再把學到的權重拿去訓練「產生雜湊」的網路（方法來自 GreedyHash）
- 網路很小：3 層卷積＋2 層全連接

### 4.5 結果

（m8d pp. 33–36）對手是 **Finesse**（FAST 2019，最好的 super-feature 方法）。

- 縮減率最多好 **33%**，平均 21%
- 沒拿來訓練的工作（Stack Overflow 資料庫）也有效，而 Finesse 對它幾乎沒用
- 兩個**合起來用**更好，表示它們互補 [▶ 47:24](https://youtu.be/x_lAfyA1wPQ?t=2844)
- 離理想值還有一段距離
- **缺點：比較慢** [▶ 47:57](https://youtu.be/x_lAfyA1wPQ?t=2877)。主因是搜尋相似 sketch（approximate nearest neighbor search）。講者認為以後可以用硬體加速或更好的資料結構解決

---

## 5. 一頁速查表

| 概念 | 重點 | 關鍵一步 |
|---|---|---|
| Read-retry | 錯太多 → 換參考電壓再讀 | 延遲跟次數成正比 |
| PR² | 不等 ECC，先開始下一次 | $t_{\text{DMA}}$、$t_{\text{ECC}}$ 只算一次，省約 30% |
| AR² | 最後一次 ECC 餘裕大 → 感測做快 | $t_R$ 減 25%；只保證最後一次能修 |
| 資料殘留 | 刪檔只標無效，資料還在 | 拆晶片可以讀回來 |
| Scrubbing 的問題 | 毀掉同 WL 其他頁、干擾隔壁 | TLC 之後就不好用 |
| Evanesco | 備用 cell 當旗標，晶片拒絕輸出 | 不搬資料、不干擾 |
| 指紋 vs sketch | 指紋：一樣才相同；sketch：像就相近 | |
| DeepSketch | 分群 → 訓練 → 隱藏層當雜湊 | 有點像的也找得到，但較慢 |

---

## 6. 與後續集數的連結

| 本集觀念 | 在哪裡用到 |
|---|---|
| 真晶片測試 ＋ 拿可靠度餘裕換好處 | [第 4 集](04-flash-cosmos-in-flash-bitwise.md)：Flash-Cosmos 用一樣的 160 顆晶片方法 |
| 無效頁要等 GC 才擦 | [第 7 集](07-garbage-collection.md) |
| 錯誤來源、ECC、重讀的完整介紹 | [第 10 集](10-flash-memory-and-ssds-full-lecture.md) |

---

## 附：本集一句話總結

> **三篇論文都是先看清楚元件的真實行為，再找便宜的解法：重讀有餘裕就做快一點，刪除的資料上鎖就好不用毀掉，相似的資料讓神經網路來找。**

---

*筆記依據 Dr. Jisung Park（ETH Zürich SAFARI 研究群）「Lecture 8: Cutting-Edge Research in SSDs」錄影逐字稿（英文自動字幕，49:15）與 投影片 `pns_modern_ssds_spring2023_m8a`、`m8b`、`m8c`、`m8d`（皆為 `_before_meeting.pdf`，共 117 頁） 整理。*
