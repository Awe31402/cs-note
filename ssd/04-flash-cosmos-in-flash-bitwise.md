---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 4
lecture: Lecture 4
date: 2023-04-21
video: https://youtu.be/dawjdeYMwhs
notes: 投影片 `flash_cosmos_pns_modern_ssd_21_apr_2023.pdf` pp. 1–71（pp. 72–94 為備用頁，課堂沒講）
---

# 第 4 集 · Lecture 4：Flash-Cosmos——在 NAND flash 晶片裡做大量位元運算 [▶ 影片](https://youtu.be/dawjdeYMwhs)

← 上一集：[03](03-advanced-commands-and-address-mapping.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[05](05-genstore-in-storage-genome-filtering.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 4 集
> **講者**：Rakesh Nadig（ETH Zürich SAFARI 研究群）
> **來源**：YouTube 錄影逐字稿（58:52，英文自動字幕）＋ 投影片 `flash_cosmos_pns_modern_ssd_21_apr_2023.pdf` pp. 1–71（pp. 72–94 為備用頁，課堂沒講）（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【推算】` 不是逐字稿內容，是依逐字稿或投影片推論、計算出來的
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep04.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：這集字幕品質較好，零星錯誤有「ParaBit」聽成 Parabit，「IFP」聽成 FTL／IFTL，「SLC」聽成 SL，「P/E cycles」聽成 KP／PE cycles，「k-clique star」聽成 K click star，「flash cell arrays」聽成 Flash salaries，「data randomization」聽成 DRAM randomization。正文一律依投影片還原，不再逐處標註。

> 這一集講一篇論文：**Flash-Cosmos**（MICRO 2022）。它發現 NAND flash 的接法天生就像邏輯閘：**同一個 block 的 cell 串聯＝AND，不同 block 並聯＝OR**。所以一次感測很多條 wordline，讀出來就已經是算好的答案，資料不用搬。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. 動機：資料搬來搬去太貴](#1-動機資料搬來搬去太貴)
  - [1.1 什麼是 bulk bitwise operation](#11-什麼是-bulk-bitwise-operation)
  - [1.2 三個地方可以算](#12-三個地方可以算)
- [2. 現有做法 ParaBit 的兩個問題](#2-現有做法-parabit-的兩個問題)
  - [2.1 問題一：一次只能讀一個運算元](#21-問題一一次只能讀一個運算元)
  - [2.2 問題二：結果不可靠](#22-問題二結果不可靠)
- [3. 關鍵觀察：cell 的接法就是邏輯閘](#3-關鍵觀察cell-的接法就是邏輯閘)
- [4. 做法一：MWS，一次感測多條 WL](#4-做法一mws一次感測多條-wl)
  - [4.1 Intra-block MWS ＝ AND](#41-intra-block-mws--and)
  - [4.2 Inter-block MWS ＝ OR](#42-inter-block-mws--or)
  - [4.3 其他運算](#43-其他運算)
- [5. 做法二：ESP，讓結果可靠](#5-做法二esp讓結果可靠)
- [6. 新指令與完整例子](#6-新指令與完整例子)
  - [6.1 三個新指令](#61-三個新指令)
  - [6.2 例子](#62-例子)
- [7. 評估](#7-評估)
  - [7.1 真的晶片測試](#71-真的晶片測試)
  - [7.2 系統層級模擬](#72-系統層級模擬)
- [8. 一頁速查表](#8-一頁速查表)
- [9. 與後續集數的連結](#9-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 論文摘要 | [▶ 01:48](https://youtu.be/dawjdeYMwhs?t=108) | p. 2 |
| 動機：搬資料太貴 | [▶ 06:54](https://youtu.be/dawjdeYMwhs?t=414) | pp. 4–10 |
| 現有做法的兩個問題 | [▶ 15:31](https://youtu.be/dawjdeYMwhs?t=931) | pp. 11–20 |
| 背景：cell 為什麼像邏輯閘 | [▶ 23:08](https://youtu.be/dawjdeYMwhs?t=1388) | pp. 24–32 |
| MWS：一次感測多條 WL | [▶ 29:36](https://youtu.be/dawjdeYMwhs?t=1776) | pp. 34–48 |
| ESP：讓結果可靠 | [▶ 36:46](https://youtu.be/dawjdeYMwhs?t=2206) | pp. 49–53 |
| 新指令與例子 | [▶ 40:09](https://youtu.be/dawjdeYMwhs?t=2409) | pp. 54–60 |
| 評估 | [▶ 49:31](https://youtu.be/dawjdeYMwhs?t=2971) | pp. 62–67 |

投影片編號說明：本筆記用 PDF 頁碼，跟投影片右下角印的號碼不同。

---

## 1. 動機：資料搬來搬去太貴

### 1.1 什麼是 bulk bitwise operation

[▶ 02:08](https://youtu.be/dawjdeYMwhs?t=128) 對**很長的位元串**做 AND、OR、XOR 等運算。資料庫、網頁搜尋、基因分析、圖處理、集合運算、加密、超維度計算都會用到。

這些資料很大，放不進主記憶體，通常存在 SSD。真正花時間的不是運算，是**搬資料**。

### 1.2 三個地方可以算

![三種做法](figs/ep04-osp-isp-ifp.png)

| 做法 | 在哪裡算 | 瓶頸 |
|---|---|---|
| **OSP**（Outside-Storage Processing）[▶ 08:20](https://youtu.be/dawjdeYMwhs?t=500) | 主機 CPU／GPU | SSD 對外頻寬，約 8 GB/s（主記憶體是數十到數百 GB/s） |
| **ISP**（In-Storage Processing）[▶ 12:02](https://youtu.be/dawjdeYMwhs?t=722) | SSD 控制器裡的核心或 FPGA | SSD 內部通道，約 9.6 GB/s |
| **IFP**（In-Flash Processing）[▶ 13:55](https://youtu.be/dawjdeYMwhs?t=835) | flash 晶片裡面 | **感測**：運算元要一頁一頁讀 |

愈往右搬得愈少。但到了 IFP，還是有瓶頸：要讀多少頁，就要感測多少次。

【口頭】[▶ 10:34](https://youtu.be/dawjdeYMwhs?t=634) 其他「把運算搬到資料旁邊」的研究：Compute Cache（快取）、Ambit（DRAM）、Pinatubo（非揮發性主記憶體）、Biscuit（SSD 控制器）、**ParaBit**（flash 晶片）。

---

## 2. 現有做法 ParaBit 的兩個問題

### 2.1 問題一：一次只能讀一個運算元

[▶ 15:42](https://youtu.be/dawjdeYMwhs?t=942)（投影片 pp. 11–15）ParaBit 靠控制 page buffer 的 latch 來運算：

1. 讀 A → latch ＝ A
2. 讀 B → latch ＝ A AND B
3. 讀 C → latch ＝ A AND B AND C
4. …

有 1,000 個運算元，就要感測 1,000 次。讀取是 flash 裡很貴的動作。

### 2.2 問題二：結果不可靠

[▶ 17:33](https://youtu.be/dawjdeYMwhs?t=1053)（投影片 pp. 16–20）flash 本來就容易出錯，平常靠 **ECC** 和**資料隨機化**保護。但這兩個元件都在 **SSD 控制器**裡，不在 flash 晶片裡。

- 在晶片裡直接運算 → 用不到 ECC，錯誤的 bit 會直接混進結果
- 把資料送到控制器修正再送回來 → 又在搬資料，白忙一場
- 每顆晶片都裝一套 ECC → [▶ 20:08](https://youtu.be/dawjdeYMwhs?t=1208) 太貴、太耗電

所以 ParaBit 只能用在「容許出錯」的應用。

【推算】ECC 和隨機化還有一個更根本的衝突：對資料做 AND 或 OR 之後，原本的 parity 就對不上了；而隨機化過的資料拿來 AND，結果也無法還原。所以就算晶片裡有 ECC，也不能直接套用。（課堂沒有講這一點。）

---

## 3. 關鍵觀察：cell 的接法就是邏輯閘

[▶ 28:35](https://youtu.be/dawjdeYMwhs?t=1715)（投影片 pp. 24–32）先複習讀取：

- 存 `1`（擦除狀態）的 cell：像**電阻**，會導通
- 存 `0`（寫入狀態）的 cell：像**斷路**，不通
- 不讀的 cell 加高電壓，一律當電阻

所以：

- **同一個 block**：cell 在一條 string 上**串聯** → 像 AND 閘
- **不同 block**：string 掛在同一條 bitline 上**並聯** → 像 OR 閘

---

## 4. 做法一：MWS，一次感測多條 WL

**Multi-Wordline Sensing（MWS）**：同時啟動好幾條目標 WL，只感測一次。

![MWS 的 AND 與 OR](figs/ep04-multi-wordline-sensing.png)

### 4.1 Intra-block MWS ＝ AND

[▶ 30:04](https://youtu.be/dawjdeYMwhs?t=1804)（投影片 pp. 35–41）同一個 block 裡的多條 WL。只要有一顆 cell 是 `0`，整條 string 就斷掉，讀到 `0`。全部是 `1` 才讀到 `1`。

### 4.2 Inter-block MWS ＝ OR

[▶ 32:48](https://youtu.be/dawjdeYMwhs?t=1968)（投影片 pp. 42–47）不同 block 的 WL。只要有一條 string 導通，bitline 就有電流，讀到 `1`。全部是 `0` 才讀到 `0`。

### 4.3 其他運算

[▶ 35:01](https://youtu.be/dawjdeYMwhs?t=2101)（投影片 p. 48）用 flash 晶片本來就有的功能組合出來：

| 運算 | 怎麼做 |
|---|---|
| NOT | **反向讀取（inverse read）**，原本給 copy-back（晶片內搬資料）用，見[第 2 集 6.3 節](02-nand-read-program-and-sensing.md#63-反向讀取免費的-not) |
| NAND、NOR | AND、OR ＋ 反向讀取 |
| XOR、XNOR | 感測 latch 與快取 latch 之間本來就支援的 XOR |

---

## 5. 做法二：ESP，讓結果可靠

[▶ 36:46](https://youtu.be/dawjdeYMwhs?t=2206)（投影片 pp. 50–53）沒有 ECC 和隨機化，就要讓 cell 本身幾乎不出錯。

- 先用 **SLC 模式**（一顆 cell 只存 1 bit），兩個狀態隔得很開
- 但還不夠。所以用 **ESP（Enhanced SLC-mode Programming）**：寫入時在 ISPP 多做幾步，把 `0` 的狀態推到**更高的電壓**，而且分布更窄

兩個狀態隔得更遠，就算有干擾、漏電，也不會越過 $V_{\text{REF}}$。

ESP 也能用在別的 IFP 做法上（例如 ParaBit）。

【推算】代價是容量：TLC 的 cell 當 SLC 用，只存三分之一的資料；而且多做幾步，寫入會變慢。課堂沒有給這部分的數字。

---

## 6. 新指令與完整例子

### 6.1 三個新指令

[▶ 40:29](https://youtu.be/dawjdeYMwhs?t=2429)（投影片 pp. 54–55）

| 指令 | 做什麼 |
|---|---|
| **MWS** | 同時感測多條 WL（block 內、跨 block 都可以），可反向、可累積結果 |
| **ESP** | 跟一般寫入指令一樣，只是多做幾步 |
| **XOR** | 感測 latch XOR 快取 latch，結果放快取 latch |

MWS 指令裡的欄位：

- **ISCM**，4 個開關：
  - **I**：反向讀取
  - **S**：初始化感測 latch（S-latch）
  - **C**：初始化快取 latch（C-latch）
  - **M**：把 S-latch 搬到 C-latch
- **PBM（page bitmap）**：用位元圖指定要啟動哪些 WL
- 最多 **4 個位址欄位**，所以一次最多跨 4 個 block

### 6.2 例子

[▶ 43:32](https://youtu.be/dawjdeYMwhs?t=2612)（投影片 pp. 56–60）要算：

$$
\left\{A_1 + \left(B_1 \cdot B_2 \cdot B_3 \cdot B_4\right)\right\} \cdot \left(C_1 + C_3\right) \cdot \left(D_2 + D_4\right)
$$

（$\cdot$ 是 AND，$+$ 是 OR。）

![指令例子](figs/ep04-command-example.png)

**第 1 步：先算 $\left(C_1 + C_3\right) \cdot \left(D_2 + D_4\right)$**

用 De Morgan 定律改寫：

$$
\left(C_1 + C_3\right) \cdot \left(D_2 + D_4\right)
= \overline{\overline{C_1 + C_3} + \overline{D_2 + D_4}}
= \overline{\left(\overline{C_1} \cdot \overline{C_3}\right) + \left(\overline{D_2} \cdot \overline{D_4}\right)}
$$

右邊剛好是 MWS 會做的形狀：block 內 AND、跨 block OR、最後反向。所以：

- 事先把 $C$、$D$ 的**反相**存進 Block 3、4
- 發一個 MWS：Block 3 的 WL 1、3 ＋ Block 4 的 WL 2、4，`ISCM = 1111`（開反向，兩個 latch 都初始化，結果搬到 C-latch）

**第 2 步：算 $A_1 + \left(B_1 \cdot B_2 \cdot B_3 \cdot B_4\right)$，並跟第 1 步 AND**

- Block 1 的 WL 1 ＋ Block 2 的全部 WL，`ISCM = 0001`
- **不初始化 latch**，所以結果會自動跟上一步的結果累積（AND）

總共 9 個運算元，**只感測 2 次**。

【推算】如果像 ParaBit 一次讀一個，至少要感測 9 次。

**為什麼要特地把 OR 改成 AND？** 【口頭】[▶ 48:57](https://youtu.be/dawjdeYMwhs?t=2937) block 內的 AND 比跨 block 的 OR 省電。而且從數量看也划算：block 內一次最多 48 條，跨 block 一次最多 4 個。

---

## 7. 評估

### 7.1 真的晶片測試

[▶ 49:42](https://youtu.be/dawjdeYMwhs?t=2982)（投影片 pp. 63–64）

- 160 顆 48 層 3D TLC NAND 晶片，共 3,686,400 條 WL（口頭說「約 350 萬」）
- 條件故意用最差的：10K 次 P/E、放一年、最壞的資料樣式

結果：

1. **不用改 cell 陣列**，市售晶片就做得到
2. 一次最多啟動：block 內 **48 條** WL；跨 block **4 個** block
3. 感測時間只增加不到 **10%**
4. 用 ESP 後，測試的 cell **零錯誤**

> 口頭與投影片的差異：[▶ 51:56](https://youtu.be/dawjdeYMwhs?t=3116) 講者說「four word lines in each block」，投影片寫「inter: up to 4」（WL）。依 6.1 節 MWS 有 4 個位址欄位，應是最多跨 4 個 block。

### 7.2 系統層級模擬

[▶ 52:36](https://youtu.be/dawjdeYMwhs?t=3156)（投影片 pp. 66–67）用 MQSim 模擬器（[第 6 集](06-mqsim-ssd-simulator.md)）。三個應用：

| 應用 | 運算 |
|---|---|
| **BMI** 點陣圖索引（資料庫） | 最多約 1,000 個運算元的 AND |
| **IMS** 影像分割 | 3 個運算元的 AND，但資料很大（口頭：最多 44 GB） |
| **KCS** k-clique star listing（圖處理） | 最多 32 個運算元（投影片寫 OR；口頭說 AND 和 OR 都有） |

平均結果，Flash-Cosmos 比別人好幾倍：

| 比較對象 | 效能 | 能源效率 |
|---|---|---|
| ParaBit | 3.5× | 3.3× |
| ISP | 25× | 13.4× |
| OSP | 32× | 95× |

**運算元愈多，優勢愈大。** 投影片 p. 67：BMI（約 1,000 個運算元）比 ParaBit 快 14 倍；IMS（只有 3 個）幾乎沒差。

---

## 8. 一頁速查表

| 概念 | 重點 | 關鍵一步 |
|---|---|---|
| OSP → ISP → IFP | 愈靠近資料，搬得愈少 | 瓶頸：對外頻寬 → 內部通道 → 感測次數 |
| Intra-block MWS | AND | 串聯，一顆不通就斷 |
| Inter-block MWS | OR | 並聯，一條通就有電流 |
| NOT | 反向讀取 | 對調 latch 開關順序 |
| 為什麼沒有 ECC | ECC、隨機化在控制器，不在晶片 | 搬出去修正就失去意義 |
| ESP | 多做幾步 ISPP，把 `0` 推更高 | 間隔夠大就不需要 ECC |
| OR 變 AND | $C_1 + C_3 = \overline{\overline{C_1} \cdot \overline{C_3}}$ | 事先存反相，省電 |
| 累積結果 | 不初始化 latch | 第二次結果自動 AND |
| 成果 | 比 ParaBit 快 3.5×、省 3.3× | 160 顆真晶片，零錯誤 |

---

## 9. 與後續集數的連結

| 本集觀念 | 後面在哪裡用到 |
|---|---|
| ISP：在控制器裡做運算 | [第 5 集](05-genstore-in-storage-genome-filtering.md)：GenStore |
| MQSim 模擬器 | [第 6 集](06-mqsim-ssd-simulator.md) |
| Retention、P/E 次數與錯誤率 | [第 8 集](08-cutting-edge-ssd-research.md) |

---

## 附：本集一句話總結

> **NAND flash 的 cell 串聯就是 AND、並聯就是 OR，所以一次感測多條 wordline 就把運算做完；再用 ESP 拉大電壓間隔，不靠 ECC 也能算對。**

---

*筆記依據 Rakesh Nadig（ETH Zürich SAFARI 研究群）「Lecture 4: Processing Inside NAND Flash」錄影逐字稿（英文自動字幕，58:52）與 投影片 `flash_cosmos_pns_modern_ssd_21_apr_2023.pdf` pp. 1–71（pp. 72–94 為備用頁，課堂沒講） 整理。*
