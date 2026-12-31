---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 10
lecture: Lecture 10
date: 2023 春季學期課程清單；影片內容錄於 2018 年
video: https://youtu.be/XrHOAfdySJI
notes: 投影片 `pns_modern_ssds_spring2023_m10_before_meeting.pdf` pp. 1–263（pp. 264–306 為備用的 HeatWatch，課堂沒講）
---

# 第 10 集 · Lecture 10：Flash 記憶體與 SSD——錯誤從哪來、怎麼對付（完整長課） [▶ 影片](https://youtu.be/XrHOAfdySJI)

← 上一集：[09](09-flin-fair-nvme-scheduling.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：無 →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 10 集
> **講者**：Prof. Onur Mutlu（ETH Zürich）
> **來源**：YouTube 錄影逐字稿（3:40:28，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_m10_before_meeting.pdf` pp. 1–263（pp. 264–306 為備用的 HeatWatch，課堂沒講）（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【Q&A】` 學生提問與回答
> - `⚠️ 待確認` 查不清楚，列在最後的清單
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep10.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：「DRAM」聽成 DM／UF／DEM／GM，「RowHammer」聽成 raw Hammer／draw hammer，「raw bit error rate」聽成 robit／orbit／Robert error rate，「read reference voltage」聽成 redefence／redeference voltage，「read-retry」聽成 redo try／reader try，「read disturb」聽成 redisturb，「P/E cycles」聽成 kpe／programming race cycles，「endurance」附近常斷字，「RAID」聽成 rate／raids，「Student's t」聽成 students T，「early」與「error」常混用。正文一律依投影片還原，不再逐處標註。

> 最後一集是 Onur Mutlu 教授的長課（3 小時 40 分）。前面幾集把 flash 當成「有點怪但能用」的元件；這一集告訴你：**flash 本身其實一直在出錯**，是控制器用很多聰明的方法把它救回來。
>
> 整堂課就是同一個套路，重複用在每種錯誤上：**先量真的晶片 → 建立模型 → 預測 → 在出錯之前調整**。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. Flash 基礎（複習）](#1-flash-基礎複習)
  - [1.1 讀取：一條加 $V_{\text{ref}}$，其他全加 $V_{\text{pass}}$](#11-讀取一條加-v_textref其他全加-v_textpass)
  - [1.2 NAND 與 NOR](#12-nand-與-nor)
  - [1.3 電壓是一個「分布」](#13-電壓是一個分布)
  - [1.4 兩步寫入](#14-兩步寫入)
  - [1.5 平面與 3D](#15-平面與-3d)
- [2. 垃圾回收（黑板補充）](#2-垃圾回收黑板補充)
- [3. 為什麼可靠度是大問題](#3-為什麼可靠度是大問題)
  - [3.1 給的壽命不夠用](#31-給的壽命不夠用)
  - [3.2 只靠加強 ECC 也不行](#32-只靠加強-ecc-也不行)
  - [3.3 把 flash 當成有雜訊的通道](#33-把-flash-當成有雜訊的通道)
- [4. 量一量：漏電是頭號敵人](#4-量一量漏電是頭號敵人)
  - [4.1 怎麼量](#41-怎麼量)
  - [4.2 結果](#42-結果)
- [5. 對策一：刷新（Flash Correct-and-Refresh，FCR）](#5-對策一刷新flash-correct-and-refreshfcr)
  - [5.1 效果](#51-效果)
- [6. 對策二：預測分布，調整 $V_{\text{ref}}$](#6-對策二預測分布調整-v_textref)
  - [6.1 分布怎麼變](#61-分布怎麼變)
  - [6.2 程式干擾](#62-程式干擾)
  - [6.3 用預測來調 $V_{\text{ref}}$](#63-用預測來調-v_textref)
- [7. 對策三：鄰居輔助修正（NAC）](#7-對策三鄰居輔助修正nac)
- [8. 讀取干擾（read disturb）](#8-讀取干擾read-disturb)
  - [8.1 問題](#81-問題)
  - [8.2 線上對策：調低 $V_{\text{pass}}$](#82-線上對策調低-v_textpass)
  - [8.3 離線對策：RDR（Read Disturb Recovery）](#83-離線對策rdrread-disturb-recovery)
- [9. 漏電與「舊檔案變慢」](#9-漏電與舊檔案變慢)
  - [9.1 真實新聞](#91-真實新聞)
  - [9.2 ROR（Retention Optimized Reading）](#92-rorretention-optimized-reading)
  - [9.3 RFR（Retention Failure Recovery）](#93-rfrretention-failure-recovery)
- [10. 大規模實地研究（Facebook）](#10-大規模實地研究facebook)
- [11. 3D NAND](#11-3d-nand)
  - [11.1 跟平面比，哪些變好、哪些變壞](#111-跟平面比哪些變好哪些變壞)
  - [11.2 兩個新問題](#112-兩個新問題)
  - [11.3 三個對策](#113-三個對策)
- [12. 最後一招：冷熱分開，少做刷新（WARM）](#12-最後一招冷熱分開少做刷新warm)
- [13. 問答](#13-問答)
- [14. 一頁速查表](#14-一頁速查表)
- [15. 與前面集數的連結](#15-與前面集數的連結)

---

## 0. 這堂課要做什麼

影片其實是 2018 年兩堂「計算機架構」課接起來的（講者說「我們現在是 2018 年」[▶ 3:27:47](https://youtu.be/XrHOAfdySJI?t=12467)），大約在 [▶ 1:36:41](https://youtu.be/XrHOAfdySJI?t=5801) 之後換到第二堂，開頭有一段重複複習。所以課中說的「現在的技術」是 2018 年的情況。

| 主題 | 影片 | 投影片 |
|---|---|---|
| Flash 基礎（複習） | [▶ 00:44](https://youtu.be/XrHOAfdySJI?t=44) | pp. 2–25 |
| 垃圾回收（黑板） | [▶ 30:28](https://youtu.be/XrHOAfdySJI?t=1828) | — |
| 為什麼可靠度是大問題 | [▶ 42:13](https://youtu.be/XrHOAfdySJI?t=2533) | pp. 26–45 |
| 錯誤的測量結果 | [▶ 59:04](https://youtu.be/XrHOAfdySJI?t=3544) | pp. 46–51 |
| 對策：刷新 | [▶ 1:05:10](https://youtu.be/XrHOAfdySJI?t=3910) | pp. 52–60 |
| 電壓分布的模型 | [▶ 1:15:52](https://youtu.be/XrHOAfdySJI?t=4552) | pp. 64–74 |
| 程式干擾與 VREF 預測 | [▶ 1:25:06](https://youtu.be/XrHOAfdySJI?t=5106) | pp. 75–91、96–109 |
| 鄰居輔助修正（NAC） | [▶ 1:53:09](https://youtu.be/XrHOAfdySJI?t=6789) | pp. 110–122 |
| 讀取干擾 | [▶ 2:04:53](https://youtu.be/XrHOAfdySJI?t=7493) | pp. 123–149 |
| 漏電與舊資料變慢 | [▶ 2:27:45](https://youtu.be/XrHOAfdySJI?t=8865) | pp. 150–181 |
| 大規模實地研究 | [▶ 2:41:31](https://youtu.be/XrHOAfdySJI?t=9691) | pp. 182–208 |
| 3D NAND | [▶ 2:53:47](https://youtu.be/XrHOAfdySJI?t=10427) | pp. 212–252 |
| 冷熱分開（WARM） | [▶ 3:22:37](https://youtu.be/XrHOAfdySJI?t=12157) | pp. 253–258 |
| 問答 | [▶ 3:28:17](https://youtu.be/XrHOAfdySJI?t=12497) | — |

---

## 1. Flash 基礎（複習）

（投影片 pp. 2–25）大部分在[第 1 集](01-ssd-organization-and-nand-basics.md)、[第 2 集](02-nand-read-program-and-sensing.md)講過。這裡只整理重點和新東西。

### 1.1 讀取：一條加 $V_{\text{ref}}$，其他全加 $V_{\text{pass}}$

[▶ 02:24](https://youtu.be/XrHOAfdySJI?t=144) cell 在 bitline 上**串成一串**，所以：

- 要讀的頁：加 $V_{\text{read}}$（例如 2.5 V）。$V_{\text{TH}}$ 比它低 → 導通 → `1`；比它高 → 不通 → `0`
- 其他頁：加 $V_{\text{pass}}$（例如 5 V），比任何 cell 的電壓都高，一律導通

請記住這個很高的 $V_{\text{pass}}$，第 7 節它會惹禍。

### 1.2 NAND 與 NOR

[▶ 10:28](https://youtu.be/XrHOAfdySJI?t=628)（投影片 p. 10）

| | NAND | NOR |
|---|---|---|
| 接法 | 串聯 | 並聯，每顆 cell 各自接 bitline |
| 密度 | 很高 | 低，線很多 |
| 讀取 | 較慢 | 快 |
| 結果 | 成為主流 | 現在較少用 |

### 1.3 電壓是一個「分布」

[▶ 12:28](https://youtu.be/XrHOAfdySJI?t=748)（投影片 pp. 11–17）寫入不可能剛剛好，所以同一個狀態的很多 cell，電壓排起來是一個**鐘形分布**。MLC 有四個：ER（11）、P1（10）、P2（00）、P3（01）。

放久了漏電，分布往左移，原本的 $V_{\text{ref}}$ 就不對了：

![VREF 要跟著走](figs/ep10-vref-shift.png)

**最佳的 $V_{\text{ref}}$ 在兩個分布的交點** [▶ 18:13](https://youtu.be/XrHOAfdySJI?t=1093)，錯誤最少。

最簡單的找法是 **read-retry**：讀 → ECC 失敗 → 換電壓再讀。但試 10 次就慢 10 倍。[▶ 19:45](https://youtu.be/XrHOAfdySJI?t=1185) 所以好的控制器會**先預測**。這是整堂課的主軸。

### 1.4 兩步寫入

[▶ 20:55](https://youtu.be/XrHOAfdySJI?t=1255)（投影片 p. 18）MLC 分兩次寫：先寫 LSB（`0` 就推到一個暫時狀態），再寫 MSB 推到最後位置。比較準，但比較慢。

【口頭】3D NAND 的 cell 比較大、好控制，所以改回**一次寫完（one-shot）**。講者預測 cell 再縮小後又會回到兩步。

### 1.5 平面與 3D

[▶ 25:38](https://youtu.be/XrHOAfdySJI?t=1538)（投影片 pp. 20–23）

| | 平面（planar） | 3D |
|---|---|---|
| 增加容量的方法 | 縮小 cell | **往上疊**（當時約 96 層） |
| cell 大小 | 10–15 nm | 30–50 nm，反而變大 |
| 常見的 cell | Floating gate | Charge trap（電荷困在絕緣層） |

cell 變大，可靠度就變好。但這是**一次性的紅利**，之後還是會遇到縮小的問題。

---

## 2. 垃圾回收（黑板補充）

[▶ 30:28](https://youtu.be/XrHOAfdySJI?t=1828) 完整內容見[第 7 集](07-garbage-collection.md)。這裡多講了兩個互相拉扯的設計：

- **冷熱資料要分開放** [▶ 39:05](https://youtu.be/XrHOAfdySJI?t=2345)：常改的放一起，整個 block 很快就全部變垃圾，直接擦掉不用搬；不常改的放一起，就不會被動到
- **但磨損要平均** [▶ 40:17](https://youtu.be/XrHOAfdySJI?t=2417)：一直寫同一個 block，它會先壞

兩個目標互相衝突，所以控制器很難設計。

---

## 3. 為什麼可靠度是大問題

### 3.1 給的壽命不夠用

[▶ 45:41](https://youtu.be/XrHOAfdySJI?t=2741)（投影片 p. 32）

- 需要：每天把整顆寫滿 10 次、用 5 年 → 超過 **50,000** 次 P/E
- 實際：MLC 約 **3,000** 次，TLC 只有幾百次

[▶ 46:55](https://youtu.be/XrHOAfdySJI?t=2815) 怎麼補？多給空間（over-provisioning）可以，但很貴。講者引了一句話：[▶ 47:11](https://youtu.be/XrHOAfdySJI?t=2831) 工程師就是「傻瓜花一塊錢能做的事，他花一毛錢做到」的人。

### 3.2 只靠加強 ECC 也不行

[▶ 47:49](https://youtu.be/XrHOAfdySJI?t=2869)（投影片 p. 33）製程愈小，要的 ECC 愈強（每 1 KB 修 4 → 8 → 15 → 24 bit），壽命卻還是愈來愈短（10K → 5K → 3K → 1K）。**ECC 的成本指數上升，換到的卻更少。**

### 3.3 把 flash 當成有雜訊的通道

[▶ 49:40](https://youtu.be/XrHOAfdySJI?t=2980)（投影片 pp. 34–37）寫進去的跟讀出來的可能不一樣，就像通訊有雜訊。目標：

$$
\text{原始錯誤率（RBER）} \xrightarrow{\ \text{訊號處理 ＋ ECC}\ } \text{修正後錯誤率（UBER）} < 10^{-15}
$$

這堂課大部分在講中間那個「訊號處理」：**在 ECC 之前，先把錯誤變少**。

![錯誤地圖](figs/ep10-error-map.png)

---

## 4. 量一量：漏電是頭號敵人

### 4.1 怎麼量

[▶ 54:28](https://youtu.be/XrHOAfdySJI?t=3268)（投影片 pp. 42–47）用 FPGA 做測試平台，直接控制真晶片。

要測「放三年」怎麼辦？[▶ 58:46](https://youtu.be/XrHOAfdySJI?t=3526) 不可能真的等三年，所以**加熱**：溫度愈高漏電愈快，用 Arrhenius 方程式換算。

### 4.2 結果

[▶ 59:28](https://youtu.be/XrHOAfdySJI?t=3568)（投影片 p. 48）

1. 錯誤率隨 P/E 次數**指數上升**
2. **漏電造成的錯誤最多**：要求放一年的話，佔超過 **99%**
3. 其次是程式干擾；讀取和擦除的錯誤較少

[▶ 1:01:11](https://youtu.be/XrHOAfdySJI?t=3671)（投影片 p. 50）電子愈多的狀態漏得愈兇：最常見的錯是 `00 → 01` 和 `01 → 10`。

> 注意：投影片 p. 14 的編碼（P2 = 00、P3 = 01）和 p. 50 的錯誤方向（`00 → 01`）若照「電壓只會下降」來看對不起來，應是 2012 年那批晶片用了不同的編碼。詳見文末待確認。

---

## 5. 對策一：刷新（Flash Correct-and-Refresh，FCR）

[▶ 1:05:10](https://youtu.be/XrHOAfdySJI?t=3910)（投影片 pp. 53–59）DRAM 要刷新，大家都知道。其實**資料中心的 flash 也在刷新**。

![刷新的兩種做法](figs/ep10-refresh-types.png)

**為什麼可以原地補？** [▶ 1:06:37](https://youtu.be/XrHOAfdySJI?t=3997) 平常不能改寫，是因為寫入只能讓電壓升高。但漏電正好是電壓**變低**，所以往上補就好，不用擦。代價是會干擾隔壁的頁。[▶ 1:10:45](https://youtu.be/XrHOAfdySJI?t=4245) 干擾累積太多，就改用搬家。

**什麼時候刷？** [▶ 1:08:49](https://youtu.be/XrHOAfdySJI?t=4129) 看磨損程度：新的 flash 漏得慢，可以一年不刷；愈舊愈常刷，最後可能每天刷。

### 5.1 效果

（投影片 pp. 57–58）

| 做法 | 壽命 |
|---|---|
| 只把 ECC 從 512 bit 加大到 32K bit | 約 4 倍 |
| **不加 ECC，改用自適應刷新** | 約 **46 倍** |

耗電：每三天刷一次多 1.8%，每天刷一次多 5.5%（混合式）。

講者的重點 [▶ 1:13:01](https://youtu.be/XrHOAfdySJI?t=4381)：**知道錯誤是怎麼來的，就用適合它的方法修。** 漏電不是隨機的，它是固定往左移，補回去就好，不該丟給很貴的 ECC。

限制：刷新要**插著電** [▶ 1:14:44](https://youtu.be/XrHOAfdySJI?t=4484)。【口頭】便宜的隨身碟就別指望有這些保護了。

---

## 6. 對策二：預測分布，調整 $V_{\text{ref}}$

### 6.1 分布怎麼變

[▶ 1:16:33](https://youtu.be/XrHOAfdySJI?t=4593)（投影片 pp. 66–67）P/E 次數增加時，分布會**往右移、變寬**。

早期模型：高斯分布，參數隨 P/E 次數指數變化，準確度約 95%。[▶ 1:20:08](https://youtu.be/XrHOAfdySJI?t=4808) 但 95% 不夠，因為 bit 太多了。

製程更小（1X nm）之後，分布變得歪歪的，還有多個峰，高斯就不準了 [▶ 1:21:24](https://youtu.be/XrHOAfdySJI?t=4884)（投影片 pp. 70–72、103–105）：

| 模型 | 誤差 | 計算 |
|---|---|---|
| 高斯 | 平均 2.6% | 最快 |
| **Student's t（改良）** | 平均 0.68% | 快，適合放進控制器 |
| Normal-Laplace | 平均 0.61%，最準 | 太慢 |

用法：每 2,500 次 P/E 量一次，用過去的資料**預測未來**。例如用到 10K 次的資料，預測 20K 次的樣子。

### 6.2 程式干擾

[▶ 1:25:06](https://youtu.be/XrHOAfdySJI?t=5106)（投影片 pp. 75–83）寫一條 WL 時，會透過寄生電容把隔壁 cell 的電壓也推高一點。

舊模型要知道每個寄生電容，不實際。新做法：**直接量，然後做線性迴歸**：

$$
\Delta V_{\text{受害者}} = \sum_{i} \alpha_i \cdot \Delta V_{\text{鄰居 } i} \;+\; \alpha_0 \cdot V_{\text{受害者原本}}
$$

量出來的影響 [▶ 1:30:21](https://youtu.be/XrHOAfdySJI?t=5421)（投影片 p. 81）：

| 鄰居 | 影響 |
|---|---|
| **正上方**（下一條 WL、同一條 bitline） | **58%** |
| 斜上方兩個 | 各約 11–12% |
| 上面第二條 WL | 4% |
| 更遠的斜角 | 各約 1.6–1.7% |
| 自己原本的電壓 | −2%（自己愈高，愈不受影響） |

為什麼不管下面那條 WL？因為寫入有順序，下面的早就寫好了。模型準確度約 **97%**。

### 6.3 用預測來調 $V_{\text{ref}}$

[▶ 1:44:21](https://youtu.be/XrHOAfdySJI?t=6261)（投影片 pp. 86–89）每 1,000 次 P/E：拿幾顆樣本 cell 寫入已知資料 → 量它被推了多少 → 算平均位移 →

$$
V_{\text{ref}}' = V_{\text{ref}} + \text{預測的平均位移}
$$

結果：錯誤率少 **64%**，壽命多 **30%**。或是壽命不變，改用比較便宜的 ECC。

---

## 7. 對策三：鄰居輔助修正（NAC）

[▶ 1:53:09](https://youtu.be/XrHOAfdySJI?t=6789)（投影片 pp. 110–121）ECC 失敗了，還能救嗎？

**觀察**：你被推了多少，主要看**正上方鄰居寫了什麼**。把所有 cell 混在一起看，分布很寬；但如果**只看鄰居值相同的 cell**，分布就很窄。

![NAC](figs/ep10-nac.png)

**步驟** [▶ 1:59:15](https://youtu.be/XrHOAfdySJI?t=7155)：

1. 平常正常讀。ECC 通過就結束
2. ECC 失敗 → 去讀鄰居那一頁
3. 先假設鄰居是 `11`，用那群專用的 $V_{\text{ref}}$ 重讀，只更新「鄰居真的是 `11`」的 cell
4. 再給 ECC 修。還不行，就換下一種鄰居值（MLC 最多 4 種）

效果：錯誤率少約一個數量級；壽命多 **22%～39%**，其中 33% 以內幾乎不影響效能（投影片 pp. 120–121）。

---

## 8. 讀取干擾（read disturb）

### 8.1 問題

[▶ 2:07:05](https://youtu.be/XrHOAfdySJI?t=7625)（投影片 pp. 124–133）讀一頁時，同一個 block 的**其他所有頁**都被加上很高的 $V_{\text{pass}}$。這像是很微弱的寫入，讀很多次，別頁的電壓就慢慢升高，最後讀錯。

![讀取干擾](figs/ep10-read-disturb.png)

跟 DRAM 的 RowHammer 有點像，但原理不同，而且影響的是**整個 block**，不只隔壁。

### 8.2 線上對策：調低 $V_{\text{pass}}$

[▶ 2:13:21](https://youtu.be/XrHOAfdySJI?t=8001)（投影片 pp. 135–144）$V_{\text{pass}}$ 只要降 **6%**，能忍受的讀取次數就變約 **1,300 倍**（投影片圖上約從 $5 \times 10^4$ 到 $6 \times 10^7$ 次）。

但降太低，會有 cell 不肯導通，擋住別頁的讀取，造成新的錯誤。

**妙招：用 ECC 沒用到的力氣** [▶ 2:14:50](https://youtu.be/XrHOAfdySJI?t=8090)。ECC 是照「最糟的情況」設計的。剛寫好的資料錯很少，ECC 很閒。那就把 $V_{\text{pass}}$ 降到「新產生的錯誤，ECC 剛好還修得動」。資料放愈久，餘裕愈少，再把 $V_{\text{pass}}$ 調回去。

做法：每天對每個 block 調一次。512 GB 的 SSD 每天約花 24 秒，多用 128 KB 儲存。壽命平均多 **21%**，讀取集中的工作（例如網頁伺服器）進步特別多。

### 8.3 離線對策：RDR（Read Disturb Recovery）

[▶ 2:19:57](https://youtu.be/XrHOAfdySJI?t=8397)（投影片 pp. 145–148）連 ECC 都救不了時，至少把資料救出來。

**觀察**：有些 cell 容易被干擾（prone），有些不容易（resistant）。

1. 先備份 block 裡還有效的資料
2. **故意**再多讀 10 萬次，看每顆 cell 電壓移動多少
3. 對卡在 $V_{\text{ref}}$ 附近、可能讀錯的 cell：
   - 移動**很多** → 容易被干擾 → 它原本應該在**比較低**的狀態
   - 移動**很少** → 不容易被干擾 → 它本來就在**比較高**的狀態

錯誤最多少 **36%**，剩下的交給 ECC。

---

## 9. 漏電與「舊檔案變慢」

### 9.1 真實新聞

[▶ 2:29:19](https://youtu.be/XrHOAfdySJI?t=8959)（投影片 pp. 153–162）有一款 SSD 被發現：新檔案讀 500 MB/s，放了幾週的舊檔案只剩 **30 MB/s**。

原因就是漏電 → 分布移動 → 一直 read-retry。

### 9.2 ROR（Retention Optimized Reading）

[▶ 2:34:08](https://youtu.be/XrHOAfdySJI?t=9248)（投影片 pp. 164–170）最佳 $V_{\text{ref}}$ 因漏電而改變，是**慢慢地、只往下**走。所以：

1. **背景**：每天量一次，記下每個 block 的最佳 $V_{\text{ref}}$
2. **讀取**：從記下的值開始試，不行再往下一點

結果（投影片 p. 169）：重試次數剩 **30%**，讀取延遲剩 **29%**。

### 9.3 RFR（Retention Failure Recovery）

[▶ 2:37:22](https://youtu.be/XrHOAfdySJI?t=9442)（投影片 pp. 171–178）跟 RDR 同一招：有的 cell 漏得快，有的漏得慢。

ECC 失敗後，**再等幾天**，看誰漏得快。卡在 $V_{\text{ref}}$ 附近的：

- 漏得**快** → 原本應該在**比較高**的狀態
- 漏得**慢** → 本來就在**比較低**的狀態

實驗：放 28 天後失敗，再等 12 天，可以消除約 50% 的錯誤。這只能離線做，但救回資料很有價值。

> RDR 和 RFR 剛好相反：干擾讓電壓**升高**，漏電讓電壓**降低**，所以推回去的方向也相反。

---

## 10. 大規模實地研究（Facebook）

[▶ 2:41:31](https://youtu.be/XrHOAfdySJI?t=9691)（投影片 pp. 182–208）前面都是實驗室裡研究幾顆晶片。這裡看資料中心裡大量 SSD 的真實紀錄。

| 發現 | 說明 |
|---|---|
| 少數 SSD 造成大部分錯誤 | 每顆差很多 |
| **壽命曲線** [▶ 2:44:45](https://youtu.be/XrHOAfdySJI?t=9885) | 一般零件是「浴缸曲線」：初期容易壞 → 穩定 → 老化。SSD 前面還多了一段**早期偵測期（early detection）** |
| **溫度** [▶ 2:45:51](https://youtu.be/XrHOAfdySJI?t=9951) | 沒有保護的 SSD，愈熱愈容易壞；會自動降速（throttling）的就沒關係，但會變慢 |
| 讀取干擾 | 作業系統層級看不到明顯影響，因為 SSD 內部大多修好了 |

講者提醒這種研究的限制 [▶ 2:51:30](https://youtu.be/XrHOAfdySJI?t=10290)：只能看到「相關」，不能證明「因果」。實驗室可以一次只改一個變數，實地研究不行。兩種都要做。

---

## 11. 3D NAND

### 11.1 跟平面比，哪些變好、哪些變壞

[▶ 3:00:44](https://youtu.be/XrHOAfdySJI?t=10844)（投影片 p. 222）

| 錯誤 | 3D 比較… | 為什麼 |
|---|---|---|
| P/E 磨損 | 好 | charge trap 電晶體 |
| 寫入錯誤 | 暫時好 | 一次寫完 |
| Cell 間干擾 | 暫時好 | cell 比較大 |
| **漏電** | **更糟** | 剛寫完就快速漏電（early retention loss） |
| 讀取干擾 | 暫時好 | cell 比較大 |

「暫時」是因為以後 cell 再縮小，這些問題都會回來。

### 11.2 兩個新問題

**① 每一層不一樣** [▶ 3:05:58](https://youtu.be/XrHOAfdySJI?t=11158)（投影片 pp. 227–230）錯誤率最差的層（在中間）是最好的層的 **21 倍**。

**② 剛寫完就漏** [▶ 3:07:49](https://youtu.be/XrHOAfdySJI?t=11269)（投影片 pp. 231–232）寫完 **3 小時**，錯誤就變 10 倍；再到 11 天，又 10 倍；3 年，再 10 倍。平面 NAND 慢得多。

### 11.3 三個對策

![3D 的對策](figs/ep10-3d-layers.png)

- **LaVAR** [▶ 3:10:37](https://youtu.be/XrHOAfdySJI?t=11437)（投影片 p. 241）：每層學一個電壓偏移量，存在表裡：$V_{\text{opt}}^{\text{該層}} = V_{\text{opt}}^{\text{共用}} + \text{Offset}$
- **LI-RAID** [▶ 3:11:36](https://youtu.be/XrHOAfdySJI?t=11496)（投影片 pp. 242–245）：RAID 是把幾頁分成一組，多存一份 XOR；壞一頁可以用其他頁算回來。如果一組都在最差的層，就會一起壞。所以**把好層和壞層混在一組**，也把 MSB 頁和 LSB 頁混在一組
- **ReMAR** [▶ 3:16:41](https://youtu.be/XrHOAfdySJI?t=11801)（投影片 pp. 237–238、246）：漏電造成的變化跟 $\log(\text{時間})$ 成線性關係，用它預測 $V_{\text{ref}}$

三個一起用（投影片 p. 247）：壽命多 **85%**；或壽命不變，ECC 儲存成本少 **79%**。

---

## 12. 最後一招：冷熱分開，少做刷新（WARM）

[▶ 3:22:37](https://youtu.be/XrHOAfdySJI?t=12157)（投影片 pp. 254–258）刷新也有代價：快到壽命終點時，刷新太頻繁，**搬家本身就把壽命吃掉了**。

**觀察**：常常被改寫的資料（write-hot）**根本不用刷新**，它還沒漏電就被重寫了。

**做法**：把常改的和不常改的資料放到不同的 block，用不同的規則：常改的不刷新，不常改的才刷。GC 和 wear leveling 的規則也可以分開。

結果（投影片 p. 255）：不加刷新，壽命 3.24 倍；加上自適應刷新，12.9 倍（比只做刷新多 21%）。

---

## 13. 問答

學生的聲音幾乎沒錄到，問題由講者的回答推回去。

【Q&A】**為什麼每層的錯誤率不對稱？** [▶ 3:20:42](https://youtu.be/XrHOAfdySJI?t=12042) 製造本來就不完美，還有**熱**：散熱從上面走，下面和中間比較熱。但講者說目前沒有好的模型能解釋。

【Q&A】**這些技術能用在新型記憶體（例如 PCM、3D XPoint）嗎？** [▶ 3:29:21](https://youtu.be/XrHOAfdySJI?t=12561) 有些可以。它們也有壽命問題，需要 wear leveling；PCM 也會慢慢失去資料，需要某種刷新。但公開資料不多。

【Q&A】**PCM 也用映射表嗎？** [▶ 3:32:03](https://youtu.be/XrHOAfdySJI?t=12723) 對 flash 來說多查一次 DRAM 沒差；但 PCM 本身就快，查表太慢。可以用**算的**來決定位址，每隔一段時間移動一下公式，例如 **Start-Gap** wear leveling（MICRO 2009）。

【Q&A】**介面（SATA、PCIe）會限制 SSD 嗎？** [▶ 3:36:31](https://youtu.be/XrHOAfdySJI?t=12991) 會。不只限制頻寬，也限制**能表達的東西**：應用程式想告訴 SSD「這些頁很常用」，現在沒有管道，SSD 只能自己猜。

【口頭】[▶ 3:38:28](https://youtu.be/XrHOAfdySJI?t=13108) 講者認為限制創新的三件事：**心態、介面、審稿人**。

---

## 14. 一頁速查表

| 錯誤 | 電壓方向 | 線上對策 | 救不回來時 |
|---|---|---|---|
| 漏電（最主要） | ← 變低 | 刷新 FCR、ROR 預測 $V_{\text{ref}}$ | RFR：多等幾天看誰漏得快 |
| 程式干擾 | → 變高 | 線性模型預測 $V_{\text{ref}}$ | NAC：依鄰居的值重讀 |
| 讀取干擾 | → 變高 | 調低 $V_{\text{pass}}$ | RDR：多讀 10 萬次看誰動得多 |
| 3D 層間差異 | — | LaVAR 每層自己的 $V_{\text{ref}}$ | LI-RAID 好壞混搭 |
| 3D 早期漏電 | ← 變低 | ReMAR | |

| 概念 | 關鍵一步 |
|---|---|
| 原地刷新可行 | 漏電變低，寫入變高，方向剛好相反 |
| 只加 ECC 不划算 | 錯誤是指數上升：ECC 4 倍 vs 刷新 46 倍 |
| 最佳 $V_{\text{ref}}$ | 兩個分布的交點；每天在動，要預測 |
| 沒用到的 ECC | 資料新的時候 ECC 很閒，拿去換別的好處 |
| 冷熱分開 | 熱資料不用刷新，也讓 GC 更便宜 |

---

## 15. 與前面集數的連結

| 本集觀念 | 在哪裡出現過 |
|---|---|
| 讀寫原理、$V_{\text{TH}}$ 分布 | [第 1 集](01-ssd-organization-and-nand-basics.md)、[第 2 集](02-nand-read-program-and-sensing.md) |
| 不用 ECC 也能可靠（拉大間隔） | [第 4 集](04-flash-cosmos-in-flash-bitwise.md)：ESP |
| GC、over-provisioning | [第 7 集](07-garbage-collection.md) |
| Read-retry 加速、利用 ECC 餘裕 | [第 8 集](08-cutting-edge-ssd-research.md)：PR²、AR² |
| 用模擬器驗證 | [第 6 集](06-mqsim-ssd-simulator.md)：MQSim |

---

## ⚠️ 待確認清單

1. 4.2 節：投影片 p. 14 把 P3 編成 `01`、P2 編成 `00`，但 p. 50 說最常見的漏電錯誤是 `00 → 01`。若照 p. 14 的編碼，漏電應該是 `01 → 00`。可能是 p. 50 的研究（DATE 2012）用了不同的編碼，需查原論文。

---

## 附：本集一句話總結

> **flash 一直在出錯，而每種錯都有自己的規律；好的控制器先量、建模、預測，用便宜的方法把規律的錯修掉，只把剩下的留給昂貴的 ECC。**

---

*筆記依據 Prof. Onur Mutlu（ETH Zürich）「Lecture 10: Flash Memory and Solid-State Drives」錄影逐字稿（英文自動字幕，3:40:28）與 投影片 `pns_modern_ssds_spring2023_m10_before_meeting.pdf` pp. 1–263（pp. 264–306 為備用的 HeatWatch，課堂沒講） 整理。*
