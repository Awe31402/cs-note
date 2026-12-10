# 附錄 D：高速緩存與記憶體屏障（卷2 p.321–331）

讀完 [卷1 2.5 記憶體屏障](../../vol1/ch02/2.5-memory-barriers.md) 與 [卷2 1.2 記憶體屏障](../ch01/1.2-memory-barriers.md) 之後，許多工程師心裡仍有兩個解不開的疙瘩：**第一，CPU 已經有 MESI 快取一致性協定保證多核看到的資料一致了，為什麼還會需要 `smp_wmb()` 和 `smp_rmb()`？第二，ARM64 的 `DMB`、`DSB`、`ISB` 三條指令到底各自卡在處理器的哪一層硬體？** ARMv8 官方手冊並不解釋「為何要發明讀寫屏障」，本附錄從計算機微架構直切根源：**MESI 為了消滅 CPU Stall 而引入的「儲存緩衝區（Store Buffer）」與「無效佇列（Invalidate Queue）」，正是催生寫屏障與讀屏障的真正推手。**

---

## 1. 基本概念

### 1.1 兩大硬體加速緩衝區與其副作用

| 硬體單元 | 所在位置 | 發明目的（解決什麼痛點） | 帶來的多核亂序副作用 | 對應解法（屏障） |
| --- | --- | --- | --- | --- |
| **儲存緩衝區（Store Buffer）** | CPU 核心與 L1 快取之間 | 避免 `BusRdX` 等待他核應答時造成 **CPU Stall**；先寫入緩衝區繼續跑下條指令（本地讀透過 **Store Forwarding** 加速） | 緩衝區中無本地資料相依的兩個變數（`a=1; b=1;`），已命中 `E` 態的 `b=1` 會**搶先寫入 L1**，讓他核看到 `b==1` 卻還讀到舊 `a==0`！ | **寫記憶體屏障 `smp_wmb()`**（標記既有條目、禁止後續寫超車） |
| **無效佇列（Invalidate Queue）** | L1 快取與匯流排之間 | Store Buffer 空間有限；若偵聽端等作廢完成才回 ACK，會讓寫入端很快塞滿 Store Buffer。故收到無效請求時**先塞佇列、立刻回 ACK**，稍後再慢慢作廢 | 寫入端以為他核已作廢而繼續寫 `b=1`；讀取端看到 `b==1` 後去讀 `a`，但**佇列裡作廢 `a` 的任務還沒執行完**，仍從 L1 讀到過期的 `a==0`！ | **讀記憶體屏障 `smp_rmb()`**（標記佇列既有條目、清空後才准後續讀） |

### 1.2 Linux 核心與架構無關的 6 個記憶體屏障 API（卷2 表 D.1，p.329–330）

| Linux API | 適用範圍與語義 | ARM64 底層實作 |
| --- | --- | --- |
| **`rmb()`** | 通用／單核＋裝置 IO 讀記憶體屏障（強同步） | `asm volatile("dsb ld" : : : "memory")` |
| **`wmb()`** | 通用／單核＋裝置 IO 寫記憶體屏障（強同步） | `asm volatile("dsb st" : : : "memory")` |
| **`mb()`** | 通用／單核＋裝置 IO 讀寫記憶體屏障（強同步） | `asm volatile("dsb sy" : : : "memory")` |
| **`smp_rmb()`** | SMP 多核間讀記憶體屏障（作用於 Invalidate Queue） | `dmb(ishld)`（Inner Shareable Load） |
| **`smp_wmb()`** | SMP 多核間寫記憶體屏障（作用於 Store Buffer） | `dmb(ishst)`（Inner Shareable Store） |
| **`smp_mb()`** | SMP 多核間讀寫記憶體屏障（同時作用於 SB＋IQ） | `dmb(ish)`（Inner Shareable Full） |

### 1.3 ARM64 三大屏障的微架構作用域（D.4）

| 指令 | 作用的處理器微架構層級 | 約束行為 |
| --- | --- | --- |
| **`DMB`**（Data Memory Barrier） | **儲存系統層**：LSU（載入儲存單元）、Store Buffer、Invalidate Queue | 僅約束 DMB 前後**記憶體訪問指令**給其他觀察者看到的順序，不阻塞無關的 ALU 運算 |
| **`DSB`**（Data Synchronization Barrier） | **執行系統層**：指令發射、ALU、AGU、MUL、FPU ＋ 分支預測／TLB 維護 | DSB 前的訪存與系統維護操作全部徹底完成前，**後面任何指令都不能執行** |
| **`ISB`**（Instruction Synchronization Barrier） | **前端全流水線**：指令預取（Fetch）、譯碼（Decode）、執行 | **刷新整條流水線與預取緩衝區**，強制重新從快取或記憶體取指 |

---

## 2. 框架與檔案地圖

![快取微架構與記憶體屏障根源：Store Buffer、Invalidate Queue 與 ARM64 DMB/DSB/ISB](figs/D-storebuf-invq-and-barriers.png)

上半圖揭示為什麼在多核程式中**記憶體屏障必須成對使用（Pairing）**：`smp_wmb()` 管住 CPU0 的 Store Buffer，`smp_rmb()` 管住 CPU1 的 Invalidate Queue，少任何一邊都仍會讓 `assert(a == 1)` 失敗。下半圖則以同心圓層次呈現 `DMB ⊂ DSB ⊂ ISB` 在處理器微架構中的作用範圍。

### 2.1 相關對照章節地圖

| 章節／附錄 | 關聯定位 |
| --- | --- |
| [卷1 2.5 記憶體屏障](../../vol1/ch02/2.5-memory-barriers.md) | ARM64 4 種共享域與表 2.10 `DMB`/`DSB` 參數速查 |
| [卷2 1.2 記憶體屏障](../ch01/1.2-memory-barriers.md) | Linux 核心高層記憶體屏障規則與 Release-Acquire 語義 |
| [卷2 附錄 C](C-mesi-state-transitions.md) | 本篇所有 `BusRd` / `BusRdX` / `BusUpgr` 訊號的 MESI 轉換依據 |
| 卷2 附錄 D（p.321–331） | 本篇：Store Buffer 案例 1、Invalidate Queue 案例 2、表 D.1 與 DMB/DSB/ISB 微架構解剖 |

---

## 3. 總流程（從 MESI 停滯到雙邊屏障修復的因果演進樹）

```
問題起點：純 MESI 寫入（I 態發 BusRdX）須等待全系統他核回傳無效應答 → CPU Stall（卷2 p.321–322）
 │
 ├── 優化 1：在 CPU 與 L1 間加入 Store Buffer（D.1，卷2 p.322–326）
 │    ├── 副作用（案例 1）：CPU0(a:I, b:E) 執行 a=1; b=1;
 │    │    ├── T1：a=1 寫入 Store Buffer 並發 BusRdX，被阻塞等應答
 │    │    ├── T3：b=1 因命中 E 態且本地無資料相依，繞過 a 直接寫入 L1 變 M！
 │    │    └── T5–T6：CPU1 讀到 b=1 跳出迴圈，讀本地 a(E) 舊值 0 → assert 失敗！
 │    └── 修復：CPU0 在 a=1 與 b=1 間插 smp_wmb()                       ★ 標記 Store Buffer
 │         └── T3 打標記 → T4 b=1 只能排隊進 SB → T8 a 落盤 M → T9 b 才寫 L1 → T12 斷言成功
 │
 ├── 優化 2：為防 Store Buffer 爆滿，在接收端加入 Invalidate Queue（D.2，卷2 p.326–329）
 │    ├── 副作用（案例 2）：CPU0(a:S, b:E) 與 CPU1(a:S, b:I)，即使 CPU0 已有 smp_wmb()！
 │    │    ├── T3：CPU1 收到 BusUpgr(a) → 塞進 Invalidate Queue 並立刻回 ACK！
 │    │    ├── T4–T5：CPU0 收到 ACK 把 a=1 與 b=1 依序落盤 L1（smp_wmb 盡責了！）
 │    │    └── T7–T8：CPU1 拿到 b=1 跳出迴圈，但無效佇列還沒把 a 作廢 → 讀到舊 a=0 失敗！
 │    └── 修復：CPU1 在 while(b==0) 與 assert(a==1) 間補 smp_rmb()      ★ 清空 Invalidate Queue
 │         └── T8 標記並排空無效佇列（a 變 I）→ T9 讀 a 發 BusRd 取回最新 a=1 → 斷言成功！
 │
 └── 歸納為 ARM64 三層硬體屏障（D.3–D.4，卷2 p.329–331）
      ├── DMB：管 LSU + Store Buffer + Invalidate Queue（多核訪存順序）
      ├── DSB：管執行引擎 ALU/AGU/MUL/FPU + TLB/快取維護（阻擋一切後續指令）
      └── ISB：管取指 Fetch / 譯碼 Decode（刷新流水線重取指令）
```

---

## 4. 詳細分析

### 4.1 案例 1：Store Buffer 亂序與 `smp_wmb()` 標記沖刷（D.1）

> 原文摘錄：「上述断言失败的主要原因是CPU0在对数据a执行写入操作时，直接把最新数据写入了本地存储缓冲区，在等待其他CPU的完成失效操作的应答信号之前，继续执行了b=1的操作……在func0()函数中插入一个写内存屏障语句（例如smp_wmb()），它会为当前存储缓冲区中所有的数据都做一个标记，然后冲刷存储缓冲区」（卷2 p.324）

```c
// 卷2 p.322–324：案例 1（初始 a=0, b=0；CPU1 快取 a 為 E，CPU0 快取 b 為 E）
void func0(void)                    // 執行於 CPU0
{
    a = 1;                          // a 在 CPU0 為 I：寫進 Store Buffer 並發 BusRdX 等應答
    smp_wmb();                      // ★ 寫屏障：替 SB 既有條目（a=1）打標記，禁後續寫超車
    b = 1;                          // 即使 b 在 CPU0 為 E，因 SB 尚有標記項，只能乖乖進 SB 排隊
}

void func1(void)                    // 執行於 CPU1
{
    while (b == 0)
        continue;                   // 發 BusRd 讀取 b：T6 讀到舊 b=0 續等；T10 才讀到新 b=1
    assert(a == 1);                 // T11 時 CPU1 的 a 已被 T7 作廢為 I → 發 BusRd 取回 a=1 成功
}
```

如果沒有 `smp_wmb()`，在單核視角下 `a` 與 `b` 毫無資料相依，Store Buffer 會放行命中 `E` 態的 `b=1` 直接寫入 L1，導致 T4–T6 時 CPU1 提前看到 `b==1` 並讀到本地還沒收到 `BusRdX` 的舊 `a=0`；加上 `smp_wmb()` 後，T3 打標記、T4 迫使 `b=1` 留在緩衝區不准提早寫入快取，直到 T7–T8 `a=1` 完成作廢與落盤，T9 才輪到 `b=1` 寫入並發 `BusUpgr`，徹底消滅寫端超車。

### 4.2 案例 2：Invalidate Queue 延遲作廢與 `smp_rmb()` 補齊（D.2）

> 原文摘錄：「CPU可以把这些无效操作缓存起来，先给请求者回复一个应答信号，然后再慢慢做无效操作……读内存屏障指令可以让无效队列里所有的无效操作都执行完成才执行该读屏障指令后面的读操作。」（卷2 p.326、328）

```c
// 卷2 p.327–329：案例 2（初始 a=0, b=0；a 在 CPU0/CPU1 皆為 S，b 在 CPU0 為 E）
void func0(void)                    // 執行於 CPU0
{
    a = 1;                          // a 為 S：進 SB 並發 BusUpgr；T3 CPU1 塞進 IQ 立刻回 ACK
    smp_wmb();                      // T4 收到 ACK 便將 a=1 落盤 M，寫屏障完全符合規格！
    b = 1;                          // T5 SB 已空，b=1 直接寫入 L1 變 M
}

void func1(void)                    // 執行於 CPU1
{
    while (b == 0)
        continue;                   // T7 拿到最新 b=1 跳出迴圈
    smp_rmb();                      // ★ 讀屏障：替 Invalidate Queue 打標記，強制把 a 作廢（S→I）
    assert(a == 1);                 // T9 讀 a 因已變 I 而發 BusRd，自 CPU0(M) 拿回最新 a=1！
}
```

這個案例極具啟發性：**單獨在寫端加 `smp_wmb()` 是不夠的！** 因為 CPU1 的 Invalidate Queue 為了讓 CPU0 不停滯，先開了一張「我已收到作廢請求」的空頭支票（ACK），真正把快取行改為 `I` 的動作還在佇列裡排隊；只有 CPU1 在讀到條件 `b==1` 之後補上一條 `smp_rmb()` 兌現支票、把無效佇列排空，才能保證接下來的 `assert(a == 1)` 絕不會讀到過期殘影。

### 4.3 觀察者視角與 ARM64 `DMB` / `DSB` / `ISB` 差異（D.4）

> 原文摘錄：「DMB指令作用于处理器的存储系统，包括LSU（Load Store Unit，加载存储单元）、存储缓冲区以及无效队列……DSB指令作用于处理器的执行系统，包括指令发射、地址生成、算术逻辑单元……ISB指令从处理器的指令预取单元开始，它会刷新流水线（flush pipeline）和预取缓冲区」（卷2 p.330–331）

在多核世界裡，每個 CPU 核心都是一個獨立的**觀察者（Observer）**。對本地 CPU0 而言，無相依性的 `a=1; b=1;` 誰先落盤都不影響本地語義，但對其他觀察者 CPU1 卻會致命。工程上選擇三條 ARM64 屏障的準則非常清晰：
- **多核共享記憶體順序**（如無鎖佇列、旗標發布）→ 用最輕量的 **`DMB`**（即 `smp_rmb()` / `smp_wmb()` / `smp_mb()`），僅規範 LSU、Store Buffer 與 Invalidate Queue。
- **必須等訪存或快取／TLB 維護徹底落地才能跑下一條指令**（如啟動 DMA、`tlbi` 之後、切頁表）→ 用 **`DSB`**（即 `rmb()` / `wmb()` / `mb()`）。
- **改寫系統暫存器或指令流本身，需要清空前端預取流水線**（如開關 MMU、切 `VBAR_EL1`、動態改指令）→ 用 **`ISB`**。

---

## 5. 名詞表

| 術語 | 說明 |
| --- | --- |
| **CPU Stall（CPU 停滯）** | 純 MESI 下等待其他核心回傳快取無效應答期間，處理器被迫空轉停等的性能損失 |
| **Store Buffer（儲存緩衝區）** | 位於 CPU 與 L1 快取之間的寫緩衝；搭配 **Store Forwarding** 加速本地讀寫，是寫亂序的根源 |
| **Store Forwarding（儲存轉發）** | CPU 執行 load 時若 Store Buffer 已有最新副本，直接從緩衝區轉發讀取，避免讀到 L1 舊值 |
| **Invalidate Queue（無效佇列）** | 位於 L1 與匯流排之間，暫存外部作廢請求並提前回覆 ACK，是讀到過期快取的根源 |
| **LSU / ALU / AGU** | 載入儲存單元（`DMB` 作用域）／算術邏輯單元、位址生成單元（`DSB` 作用域） |
| **Barrier Pairing（屏障配對）** | 寫端用 `smp_wmb()` 沖刷 Store Buffer、讀端用 `smp_rmb()` 排空 Invalidate Queue，雙邊配合方能保序 |

---

## 6. 重點整理

1. **MESI 只保證「最終一致」，不保證「多核訪存順序」**：為了避免純 MESI 等待應答引發 CPU Stall，硬體加上了 Store Buffer 與 Invalidate Queue，這兩項加速優化直接破壞了跨核記憶體順序。
2. **記住兩個一對一對應**：俗話說「**寫屏障催發貨（Store Buffer），讀屏障清收件（Invalidate Queue），兩頭對上才不亂序**」——`smp_wmb()` 鎖定寫端緩衝區標記沖刷，`smp_rmb()` 排空讀端無效佇列，必須成對使用。
3. **單獨一邊加屏障擋不住雙邊優化**：案例 2 證明就算寫端老實加了 `smp_wmb()`，只要讀端 Invalidate Queue 提前回 ACK 而尚未真正把快取行置 `I`，讀端照樣讀到舊值。
4. **`DMB` / `DSB` / `ISB` 是三層同心圓**：`DMB` 管儲存子系統（LSU + SB + IQ）最輕量；`DSB` 管整個執行單元並等待 TLB／快取維護徹底完成；`ISB` 連前端取指／譯碼整條流水線一併刷新。

> **原書勘誤筆記**：卷2 p.324、327、329 程式碼塊誤印原始 HTML 標籤 `<strong>`；p.326 將 `BusUpgr` 誤拼為 `BusUgr`，p.327–328 誤拼為 `BusUprg`；p.329 D.3 正文多處排版錯漏（「成才执行」→「完成才执行」、「合作用于」→「会作用于」、「3内存屏障指令」漏「条」、「4种中共享」→「4种共享」、「够能支持」→「都能够支持」），表 D.1 的 `rmb()`/`wmb()`/`mb()` 內聯彙編漏印引號（印作 `asm volatile("dsb ld : : : memory")`，實應為 `asm volatile("dsb ld" : : : "memory")`）；p.330 D.4 正文將「D.1 节的案例 1」誤引為「D.2 节的案例 1」。

**所以呢？** 至此，卷 2 第 6 章與附錄 A–D 的硬體微架構拼圖已全部補齊！回頭重看 [卷2 1.2 記憶體屏障](../ch01/1.2-memory-barriers.md)、[1.5 排隊自旋鎖](../ch01/1.5-qspinlock.md) 與 [1.10 RCU](../ch01/1.10-rcu.md) 裡的每一個 `smp_wmb()`／`smp_rmb()`／`smp_load_acquire()`，腦中都能立刻浮現 Store Buffer 與 Invalidate Queue 的即時運作畫面。
