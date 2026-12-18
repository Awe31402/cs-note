# AI CAN Bus Reverse Engineering（用 Claude Code 反推 CAN 訊號）

> 影片：[AI CAN Bus Reverse Engineering [Claude Code]](https://youtu.be/jQDqWuL5-nQ)
> 講者：Martin Falch（CSS Electronics），2026-07-06 上傳，31 分鐘
> 原文引用取自 YouTube 自動英文字幕，標的是影片時間（點了會跳到那一秒）。字幕是機器聽打的，少數字有錯（例如把 CANsub.2 聽成「CAN bus 2」、Claude 聽成「cloud」），引用時已照原字幕保留。

車上的 CAN 框你錄得到，但只看得到 ID 和一堆 byte；「哪幾個位元是車速、乘多少、加多少」只有車廠知道。傳統做法是人盯著 SavvyCAN 看位元翻轉，一個訊號要 2～6 小時，還得是老手。這支影片示範：**錄一份「原始 CAN＋參考訊號」，交給一個 Claude Code skill 跑統計分析，5～10 分鐘產出 DBC 檔**。重點不是 AI 會魔法，而是「有乾淨的參考訊號」加上「讓 AI 只看統計結果、不看幾百萬個原始框」。

---

## 1. 基本概念

> "Only the manufacturer is able to say how to go from the raw CAN bus data into what we call physical values, meaning the decoded and scaled signals such as speed in kilometers per hour, rpm, temperatures in degrees Celsius." — [1:30](https://youtu.be/jQDqWuL5-nQ?t=90)

- **Reverse engineering（反推）**：從原始框找出某個訊號的解碼規則：在哪個 **CAN ID**、從第幾個位元開始（start bit）、幾個位元長、**位元組順序**（endianness，Intel／Motorola）、有沒有號、**scale**（乘數）、**offset**（加數）。
- **Physical value（物理值）**：解碼後有單位的值，例如 km/h、rpm、°C。公式：`物理值 = 原始整數 × scale + offset`。
- **DBC 檔**：記錄上面這些規則的文字檔，工具載入後就能把原始框直接解成物理值。
- **什麼時候不用反推**（[2:00](https://youtu.be/jQDqWuL5-nQ?t=120)）：

  | 情況 | 能拿到什麼 |
  | --- | --- |
  | 重型車輛（卡車） | **J1939** 是標準協定，買一份 J1939 DBC 就能解大部分 |
  | 自己的油車 | **OBD-II** 請求：問車子要車速、轉速等，但只是「折扣版」的一小部分 |
  | 想要車廠私有的完整訊號 | 只能反推 |
  | 車隊遠端監控（telematics）業者 | 混合車隊常要補 DBC，專業上也要反推（[3:00](https://youtu.be/jQDqWuL5-nQ?t=180)） |

- **Claude Code skill**（[5:30](https://youtu.be/jQDqWuL5-nQ?t=330)）：一個資料夾，放給 Claude 的說明（何時用、支援哪些流程、每步怎麼做）、參考文章、硬體與 python-can 的文件，以及 Claude 自己寫好的 Python 分析腳本。skill 開源在 GitHub（連結在影片說明欄）。
- **python-can**：Python 的 CAN 介面函式庫，本書 [9.5](../notes/ch09/9.5-python-can.md) 有介紹。影片說任何支援 python-can 的介面都能用這個流程（[10:47](https://youtu.be/jQDqWuL5-nQ?t=647)）。

---

## 2. 框架與元件地圖

![AI 反推 CAN 訊號的流程](figs/ai-re-workflow.png)

### 2.1 元件地圖

```text
CANsub.2（CSS 的 CAN 介面）  ---- 雙通道、LCD 顯示即時狀態、內建 webCAN
  通道 1：OBD-II              ---- 送 OBD-II 請求拿參考訊號
  通道 2：非接觸式 CAN 讀取器 ---- 夾在 CAN_H／CAN_L 線上拿私有原始資料
webCAN                        ---- 裝置上內建的網頁工具：看框、DBC 即時解碼、畫圖、匯出 CSV
CSV（同一份、照時間排）        ---- 原始 CAN＋參考訊號，交給 Claude
Claude Code＋skill            ---- 跑 Python 腳本做統計，輸出 DBC＋對照圖
參考訊號來源                   ---- OBD-II／儀表板影片 OCR／人手輸入的網頁小程式
```

---

## 3. 總流程

入口：你想知道車上「車速」藏在哪個 ID 的哪幾個位元。

```text
準備->
    接上匯流排，開 silent mode              ## 1、只聽不講，不干擾行車（12:30）
    同時錄原始 CAN＋參考訊號到同一份 CSV    ## 2、重點關注：沒有參考訊號就沒戲（7:26）
交給 Claude Code skill->
    Survey：看每個 ID、每個 byte 怎麼變      ## 3、排掉計數器、checksum（16:30）
    Correlation：候選欄位跟參考訊號比       ## 4、先不管 scale／offset（17:30）
    Bitsearch：試遍起始位／長度／順序／有無號 ## 5、找出最吻合的組合（18:00）
    Fit：先求 scale，再求 offset             ## 6、（18:30）
    輸出 DBC＋對照圖                         ## 7、照應用／訊號分資料夾（19:00）
驗證->
    DBC 載入 webCAN，邊動邊看圖對不對        ## 8、（26:30）
```

---

## 4. 詳細分析

### 4.1 為什麼不能直接把原始 log 丟給 AI（7:00～8:00）

> "Claude will not have a chance at reverse engineering anything if it just gets, for example, a raw CAN trace that might consist of, let's say, millions of CAN frames." — [6:30](https://youtu.be/jQDqWuL5-nQ?t=390)

> "In order for Claude Code to have a chance at actually successfully reverse engineering the signal you're interested in, you have to tell it what that signal looks like." — [7:30](https://youtu.be/jQDqWuL5-nQ?t=450)

兩個關鍵設計：

1. **AI 只看統計結果**：幾百萬個框塞不進 context window。所以 skill 用 Python 腳本做分析，Claude 只讀腳本吐出來的排名、相關係數、圖。
2. **一定要有參考訊號**：你沒有解碼規則，就得給一個「跟目標訊號高度相關」的東西讓它比對。

### 4.2 參考訊號三種，由好到差（7:26～10:47）

> "If these options are not available, as a last resort, the skill also supports that you can use human input." — [9:30](https://youtu.be/jQDqWuL5-nQ?t=570)

| 來源 | 怎麼做 | 品質 | 什麼時候用 |
| --- | --- | --- | --- |
| OBD-II | 介面每 300 ms 送一次請求問車速，回覆跟原始框錄在同一份檔 | 幾乎完美 | 油車；skill 內附 OBD-II DBC，Claude 能自己解出參考值 |
| GPS 轉 CAN 模組 | 另一個 CAN 來源給車速 | 幾乎完美 | 影片只帶過（[9:00](https://youtu.be/jQDqWuL5-nQ?t=540)） |
| 影片 OCR | 拍儀表板數字（手機或 webcam），Python 把影片轉成時間序列 | 接近完美 | 電動車常沒有 OBD-II |
| 人手輸入 | skill 的網頁小程式：一手轉旋鈕，一手拉 0～100% 滑桿；再定點取樣 | 雜訊大 | 沒有任何數位來源，只能用眼睛看 |

OCR 的小撇步（[20:30](https://youtu.be/jQDqWuL5-nQ?t=1230)）：webcam 比手機好，因為**時間跟 PC 同步**（也就跟 CAN 介面同步）；傍晚拍，避免陽光反光；鏡頭固定好。不過講者故意用最差的條件拍，結果還是行。

### 4.3 為什麼兩路資料要錄在同一份檔（14:00～15:30）

> "In many, many modern cars, the access to the raw proprietary CAN bus data is going to be deliberately blocked by the manufacturer through the OBD-II connector." — [14:00](https://youtu.be/jQDqWuL5-nQ?t=840)

> "You essentially need to have these two data sources in a single file in order for Claude to be able to do his thing." — [15:00](https://youtu.be/jQDqWuL5-nQ?t=900)

很多新車的 OBD-II 接頭後面有**閘道器（gateway）**擋著，只回 OBD-II 請求，不讓私有原始框流出來。解法：

- 通道 1 接 OBD-II 拿參考訊號；
- 通道 2 用**非接觸式 CAN 讀取器**夾在車內 CAN_H／CAN_L 線束上（常要拆面板）拿原始框；
- 雙通道錄進**同一個照時間排好的檔**。分開錄就沒辦法逐點比對，整個方法就失效了。

### 4.4 Survey：先把雜訊排掉（16:30～17:30）

> "This serves the purpose of, for example, identifying if some of the CAN IDs are irrelevant to the subsequent analysis, and also if some of the data bytes seem to be, for example, counter signals, checksums, or other types of signals that might disturb the subsequent correlation analysis." — [17:00](https://youtu.be/jQDqWuL5-nQ?t=1020)

跟人用 SavvyCAN 看「哪些位元在翻」是同一件事，只是 Claude 一次掃整份 log。**計數器**（每框加 1）、**checksum** 都會一直變，但跟車速無關，留著會干擾下一步的相關性排名。

### 4.5 Correlation → Bitsearch → Fit（17:30～19:00）

> "It will try and look at how well these correlate against the reference signal without having to take into account the scale and the offset because we do not know that information yet." — [17:30](https://youtu.be/jQDqWuL5-nQ?t=1050)

> "Claude does essentially all of the potential variations of, you know, bit start, bit length, endianness, signed, unsigned, all of that stuff in a lot of iterations." — [18:00](https://youtu.be/jQDqWuL5-nQ?t=1080)

| 步驟 | 做什麼 | 為什麼這樣排 |
| --- | --- | --- |
| Correlation | 以 byte 為單位切候選欄位，算跟參考訊號的相關性，挑出前幾名 | 相關係數不受 scale／offset 影響，所以還不知道它們也能比 |
| Bitsearch | 對候選欄位窮舉起始位、長度、位元組順序、有無號 | 把範圍縮到前幾名之後，窮舉才跑得完 |
| Fit | 先求 scale（讓曲線形狀對上），再求 offset（讓高度對上） | 有了位元位置，剩下就是線性回歸 |

輸出放在 `decoding output/<應用>/<訊號>/`：DBC、跟參考訊號的對照圖、分析過程的圖。這些圖主要給人看；Claude 走偏時，也可以拿圖把它拉回來（[19:30](https://youtu.be/jQDqWuL5-nQ?t=1170)）。

### 4.6 三個示範（15:33～27:04）

| 示範 | 車／設備 | 參考訊號 | 結果 |
| --- | --- | --- | --- |
| 1 | Mercedes E350 | OBD-II | 一次要車速＋轉速，都對，5 分鐘內 |
| 2 | 舊 Opel Astra | 拍儀表板做 OCR（也錄了 OBD-II，但**沒給 Claude**，只拿來事後證明） | 車速對 |
| 3 | CANmod.input（0～10 V 類比轉 CAN 的模組）＋8 個旋鈕的電位器板 | 人手拉滑桿＋定點取樣 | 雜訊很大還是解對；而且自己猜到其他 7 個旋鈕用同樣編法，一口氣做出 8 個訊號的 DBC |

示範 3 的兩階段輸入（[24:00](https://youtu.be/jQDqWuL5-nQ?t=1440)）：

1. **第一輪**：一手轉旋鈕 0→100%→0，另一手同時拉滑桿，來回幾次。兩手很難同步，所以很吵。
2. **第二輪**：把旋鈕停在 0%，按「0% 取樣」錄 2 秒；再停在 50%、錄 2 秒……這些**定點取樣當錨點**，補上第一輪的不準。

> "Based on the decoding rules it found for the first gauge, it sort of figures out that probably the next gauge values are also encoded in these and these data bytes." — [26:00](https://youtu.be/jQDqWuL5-nQ?t=1560)

### 4.7 CANsub.2 對這件事的幫助（10:47～15:33）

這段是自家產品介紹，講者自己也說 CANsub.2 對反推來說「有點規格過頭」（[11:00](https://youtu.be/jQDqWuL5-nQ?t=660)）。跟 CAN 本身有關、值得記的是這幾個功能為什麼重要：

| 功能 | 為什麼對反推有用 | 對照本書 |
| --- | --- | --- |
| Silent mode | 只聽不送，**連 ACK 都不送**，在行駛中、安全相關的車上不會干擾匯流排 | ACK 見 [3.1.4](../notes/ch03/3.1.4-control-crc-ack-eof.md) |
| 顯示 error frame | 接錯線、鮑率不對時馬上看得出來 | [7.3](../notes/ch07/7.3-error-detection.md)、[7.4](../notes/ch07/7.4-fault-confinement.md) |
| LCD 顯示 fps、bus load、鮑率 | Claude 在跑時，終端機看不太出狀態；看 LCD 知道資料有沒有在進來 | — |
| 雙通道 | OBD-II 和私有線束同時錄、同一份時間軸 | — |
| webCAN | 裝置內建網頁 GUI，不用裝軟體、不用網路；DBC 即時解碼、J1939／ISO-TP 傳輸層、畫圖 | 分析儀見 [8.2](../notes/ch08/8.2-can-bus-analyzers.md) |

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| Reverse engineering | 從原始框推出訊號的解碼規則 |
| Physical value | 解碼後有單位的值（km/h、rpm、°C） |
| DBC | 存放解碼規則（ID、起始位、長度、順序、scale、offset）的檔案 |
| Scale／Offset | `物理值 = 原始值 × scale + offset` |
| Endianness | 多個 byte 的排列順序（Intel＝小端、Motorola＝大端） |
| Reference signal | 跟目標訊號高度相關、你拿得到的訊號 |
| OBD-II | 車用診斷標準，用請求／回覆拿標準參數 |
| J1939 | 重型車輛的標準 CAN 協定，ID 和訊號大多公開定義 |
| ISO-TP | 把超過 8 byte 的資料切成多個 CAN 框傳的傳輸層 |
| Gateway | 擋在 OBD-II 接頭和車內私有匯流排之間的 ECU |
| Contactless CAN reader | 夾在線束外面、不剪線就能讀 CAN 的感應式讀取器 |
| Silent mode | 介面只收不送（不送 ACK、不送錯誤框） |
| Survey／Correlation／Bitsearch | skill 的三個分析步驟：掃全貌、比相關性、窮舉位元位置 |
| OCR | 從影像辨識文字，這裡用來把儀表板數字轉成時間序列 |
| Claude Code skill | 一個資料夾，放給 Claude 的說明、參考資料和腳本 |

---

## 6. 重點整理

- **反推要找的是 7 樣東西**：ID、起始位、長度、位元組順序、有無號、scale、offset。找到就能寫成 DBC。
- **參考訊號決定成敗**：OBD-II 最好，影片 OCR 次之，人手輸入最後。沒有參考訊號，AI 也沒用。
- **兩路資料要同一份檔、同一條時間軸**：新車常要另外夾線讀私有匯流排。
- **AI 不看原始框**：Python 腳本做統計，Claude 只讀結果和圖，context 才夠用。
- **分析順序**：Survey 排雜訊 → Correlation 不管 scale 先找候選 → Bitsearch 窮舉位元位置 → Fit 求 scale、offset。
- **時間**：傳統 2～6 小時一個訊號 → 這個流程 5～10 分鐘（[30:00](https://youtu.be/jQDqWuL5-nQ?t=1800)）；乾淨參考訊號下幾乎 100% 成功。
- 一句話記住：**「AI 不是看懂 CAN，而是幫你把『這串位元跟車速的曲線長得像不像』算幾千遍。」**
- **所以呢**：本書講的是「自己定 ID、自己定格式」的專案；真實車上的訊號格式是別人定的，這支影片補上「怎麼把它找出來」。要自己試，可以用影片附的範例資料跑示範 1、2，不需要硬體（[27:30](https://youtu.be/jQDqWuL5-nQ?t=1650)）。

---

## 7. 延伸資源

- 完整文章：<https://www.csselectronics.com/pages/can-bus-reverse-engineering-ai-llm-claude>
- skill 原始碼、範例資料：影片說明欄的 GitHub 連結
- 本書相關：[8.2 CAN 分析儀](../notes/ch08/8.2-can-bus-analyzers.md)、[8.3 自製 sniffer](../notes/ch08/8.3-project11-sniffer.md)、[9.5 python-can](../notes/ch09/9.5-python-can.md)
