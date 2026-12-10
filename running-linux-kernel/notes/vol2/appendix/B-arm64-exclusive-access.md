# 附錄 B：ARM64 中的獨占訪問指令（卷2 p.307–312）

在多核 ARM64 處理器上，單純用 `ldr` 讀出變數、改完再用 `str` 寫回，一定會因為兩顆核心同時交錯讀改寫而把資料蓋爛；但若每次原子操作都把整條系統匯流排鎖死，多核擴充性又會直接崩盤。ARMv8（在 LSE 原子指令之前）的核心解法是一對基於**樂觀鎖（LL/SC）**思想的獨占存取指令 **`ldxr` / `stxr`**——它們不鎖匯流排，而是靠處理器內部的**獨占監控器（Exclusive Monitor）** 搭配 **MESI 快取一致性協定**，精準偵測「在我讀完到寫回之間，有沒有別人動過這個位址」。

---

## 1. 基本概念

### 1.1 `ldxr` 與 `stxr` 指令配對

| 指令 | 全稱／定位 | 硬體動作與回傳值 |
| --- | --- | --- |
| **`ldxr Xt, [Xn]`** | 記憶體獨占載入（Load Exclusive Register） | 本質上是一條 `ldr`，但同時透過**獨占監控器**把 `[Xn]` 標記為獨占存取模式，並把監控器狀態設為**獨占訪問狀態** |
| **`stxr Ws, Xt, [Xn]`** | 記憶體獨占條件儲存（Store Exclusive Register） | 僅在監控器處於獨占訪問狀態且位址與 `ldxr` 一致時寫入成功：成功回傳 **`Ws = 0`** 並將監控器重置為開放狀態；失敗回傳 **`Ws = 1`** 且放棄寫入 |

> **為什麼仿真器無法單步除錯 `ldxr` 到 `stxr` 之間？** 原書特別提醒：`ldxr` 與 `stxr` 配對構成不可分割的原子語義，連硬體仿真器也無法在其間正常單步中斷而不破壞獨占狀態（卷2 p.307）。

### 1.2 獨占監控器的兩種狀態

1. **開放訪問狀態（Open Access State）**：初始狀態或已完成／被干擾清除後的狀態；在此狀態下執行 `stxr` **必然失敗（回傳 1）**且狀態維持開放。
2. **獨占訪問狀態（Exclusive Access State）**：執行 `ldxr` 標記位址後進入；若之後尚未被其他核心撤銷且位址吻合，`stxr` **成功（回傳 0）**並退回開放狀態。

### 1.3 三層獨占監控器（以 Cortex-A72 為例）

ARMv8 依記憶體共享屬性與快取一致性層級，將獨占監控器劃分為三種（卷2 p.308）：

| 監控器層級 | 駐留硬體位置 | 負責監控的記憶體類型 | 實戰注意事項 |
| --- | --- | --- | --- |
| **本地獨占監控器（Local Monitor）** | 各核 L1 記憶體子系統 | 非共享（`Non-shareable`）記憶體 | 支援 `ldxr` / `stxr` / 獨占清除 |
| **內部快取一致性全域監控器（Internal Coherent Global Monitor）** | 處理器 L1 或 L2 記憶體子系統 | 共享、回寫、普通記憶體（`Shareable Write-Back Normal`） | 須**開啟 MMU 並使能快取**才生效，利用 MESI 協同同步各核本地監控器 |
| **外部全域獨占監控器（External Global Monitor）** | 晶片內部互連匯流排（如 AXI）或快取一致性控制器 | 裝置記憶體（Device）或內部共享但**未使能快取**的記憶體 | 支援 AXI `read-exclusive` / `write-exclusive`；**並非每顆 SoC 都有實作！** |

> **經典踩坑（樹莓派 4B / BCM2711）**：BCM2711 晶片**沒有實作外部全域獨占監控器**。當 MMU 尚未開啟時，存取實體記憶體預設退化為 Device 屬性，此時若呼叫 `ldxr`/`stxr` 就會觸發不可預測的錯誤（卷2 p.308）。

---

## 2. 框架與檔案地圖

![ARM64 獨占存取三層獨占監控器與多核鎖競爭 MESI 時序](figs/B-arm64-exclusive-monitor.png)

要真正看懂 `ldxr`/`stxr` 如何在多核間保證互斥，不能只看指令本身，必須同時盯緊**兩條狀態線**：
1. **獨占監控器狀態線**：各核的 Local Monitor 經由 Internal Coherent Global Monitor 聯動——一旦某核 `stxr` 成功，全域監控器會立刻把競爭核心的本地監控器打回 Open。
2. **MESI 快取行狀態線**：`ldxr` / `stxr` 觸發的 `BusRd` / `BusUpgr` / `BusRdX` 訊號，確保寫入前後快取行資料嚴格串行化與最新可見。

### 2.1 相關對照章節地圖

| 來源／章節 | 對應內容 |
| --- | --- |
| 卷2 附錄 B（p.307–312） | `my_atomic_set` 範例、三層獨占監控器、`get_lock` 雙核 T0–T5 時序 |
| [卷2 1.1 原子操作](../ch01/1.1-atomic-operations.md) | Linux 5.0 核心如何使用 `ldxr`/`stxr` 實作 `atomic_add` / `cmpxchg` |
| [附錄 C：圖解 MESI 狀態轉換](C-mesi-state-transitions.md) | 本附錄 T2–T5 所依賴的 `BusRd` / `BusUpgr` / `BusRdX` 完整轉換規則 |

---

## 3. 總流程（`get_lock` 多核搶鎖 T0–T5 硬體時序樹）

```
T0 初始狀態：CPU0(I, Open) ｜ CPU1(I, Open)，無人持鎖（卷2 p.309）
 │
 ├── T1–T2：CPU0 執行 ldxr w1, [x0]（卷2 p.310）
 │    ├── MESI：CPU0 快取行 I → E（讀出 lock = 0）
 │    └── 監控器：CPU0 Local Monitor Open → Exclusive
 │
 ├── T3：CPU1 緊接著執行 ldxr w1, [x0]（卷2 p.310）
 │    ├── MESI：CPU0 快取行 E → S 並送上匯流排；CPU1 快取行 I → S
 │    └── 監控器：CPU1 Local Monitor Open → Exclusive（兩核皆為 Exclusive！）
 │
 ├── T4：CPU0 先一步執行 stxr w2, w1, [x0] 寫入 1（卷2 p.310）       ★ 勝負分界點
 │    ├── CPU0 stxr 成功（w2 = 0），成功搶鎖！
 │    ├── 監控器：CPU0 轉 Open → 內部全域監控器同步把 CPU1 Local Monitor 改回 Open！
 │    └── MESI：CPU0 快取行 S → M 並發 BusUpgr → CPU1 收到後快取行 S → I
 │
 └── T5：CPU1 接著執行 stxr w2, w1, [x0]（卷2 p.311）
      ├── MESI：CPU1 為 I 發出 BusRdX → CPU0(M) 將最新值寫回主存並轉 I
      └── 監控器檢查：CPU1 Local Monitor 已於 T4 被清為 Open → stxr 回傳 w2 = 1 失敗！
           └── 執行 cbnz w2, retry 跳回重頭再次 ldxr 輪詢
```

---

## 4. 詳細分析

### 4.1 `my_atomic_set`：基本 LL/SC 迴圈範式

> 原文摘錄：「ldxr是内存加载指令的一种，不过它会通过独占监控器（exclusive monitor）来监控器这个内存的访问，独占监控器会把这个内存地址标记为独占访问模式……而stxr是有条件的存储指令，它会把新数据写入ldxr指令标记独占访问的内存地址里。」（卷2 p.307）

```asm
// 卷2 p.307：<獨占訪問的示例>
my_atomic_set:
1:
    ldxr    x2, [x1]        // 以獨占方式載入 [x1] 至 x2，並將本地監控器設為 Exclusive
    orr     x2, x2, x0      // 執行位元 OR 修改（此處仍僅改動本地暫存器）
    stxr    w3, x2, [x1]    // 嘗試獨占寫回：成功則 w3=0 並切回 Open；失敗則 w3=1
    cbnz    w3, 1b          // 若 w3 != 0（中途遭他核或中斷破壞獨占），跳回標籤 1 重試
```

整個迴圈體現標準的 **Load-Link / Store-Conditional（LL/SC）** 模式：修改期間不鎖定匯流排，把衝突檢測延後到 `stxr` 那一刻；若衝突就由 `cbnz` 無痛重試。

### 4.2 三層監控器與 MMU / 快取的硬體相依性

> 原文摘錄：「以树莓派4B开发板为例，内部使用BCM2711芯片。这块芯片没有实现外部全局独占监控器。因此，在MMU没有使能的情况下，我们访问物理内存变成了访问设备类型的内存。此时，使用ldxr和stxr指令会产生不可预测的错误。」（卷2 p.308）

為何許多 ARM64 裸機教學或核心極早期開機程式碼不敢在開啟 MMU 之前用自旋鎖或原子操作？正是因為一般 SoC（如 BCM2711）往往省略了成本較高的**外部全域獨占監控器**，只靠 L1/L2 的**內部快取一致性全域監控器**來實作多核獨占——而該監控器只在 **MMU 開啟且頁面屬性為 Shareable Write-Back Normal** 時才會啟用。

### 4.3 `get_lock` 雙核競爭：MESI 與監控器雙線聯動

> 原文摘錄：「在T4时刻……CPU0的本地独占监控器会把状态修改为开放访问状态。根据缓存一致性原则，内部缓存一致的全局独占监控器能监控到CPU0的状态已经变成了开放访问状态，因此也会把CPU1的本地独占监控器的状态同步设置为开放访问状态。」（卷2 p.310）

```asm
// 卷2 p.309：<獲取鎖的偽代碼>（註：原書標籤寫 retry:，跳轉筆誤寫 try，此處還原為 retry）
.global get_lock
get_lock:
retry:
    ldxr    w1, [x0]        // 獨占讀取 lock 的值（標記 [x0] 並設 Local Monitor = Exclusive）
    cmp     w1, #1          // 檢查 lock 是否已被持有（1 表示已鎖定）
    b.eq    retry           // 若已被持有則持續重試

    /* 鎖已釋放（w1 == 0），嘗試寫入 1 搶鎖 */
    mov     w1, #1
    stxr    w2, w1, [x0]    // 嘗試獨占寫 1：僅在監控器仍為 Exclusive 時成功（w2=0）
    cbnz    w2, retry       // 若 w2 != 0（如 T4 被他核撤銷獨占），跳回 retry 重試
    ret
```

在 T3 時刻，CPU0 與 CPU1 都讀到了 `lock == 0`，且兩核的本地監控器都處於 `Exclusive`；但當 T4 時刻 CPU0 搶先一步 `stxr` 成功時，**內部快取一致性全域監控器**與 **MESI `BusUpgr`** 會雙管齊下——前者把 CPU1 的本地監控器打回 `Open`，後者把 CPU1 的快取行置為 `I`。於是 T5 時刻 CPU1 即使透過 `BusRdX` 拿回快取行，也因本地監控器已非 `Exclusive` 而被 `stxr` 毫不留情地回傳 `w2 = 1`，確保絕不可能出現兩核同時拿到鎖的災難。

---

## 5. 名詞表

| 術語 | 說明 |
| --- | --- |
| **`ldxr` / `stxr`** | ARMv8 獨占載入／條件獨占儲存指令對（LL/SC 原子原語） |
| **Exclusive Monitor（獨占監控器）** | 追蹤目標位址獨占狀態的硬體狀態機，具 Open Access 與 Exclusive Access 兩態 |
| **Local Monitor** | 位於各核 L1 記憶體子系統的本地監控器，負責 Non-shareable 記憶體 |
| **Internal Coherent Global Monitor** | 位於 L1/L2 且仰賴 MESI 協同運作的全域監控器，負責 Shareable Write-Back Normal 記憶體 |
| **External Global Monitor** | 位於 AXI 互連匯流排的外部監控器，負責 Device 或未開快取記憶體（部分 SoC 如 BCM2711 未實作） |
| **`BusUpgr` / `BusRdX`** | MESI 匯流排訊號：前者通知他核使共享副本失效（S→M），後者為無副本時發起的獨占寫請求（I→M） |

---

## 6. 重點整理

1. **樂觀互斥不鎖匯流排**：俗話說「**先貼封條再改寫，封條撕了重頭來**」——`ldxr` 貼上獨占封條（Exclusive），`stxr` 檢查封條完好才寫入回傳 `0`，若被他核動過就回傳 `1` 由 `cbnz` 重試。
2. **三層監控器決定能用在什麼記憶體**：Shareable Write-Back Normal 走 L1/L2 內部全域監控器（須開 MMU＋快取）；Device／未開快取則仰賴匯流排外部全域監控器。
3. **未開 MMU 切勿亂用 `ldxr`/`stxr`**：如樹莓派 4B（BCM2711）缺少外部全域監控器，MMU 關閉時實體記憶體被視為 Device 類型，執行 `ldxr`/`stxr` 將引發未定義錯誤。
4. **多核搶鎖靠雙線協同**：T4 時刻勝出核心的 `stxr` 會同步觸發「全域監控器把敗者打回 Open」與「MESI `BusUpgr` 把敗者快取行置 `I`」，缺一不可。

> **原書勘誤筆記**：卷2 p.307「监控器这个内存」多一「器」字，且兩處將「开放访问状态」誤印為「开发访问状态」；p.308「本地独立监控器」應為「本地独占监控器」；p.309 `get_lock` 偽程式碼第 7 行標籤為 `retry:`，第 10、15 行卻誤跳向 `try`；p.310 `BusRdx` 大小寫應為 `BusRdX`。

**所以呢？** 看清 T2–T5 中 `BusRd`、`BusUpgr`、`BusRdX` 如何推動快取行在 I/E/S/M 間流轉後，下一篇 [附錄 C：圖解 MESI 狀態轉換](C-mesi-state-transitions.md) 將把四種初始狀態的所有本地／匯流排轉換一次攤開圖解。
