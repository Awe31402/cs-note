---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 5
lecture: Lecture 5
date: 2023-04-28
video: https://youtu.be/29ccy1mJz5I
notes: 投影片 `genstore_pands-ssd-talk.pdf` pp. 1–41（pp. 42–66 為備用頁，課堂沒講）
---

# 第 5 集 · Lecture 5：GenStore——在 SSD 裡先過濾基因資料 [▶ 影片](https://youtu.be/29ccy1mJz5I)

← 上一集：[04](04-flash-cosmos-in-flash-bitwise.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[06](06-mqsim-ssd-simulator.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 5 集
> **講者**：Nika Mansouri Ghiasi（ETH Zürich SAFARI 研究群）
> **來源**：YouTube 錄影逐字稿（43:50，英文自動字幕）＋ 投影片 `genstore_pands-ssd-talk.pdf` pp. 1–41（pp. 42–66 為備用頁，課堂沒講）（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【講義補充】` 投影片有、課堂沒細講
> - `【推算】` 不是逐字稿內容，是依逐字稿或投影片推論、計算出來的
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep05.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：這集字幕品質較好，零星錯誤有「P&S」聽成 PNAS，「ASPLOS」聽成 as Plus，「GenStore」聽成 Gen Store／JStore／Genstore，「chaining」聽成 training，「k-mer」聽成 camera／gamer，「exactly-matching」聽成 clean matching，「in-storage filter」聽成 insert filter，「pipelined manner」聽成 pipeline to miner。正文一律依投影片還原，不再逐處標註。

> 上一集把運算放進 flash 晶片，這一集放進 **SSD 控制器**。例子是基因分析：從 SSD 讀出來的資料，很多其實**一看就知道不用仔細算**。GenStore（ASPLOS 2022）在 SSD 裡就先把它們濾掉，少搬資料，也少做昂貴的比對。
>
> 不懂生物也沒關係，就當成「**把很多短字串，對回一本很厚的書**」。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. 背景：把碎片對回一本書](#1-背景把碎片對回一本書)
  - [1.1 名詞](#11-名詞)
  - [1.2 兩個成本](#12-兩個成本)
- [2. Read mapping 的三個步驟](#2-read-mapping-的三個步驟)
- [3. 動機與目標](#3-動機與目標)
- [4. 哪些 read 可以濾掉？](#4-哪些-read-可以濾掉)
- [5. GenStore-EM：濾掉完全吻合的](#5-genstore-em濾掉完全吻合的)
  - [5.1 困難](#51-困難)
  - [5.2 兩招：k-mer 跟 read 一樣長，然後排序](#52-兩招k-mer-跟-read-一樣長然後排序)
  - [5.3 怎麼掃](#53-怎麼掃)
  - [5.4 索引太大：改存雜湊](#54-索引太大改存雜湊)
  - [5.5 整體流程](#55-整體流程)
- [6. GenStore-NM：濾掉對不上的](#6-genstore-nm濾掉對不上的)
  - [6.1 困難](#61-困難)
  - [6.2 觀察：最貴的，剛好最不需要算](#62-觀察最貴的剛好最不需要算)
- [7. 評估](#7-評估)
  - [7.1 設定](#71-設定)
  - [7.2 結果](#72-結果)
  - [7.3 成本](#73-成本)
  - [7.4 其他結果](#74-其他結果)
- [8. 一頁速查表](#8-一頁速查表)
- [9. 與後續集數的連結](#9-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 背景：基因分析與 read mapping | [▶ 02:13](https://youtu.be/29ccy1mJz5I?t=133) | pp. 2–5 |
| read mapping 三步驟 | [▶ 07:24](https://youtu.be/29ccy1mJz5I?t=444) | p. 10 |
| 動機實驗與設計目標 | [▶ 10:49](https://youtu.be/29ccy1mJz5I?t=649) | pp. 12–14 |
| 兩種可以濾掉的 read | [▶ 13:53](https://youtu.be/29ccy1mJz5I?t=833) | pp. 16–17 |
| GenStore-EM | [▶ 16:21](https://youtu.be/29ccy1mJz5I?t=981) | pp. 20–28 |
| GenStore-NM | [▶ 27:12](https://youtu.be/29ccy1mJz5I?t=1632) | pp. 30–32 |
| 評估 | [▶ 34:04](https://youtu.be/29ccy1mJz5I?t=2044) | pp. 34–38 |

---

## 1. 背景：把碎片對回一本書

### 1.1 名詞

[▶ 02:13](https://youtu.be/29ccy1mJz5I?t=133)（投影片 pp. 2–3）基因分析用在個人化醫療、追蹤疫情、演化研究。

| 名詞 | 意思 | 比喻 |
|---|---|---|
| **Read** | 定序機讀不了整條 DNA，只能讀出很多小片段 | 書被撕成的小紙條 |
| **參考基因體（reference genome）** | 已知的標準序列，人類的超過 30 億個字母 | 一本完整的書 |
| **Read mapping** | 找出每個 read 在參考基因體的哪裡 | 把紙條對回書裡的位置 |
| **Alignment** | 算出 read 和那個位置有多像、差在哪 | 逐字比對 |
| **ASM**（approximate string matching，近似字串比對） | 允許有錯字的比對，很花運算 | 因為紙條可能有錯字 |

差異可能是**定序錯誤**，也可能是真的**基因變異**，後者正是我們想知道的。

### 1.2 兩個成本

[▶ 05:02](https://youtu.be/29ccy1mJz5I?t=302)

1. **運算**：ASM 很貴
2. **搬資料**：動輒幾百萬個 read，要從 SSD 搬到主機

[▶ 05:26](https://youtu.be/29ccy1mJz5I?t=326) 過去的研究（演算法、硬體加速器、過濾器）都在解決第 1 個。運算變快之後，**從儲存裝置搬資料反而變成更大的瓶頸**。

---

## 2. Read mapping 的三個步驟

[▶ 07:24](https://youtu.be/29ccy1mJz5I?t=444)（投影片 p. 10）

![Read mapping 三步驟](figs/ep05-read-mapping.png)

**① Seeding** [▶ 08:36](https://youtu.be/29ccy1mJz5I?t=516)：在 30 億個位置裡一個個找太慢。所以先為參考基因體建**索引（index）**：把所有長度為 $k$ 的子字串（**k-mer**，例如 $k = 15$ 或 $19$）和它們出現的位置記下來。拿 read 裡的 k-mer 去查，查到的位置就是候選，叫 **seed**。

**② Seed filtering／chaining** [▶ 09:45](https://youtu.be/29ccy1mJz5I?t=585)：用便宜的近似分數，刪掉不像的候選。如果全部被刪光，這個 read 就結束了。

**③ Alignment** [▶ 10:17](https://youtu.be/29ccy1mJz5I?t=617)：剩下的才做昂貴的 ASM。

---

## 3. 動機與目標

[▶ 10:49](https://youtu.be/29ccy1mJz5I?t=649)（投影片 pp. 12–13）用真實資料實驗，得到三個觀察：

1. **理想的 SSD 內過濾**，同時減少搬資料和運算，進步很大
2. **在 SSD 外面過濾，效果差很多**：資料還是要搬出來，而且過濾本身會跟 read mapping 搶頻寬、記憶體和運算資源
3. **用了硬體加速器後，I/O 變成更大的瓶頸**，所以 SSD 內過濾愈來愈重要

[▶ 12:43](https://youtu.be/29ccy1mJz5I?t=763) 設計目標：

- **快**：過濾的速度要能跟主機端的 read mapping 重疊進行
- **通用**：短 read、長 read、變異多或少都要能用
- **便宜**：不能加太多硬體

---

## 4. 哪些 read 可以濾掉？

[▶ 13:53](https://youtu.be/29ccy1mJz5I?t=833)（投影片 p. 17）定序機有兩種：

| | 短 read | 長 read |
|---|---|---|
| 準確度 | 高 | 較低 |

對應兩種可以跳過 alignment 的 read：

| 種類 | 為什麼不用比 | 常見於 | 用誰濾 |
|---|---|---|---|
| **完全吻合** | 一字不差，沒有差異可找 | 短 read ＋ 變異少。人類樣本平均約 80% | **GenStore-EM** |
| **對不上** | 沒有任何候選位置 | 長 read（錯誤多）或變異大，例如病毒 | **GenStore-NM** |

【口頭】[▶ 40:18](https://youtu.be/29ccy1mJz5I?t=2418) 對不上的另一個例子：從蘇黎世湖採樣，樣本可能混進採樣者的 DNA。把資料跟**人類**參考基因體比對，是為了找出並剔除污染，所以絕大多數 read 都應該對不上。

---

## 5. GenStore-EM：濾掉完全吻合的

### 5.1 困難

[▶ 16:39](https://youtu.be/29ccy1mJz5I?t=999)（投影片 p. 20）傳統索引要**隨機存取**，而且很大。但是在 SSD 裡：

- flash 的隨機讀取很慢
- SSD 內部的 DRAM 很小，放不下索引

### 5.2 兩招：k-mer 跟 read 一樣長，然後排序

**第一招：read-sized k-mer** [▶ 17:21](https://youtu.be/29ccy1mJz5I?t=1041)。既然要找「完全吻合」，就直接拿**整個 read** 當一個 k-mer。每個 read 只要查 **1 次**，不用查好幾次。

**第二招：兩邊都排序** [▶ 17:54](https://youtu.be/29ccy1mJz5I?t=1074)。因為每個 read 只查一次，就可以把 read 和索引**都按字母順序排好**，然後兩張表一起**從頭掃到尾**。隨機存取變成循序存取。

【口頭】[▶ 19:45](https://youtu.be/29ccy1mJz5I?t=1185) 傳統做法沒辦法這樣：每個 read 有好幾個 k-mer，散在索引各處，排序也沒用。

### 5.3 怎麼掃

[▶ 20:22](https://youtu.be/29ccy1mJz5I?t=1222)（投影片 pp. 22–26）

![GenStore-EM 的循序比對](figs/ep05-genstore-em-scan.png)

| 比較結果 | 意思 | 動作 |
|---|---|---|
| read ＝ k-mer | 完全吻合 | **濾掉**，兩邊都往下 |
| read ＞ k-mer | 這個 k-mer 沒人要了 | 只有索引往下 |
| read ＜ k-mer | 已經超過，這個 read 找不到了 | **送主機**做完整比對，read 往下 |

這就是合併兩個排好序的清單（merge）。硬體只要一個比較器。

### 5.4 索引太大：改存雜湊

[▶ 22:35](https://youtu.be/29ccy1mJz5I?t=1355)（投影片 p. 27）$k = 150$ 的索引，人類要 **126 GB**，因為不重複的 k-mer 很多，每個又很長。

改成存**強雜湊值（strong hash）**：用雜湊值排序，也用它當指紋來比對。大小縮成 $\dfrac{126}{3.9} \approx 32$ GB。

[▶ 24:28](https://youtu.be/29ccy1mJz5I?t=1468) 還是比傳統索引大，但 SSD 容量大、內部頻寬高，又是循序讀取，所以可行。講者說這是**軟硬體協同設計（hardware-software co-design）**：看清楚硬體擅長什麼，再去改演算法。

> 【講義補充】備用頁 p. 58：傳統索引（$k = 15$）加參考基因體約 7 GB。

### 5.5 整體流程

[▶ 25:49](https://youtu.be/29ccy1mJz5I?t=1549)（投影片 p. 28）

1. 兩張表平均分散在所有通道、die、plane，用**滿內部頻寬**循序讀到 SSD 的 DRAM，一次一批（幾百 MB）
2. 在控制器用比較器過濾

兩步流水線進行。[▶ 26:49](https://youtu.be/29ccy1mJz5I?t=1609) 濾剩的 read 一批批送主機，主機在算這一批時，SSD 已經在濾下一批。

---

## 6. GenStore-NM：濾掉對不上的

### 6.1 困難

[▶ 28:35](https://youtu.be/29ccy1mJz5I?t=1715)（投影片 p. 30）靠 chaining 分數判斷：分數都很低 → 對不上。

chaining 要跑**動態規劃（dynamic programming）**：每個 seed 都要跟前面的 seed 比，找最好的接法。投影片的公式可以理解成：

$$
\text{Score}\left(S_i\right) = \max\left\{\ \max_{j < i}\left(\text{Score}\left(S_j\right) + \text{Match}\left(S_i, S_j\right) - \text{Gap}\left(S_i, S_j\right)\right),\ w\ \right\}
$$

也就是「接在某個前面的 seed 後面」或「自己重新開始」，取分數高的。seed 愈多愈貴，長 read 的 seed 很多，SSD 裡沒那麼多資源。

### 6.2 觀察：最貴的，剛好最不需要算

[▶ 30:03](https://youtu.be/29ccy1mJz5I?t=1803)（投影片 p. 31）實測發現：**seed 夠多的 read，幾乎一定對得上**。這很直覺，對到的地方那麼多，當然很像。既然濾不掉，就別在 SSD 裡浪費力氣。

![GenStore-NM 的兩個門檻](figs/ep05-genstore-nm-threshold.png)

- seed 太少（[▶ 32:21](https://youtu.be/29ccy1mJz5I?t=1941) 少於 2～3 個）→ 一般 read mapper 本來就會忽略 → 直接濾掉
- seed 很多（例子是 64 個以上）→ 直接送主機
- 中間 → 在 SSD 裡做 chaining

門檻可以依物種調整。硬體細節課堂沒講，要看論文。

---

## 7. 評估

### 7.1 設定

[▶ 34:04](https://youtu.be/29ccy1mJz5I?t=2044)（投影片 p. 34）

- **Base**：現有最好的 read mapper。軟體 Minimap2；硬體 GenCache（短 read）、Darwin（長 read）
- **GS**：Base ＋ GenStore

| SSD | 介面 | 循序讀取 |
|---|---|---|
| SSD-L | SATA3 | 0.5 GB/s |
| SSD-M | PCIe Gen3 | 3.5 GB/s |
| SSD-H | PCIe Gen4 | 7 GB/s |

【口頭】[▶ 35:13](https://youtu.be/29ccy1mJz5I?t=2113) 為什麼要測便宜的 SATA SSD？大型儲存系統常用它：可以接很多顆，擴充容易，也比較便宜。

### 7.2 結果

（投影片 pp. 35–36）

| | GenStore-EM | GenStore-NM |
|---|---|---|
| 資料 | 22 GB 短 read，80% 完全吻合 | 約 1 TB 長 read，99.7% 對不上 |
| 比軟體 Base 快 | 2.1–2.5× | 22.4–27.9× |
| 比硬體 Base 快 | 1.5–3.3× | 6.8–19.2× |
| 平均省能源 | 3.92× | 27.2× |

【推算】為什麼 NM 進步比較多？能濾掉的比例差很多：剩下要處理的，EM 是 20%，NM 只有 0.3%。

### 7.3 成本

[▶ 37:52](https://youtu.be/29ccy1mJz5I?t=2272)（投影片 p. 37）用 65 nm 製程合成，8 通道 SSD：

- 面積 0.2 mm²，是 14 nm Intel 處理器的 0.006%，不到 SATA SSD 控制器裡三顆 ARM 核心的 9.5%
- 功耗 **26.6 mW**

> 口頭與投影片衝突：[▶ 38:07](https://youtu.be/29ccy1mJz5I?t=2287) 字幕是「26.6 **W**」，投影片 p. 37 的單位是 **mW**，以投影片為準。

### 7.4 其他結果

[▶ 38:48](https://youtu.be/29ccy1mJz5I?t=2328)（投影片 p. 38）

- 測試不同資料大小（到 440 GB）、不同過濾比例
- 把 GenStore 的演算法搬到 **SSD 外面**跑：因為改成循序存取，有時也會變快，但遠不如放在 SSD 裡，因為很大的索引還是得搬出來

---

## 8. 一頁速查表

| 概念 | 重點 | 關鍵一步 |
|---|---|---|
| 問題 | 運算被加速後，搬資料變瓶頸 | 在資料所在處先過濾 |
| 為什麼不在主機過濾 | 資料還是要搬，還搶資源 | |
| GenStore-EM | 濾掉完全吻合 | k-mer 跟 read 一樣長 → 只查一次 → 可以排序 → 循序掃描 |
| 掃描規則 | ＝ 濾掉；＞ 索引前進；＜ 送主機 | 合併兩個排序清單 |
| 雜湊 | 126 GB → 32 GB | 雜湊值同時當排序依據與指紋 |
| GenStore-NM | 濾掉對不上 | seed 很多的直接送主機，只算中間的 |
| 成果 | EM 最多 3.3×，NM 最多 27.9× | 濾掉的比例愈高愈有利 |
| 成本 | 0.2 mm²、26.6 mW | |

---

## 9. 與後續集數的連結

| 本集觀念 | 在哪裡用到 |
|---|---|
| ISP 與 IFP 的差別 | [第 4 集](04-flash-cosmos-in-flash-bitwise.md)：Flash-Cosmos |
| 循序讀取、用滿內部頻寬 | [第 3 集](03-advanced-commands-and-address-mapping.md)：multi-plane、CACHE READ |
| 用 MQSim 模擬 SSD 時間 | [第 6 集](06-mqsim-ssd-simulator.md) |
| 雜湊當指紋 | [第 8 集](08-cutting-edge-ssd-research.md)：去重複與 DeepSketch |

---

## 附：本集一句話總結

> **與其把所有資料搬出來再發現大半不用算，不如在 SSD 裡用很簡單的邏輯先濾掉；關鍵是把隨機查表改成循序掃描，配合 flash 的長處。**

---

*筆記依據 Nika Mansouri Ghiasi（ETH Zürich SAFARI 研究群）「Lecture 5: Processing Inside Storage」錄影逐字稿（英文自動字幕，43:50）與 投影片 `genstore_pands-ssd-talk.pdf` pp. 1–41（pp. 42–66 為備用頁，課堂沒講） 整理。*
