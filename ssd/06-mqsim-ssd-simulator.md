---
course: Understanding and Designing Modern NAND Flash-Based SSDs（ETH Zürich P&S，Spring 2023）
episode: 6
lecture: Lecture 6
date: 2023-05-12
video: https://youtu.be/1PdYultZ6LQ
notes: 投影片 `pns_modern_ssds_spring2023_intro_to_mqsim.pdf` pp. 1–35
---

# 第 6 集 · Lecture 6：MQSim——SSD 模擬器入門 [▶ 影片](https://youtu.be/1PdYultZ6LQ)

← 上一集：[05](05-genstore-in-storage-genome-filtering.md) ｜ [總目錄](PROGRESS.md) ｜ 下一集：[07](07-garbage-collection.md) →

> **課程**：Understanding and Designing Modern NAND Flash-Based SSDs，ETH Zürich，2023 春 — 第 6 集
> **講者**：Rakesh Nadig（ETH Zürich SAFARI 研究群）
> **來源**：YouTube 錄影逐字稿（52:21，英文自動字幕）＋ 投影片 `pns_modern_ssds_spring2023_intro_to_mqsim.pdf` pp. 1–35（以下簡稱「投影片」）
> **標記說明**：
> - `【口頭】` 講者口頭補充，投影片沒有
> - `【推算】` 不是逐字稿內容，是依逐字稿或投影片推論、計算出來的
>
> 圖都是為這份筆記重畫的示意圖，原始檔在 `figs/*.svg`，由 `figs/gen_ep06.py` 產生。

> ⚠️ 逐字稿缺字（整集通用）：MQSim 被聽成 mq Sim／mqc／mksim／M custom／nqsm／enclosing，「red-black tree」被聽成 arbitrary，「FTL」聽成 ftn，「SATA SSD」聽成 Saturday SSD，「Z-NAND」（Samsung Z9）附近的型號聽寫不穩，「dies」聽成 dice，「wear leveling」聽成 where labeling，「front-end／hardware I/O」多處斷字。正文一律依投影片還原，不再逐處標註。

> 想試一個新的 SSD 點子，不可能每次都做一顆真的 SSD。所以要用**模擬器**。這一集介紹 **MQSim**：它模擬什麼、怎麼運作、程式碼在哪、怎麼設定。

---

## 目錄

- [0. 這堂課要做什麼](#0-這堂課要做什麼)
- [1. 複習：MQSim 要模擬哪些東西](#1-複習mqsim-要模擬哪些東西)
- [2. MQSim 的三個重點](#2-mqsim-的三個重點)
  - [2.1 支援多佇列協定](#21-支援多佇列協定)
  - [2.2 要在穩定狀態下測](#22-要在穩定狀態下測)
  - [2.3 模擬完整的請求延遲](#23-模擬完整的請求延遲)
- [3. 前後端各模擬了什麼](#3-前後端各模擬了什麼)
  - [3.1 後端](#31-後端)
  - [3.2 前端](#32-前端)
- [4. 運作機制：離散事件模擬](#4-運作機制離散事件模擬)
  - [4.1 概念](#41-概念)
  - [4.2 啟動的三步](#42-啟動的三步)
  - [4.3 怎麼加一個事件](#43-怎麼加一個事件)
- [5. 程式碼結構](#5-程式碼結構)
- [6. 設定檔](#6-設定檔)
  - [6.1 `ssdconfig.xml`：SSD 的規格](#61-ssdconfigxmlssd-的規格)
  - [6.2 `workload.xml`：要跑的工作](#62-workloadxml要跑的工作)
  - [6.3 輸出檔](#63-輸出檔)
- [7. 怎麼執行](#7-怎麼執行)
- [8. 一頁速查表](#8-一頁速查表)
- [9. 與後續集數的連結](#9-與後續集數的連結)

---

## 0. 這堂課要做什麼

| 主題 | 影片 | 投影片 |
|---|---|---|
| 複習 SSD 內部元件 | [▶ 00:28](https://youtu.be/1PdYultZ6LQ?t=28) | pp. 4–9 |
| MQSim 的特色 | [▶ 08:02](https://youtu.be/1PdYultZ6LQ?t=482) | pp. 11–18 |
| 運作機制 | [▶ 26:09](https://youtu.be/1PdYultZ6LQ?t=1569) | pp. 20–23 |
| 程式碼結構 | [▶ 34:29](https://youtu.be/1PdYultZ6LQ?t=2069) | pp. 25–26 |
| 設定檔與輸出 | [▶ 39:05](https://youtu.be/1PdYultZ6LQ?t=2345) | pp. 28–33 |
| 怎麼執行 | [▶ 50:48](https://youtu.be/1PdYultZ6LQ?t=3048) | p. 34 |

---

## 1. 複習：MQSim 要模擬哪些東西

SSD 分前端和後端（投影片 pp. 4–9）。

**後端（back end）** [▶ 01:15](https://youtu.be/1PdYultZ6LQ?t=75)：flash 晶片。也可以是 PCM、3D XPoint 等別種記憶體。通道 → 晶片 → die → plane → block → page。

**前端（front end）** [▶ 02:38](https://youtu.be/1PdYultZ6LQ?t=158)：

| 元件 | 做什麼 |
|---|---|
| **HIL**（Host Interface Logic，主機介面層） | 用 SATA 或 NVMe 跟主機溝通 |
| **FTL** | 位址轉換、快取、垃圾回收、wear leveling、排程 |
| **FCC**（Flash Channel Controller） | 送命令給晶片，傳資料 |

FTL 為什麼要存在，見[第 1 集](01-ssd-organization-and-nand-basics.md)和[第 3 集](03-advanced-commands-and-address-mapping.md)。這裡多兩個名詞：

- **Cached mapping table** [▶ 05:47](https://youtu.be/1PdYultZ6LQ?t=347)：映射表太大，DRAM 裡只放一部分
- **寫入快取（write cache／data cache）** [▶ 07:07](https://youtu.be/1PdYultZ6LQ?t=427)：DRAM 存最近讀寫的資料，減少搶通道、搶晶片，延遲變短

---

## 2. MQSim 的三個重點

[▶ 08:02](https://youtu.be/1PdYultZ6LQ?t=482)（投影片 p. 11）MQSim 是開源的 C++ 程式（MIT 授權）：<http://github.com/CMU-SAFARI/MQSim>。論文發表於 FAST 2018。

它強調三件事：

### 2.1 支援多佇列協定

[▶ 09:53](https://youtu.be/1PdYultZ6LQ?t=593)（投影片 pp. 12–13）

| | SATA | NVMe |
|---|---|---|
| 原本為誰設計 | 傳統硬碟（要等機械轉動，很慢） | SSD |
| 佇列 | 面對裝置只有**一條** | **很多條**，程序可以有自己的 |
| 每秒 I/O 次數（IOPS） | 數千 | 數百萬 |
| 誰負責排程與公平 | 作業系統的 I/O scheduler | **SSD 自己** |

NVMe 省掉了作業系統這一層，比較快。代價是：排程和公平的責任，全丟給 SSD。[▶ 13:08](https://youtu.be/1PdYultZ6LQ?t=788)（這個問題在[第 9 集](09-flin-fair-nvme-scheduling.md)詳談。）

### 2.2 要在穩定狀態下測

[▶ 13:23](https://youtu.be/1PdYultZ6LQ?t=803)（投影片 p. 14）**剛出廠（fresh out of the box，FOB）**的 SSD 測起來特別好看，但不真實：

- 到處都是空頁，不用**垃圾回收**
- **data cache** 還是空的，沒有「熱身」

所以要在**穩定狀態（steady state）**測：垃圾回收會發生，快取也有內容。

很多模擬器做不好，因為：

- 要先寫滿整顆 SSD，太慢
- 網路上的 trace 太短，不夠熱身

MQSim 用**預先處理（preconditioning）**來支援穩定狀態。

### 2.3 模擬完整的請求延遲

[▶ 15:31](https://youtu.be/1PdYultZ6LQ?t=931)（投影片 p. 15）

![4 KB 讀取的延遲](figs/ep06-request-latency.png)

讀取完成後，結果會記到**完成佇列（completion queue）**；請求是從**提交佇列（submission queue，SQ）**進來的。兩種佇列都在主機和裝置之間。

【推算】把圖上的數字加起來，大約 $4 \times 1 + 50 \sim 110 + 20 + 4 \approx 78 \sim 138$ µs（前四段以上限 1 µs 計）。讀 flash 佔了大部分。

【口頭】[▶ 19:27](https://youtu.be/1PdYultZ6LQ?t=1167) 換成 Z-NAND 或 3D XPoint 這種快的記憶體，讀取約 3 µs，傳輸也更快。所以模擬器每一段都要算準，不能只看 flash。

---

## 3. 前後端各模擬了什麼

### 3.1 後端

[▶ 19:56](https://youtu.be/1PdYultZ6LQ?t=1196)（投影片 p. 16）

- 三段延遲：送命令和位址、flash 讀寫、傳資料。1／2／3 bit 的 cell 各有不同
- **平行度**：不同 die 可以同時做事；同 die 的 plane 可以用 multi-plane 一起做
- **進階命令**：multi-plane、copy-back（資料不出晶片）、cache read、cache program（【口頭】）
- **讀寫大小不同**：[▶ 22:19](https://youtu.be/1PdYultZ6LQ?t=1339) 寫入一定是一整頁（例如 16 KB），讀取可以只讀一部分（4 KB、8 KB）

### 3.2 前端

[▶ 23:23](https://youtu.be/1PdYultZ6LQ?t=1403)（投影片 p. 17）

- 主機介面：NVMe 多佇列、SATA NCQ
- NVMe 的四種優先權：urgent、high、medium、low
- Data cache：DRAM，滿了就丟最久沒用的（**LRU**）
- FTL：位址轉換、垃圾回收與 wear leveling、**TSU**（Transaction Scheduling Unit，排程單元）、多個 flow 同時跑

---

## 4. 運作機制：離散事件模擬

### 4.1 概念

[▶ 26:09](https://youtu.be/1PdYultZ6LQ?t=1569)（投影片 p. 20）**離散事件（discrete event）**模擬：每個動作（送命令、讀完資料…）都是一個**事件**，有完成的時間。模擬器不是一奈秒一奈秒往前走，而是**直接跳到下一個事件的時間**。

![事件引擎](figs/ep06-event-engine.png)

事件放在**紅黑樹**（一種自動平衡的排序樹，找最小值很快）裡：

- key：完成的時間
- value：時間到了要呼叫的函式（callback）

### 4.2 啟動的三步

[▶ 28:20](https://youtu.be/1PdYultZ6LQ?t=1700)（投影片 pp. 21–22）所有元件（FTL、SSD 裝置、TSU…）都是**物件**，放在一個 map 裡。引擎對每個物件依序做：

1. `Setup_triggers()`：接好通知。例如「A 做完時通知 B」
2. `Validate_simulation_config()`：檢查設定對不對
3. `Start_simulation()`：開始

然後進主迴圈（投影片 p. 22 的 `Engine.cpp`，簡化）：

```cpp
while (true) {
    if (_EventList->Count == 0 || stop) break;      // 沒事件了就結束
    EventTreeNode* minNode = _EventList->Get_min_node();
    ev = minNode->FirstSimEvent;
    _sim_time = ev->Fire_time;                      // 時鐘直接跳過去
    while (ev != NULL) {                            // 同一時間可能有好幾個事件
        if (!ev->Ignore)
            ev->Target_sim_object->Execute_simulator_event(ev);
        /* 換下一個，刪掉用過的 */
    }
    _EventList->Remove(minNode);
}
```

### 4.3 怎麼加一個事件

[▶ 32:05](https://youtu.be/1PdYultZ6LQ?t=1925)（投影片 p. 23）用 `Register_sim_event()`，給四個參數：**什麼時候**、**叫誰**、**附帶資料**、**事件種類**。

例如「讀取命令和位址送完了」：

```cpp
Simulator->Register_sim_event(
    Simulator->Time() + suspendTime + target_channel->ReadCommandTime[...],
    this, dieBKE,
    (int)NVDDR2_SimEventType::READ_CMD_ADDR_TRANSFERRED);
```

時間到，就會呼叫 `this` 的 `Execute_simulator_event()`，裡面再看事件種類決定做什麼。

【口頭】[▶ 33:45](https://youtu.be/1PdYultZ6LQ?t=2025) 要加新元件，就照這套介面做：實作上面幾個函式，用 `Register_sim_event()` 排事件。

---

## 5. 程式碼結構

[▶ 34:29](https://youtu.be/1PdYultZ6LQ?t=2069)（投影片 p. 25）

| 路徑 | 內容 |
|---|---|
| `ssdconfig.xml` | SSD 長什麼樣 |
| `workload.xml` | 要跑什麼工作 |
| `traces/` | trace 檔 |
| `src/sim` | 模擬引擎 |
| `src/nvm_chip` | die、plane、block、page |
| `src/ssd` | FTL、TSU |
| `src/host` | trace／合成工作的產生、PCIe |

請求走的路（投影片 p. 26）[▶ 36:54](https://youtu.be/1PdYultZ6LQ?t=2214)：

![程式碼流程](figs/ep06-code-flow.png)

---

## 6. 設定檔

### 6.1 `ssdconfig.xml`：SSD 的規格

[▶ 39:05](https://youtu.be/1PdYultZ6LQ?t=2345)（投影片 pp. 28–30）

| 類別 | 參數 | 意思 |
|---|---|---|
| 主機 | `PCIe_Lane_Bandwidth`、`PCIe_Lane_Count` | 每條 lane 幾 GB/s、共幾條 |
| 裝置 | `HostInterface_Type` | `NVME` 或 `SATA` |
| | `IO_Queue_Depth` | 主機端佇列多長 |
| | `Data_Cache_Capacity` | DRAM 資料快取大小（bytes） |
| | `Ideal_Mapping_Table` | `true`＝假設映射表全在 DRAM（理想值，真實 SSD 不是） |
| | `Transaction_Scheduling_Policy` | `OUT_OF_ORDER`（來自 Sprinkler，HPCA 2014）或加上 NVMe 優先權的 `PRIORITY_OUT_OF_ORDER` |
| | `Flash_Channel_Count`、`Flash_Channel_Width`、`Chip_No_Per_Channel` | 通道數、寬度、每通道幾顆晶片 |
| NAND | `Flash_Technology` | `SLC`、`MLC`、`TLC` |
| | 讀取延遲 | LSB／CSB／MSB 頁可以分開設（ns） |
| | 寫入延遲、`Block_Erase_Latency` | ns |
| | `Block_PE_Cycles_Limit` | 每個 block 能擦幾次 |
| | `Die_No_Per_Chip`、`Plane_No_Per_Die`、`Block_No_Per_Plane`、`Page_No_Per_Block` | 每層的數量 |
| | `Page_Capacity`、`Page_Metadata_Capacity` | 一頁的大小、放 metadata 的小區域大小 |

> 口頭與投影片的差異：[▶ 42:36](https://youtu.be/1PdYultZ6LQ?t=2556) 講者把 `Flash_Channel_Width` 說成「頻寬」，投影片寫的是「寬度，單位 byte」，以投影片為準。

【口頭】[▶ 43:47](https://youtu.be/1PdYultZ6LQ?t=2627) 每頁有一小塊放 metadata，例如這頁對應的邏輯位址。[第 7 集](07-garbage-collection.md)的垃圾回收會用到。

### 6.2 `workload.xml`：要跑的工作

兩種：

**Trace-based** [▶ 44:56](https://youtu.be/1PdYultZ6LQ?t=2696)（投影片 p. 31）：重播錄好的真實 I/O（例如 MSR Cambridge、YCSB）。

**Synthetic** [▶ 46:37](https://youtu.be/1PdYultZ6LQ?t=2797)（投影片 p. 32）：模擬器自己產生請求。

| 參數 | 意思 | 用在 |
|---|---|---|
| `Priority_Class` | NVMe 優先權 | 兩者 |
| `Channel_IDs`、`Chip_IDs`、`Die_IDs`、`Plane_IDs` | 這個 flow 用哪些資源 | 兩者 |
| `Initial_Occupancy_Percentage` | 一開始 SSD 已經裝了幾 % 資料 | 兩者 |
| `File_Path`、`Percentage_To_Be_Executed`、`Time_Unit` | trace 檔、跑幾 %、時間單位 | trace |
| `Read_Percentage` | 讀取佔幾 % | 合成 |
| `Address_Distribution` | 位址怎麼分布，例如 `RANDOM_UNIFORM` | 合成 |
| `Generated_Aligned_Addresses`、`Address_Alignment_Unit` | 位址要不要對齊、對齊單位（以 512 B 的 sector 計） | 合成 |
| `Request_Size_Distribution`、`Average_Request_Size` | 請求大小（sector） | 合成 |
| `Synthetic_Generator_Type`、`Average_No_of_Reqs_in_Queue` | 用佇列深度控制產生速度 | 合成 |

【推算】投影片範例 `Address_Alignment_Unit = 16`：$16 \times 512 = 8$ KiB，跟口頭說的「8K」一致。`Average_Request_Size = 8` 就是 4 KiB。

`Initial_Occupancy_Percentage` 就是 2.2 節「不要拿全新 SSD 來測」的開關之一。

### 6.3 輸出檔

[▶ 48:46](https://youtu.be/1PdYultZ6LQ?t=2926)（投影片 p. 33）主機部分先看這幾個：

- 請求數（讀／寫各幾個）
- IOPS、頻寬（讀／寫）
- 回應時間（平均、最小、最大）

裝置部分還有很多，例如 FTL 各佇列的統計。改了模擬器之後，就比這些數字，看有沒有變好。

---

## 7. 怎麼執行

[▶ 50:53](https://youtu.be/1PdYultZ6LQ?t=3053)（投影片 p. 34）

```bash
make
./MQSim -i <SSD 設定檔> -w <工作設定檔>
```

Windows：用 Visual Studio 開 `MQSim.sln`，選 Release，編譯，再用同樣的參數執行。

課堂沒有現場示範。

---

## 8. 一頁速查表

| 概念 | 重點 | 關鍵一步 |
|---|---|---|
| SATA → NVMe | 一條佇列 → 很多條 | 排程與公平改由 SSD 負責 |
| 穩定狀態 | 不要測全新的 SSD | 先塞資料，讓 GC 會發生 |
| 讀取延遲 | flash 50～110 µs ＋ 傳輸 20 µs 佔大宗 | 快的記憶體則每段都重要 |
| 離散事件 | 直接跳到下一件事 | 紅黑樹拿最小時間 |
| 加事件 | `Register_sim_event(時間, 對象, 參數, 種類)` | 時間＝現在＋要花多久 |
| 請求流程 | Host → Cache → 位址轉換 → TSU → FCC → 晶片 | |
| 設定 | `ssdconfig.xml` ＋ `workload.xml` | |
| 執行 | `./MQSim -i … -w …` | |

---

## 9. 與後續集數的連結

| 本集觀念 | 後面在哪裡用到 |
|---|---|
| 垃圾回收、頁的 metadata | [第 7 集](07-garbage-collection.md) |
| NVMe 多佇列、SSD 要自己顧公平 | [第 9 集](09-flin-fair-nvme-scheduling.md)：FLIN，也是用 MQSim 評估 |
| 用 MQSim 做的研究 | [第 4 集](04-flash-cosmos-in-flash-bitwise.md)、[第 5 集](05-genstore-in-storage-genome-filtering.md) |

---

## 附：本集一句話總結

> **MQSim 是用「事件樹」推動的 SSD 模擬器：它把 NVMe 多佇列、穩定狀態、完整的請求延遲都算進去，讓你不用做硬體就能試新點子。**

---

*筆記依據 Rakesh Nadig（ETH Zürich SAFARI 研究群）「Lecture 6: Introduction to MQSim」錄影逐字稿（英文自動字幕，52:21）與 投影片 `pns_modern_ssds_spring2023_intro_to_mqsim.pdf` pp. 1–35 整理。*
