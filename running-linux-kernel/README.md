# 奔跑吧 Linux 內核（第 2 版）讀書筆記

《*奔跑吧Linux内核（第2版）*》（笨叔，人民郵電出版社，2021，基於 **Linux 5.0** 核心、**ARM64** 為主並涵蓋 **x86_64** 宕機實戰）雙卷完整繁體中文隨讀筆記：
- **卷 1：基礎架構**（`running-kernel-1.pdf`，945 頁，第 1–9 章，共 **48 節／50 篇**，其中 `5.3` 與 `5.7` 因篇幅龐大各拆為上／下兩篇）
- **卷 2：調試與案例分析**（`running-kernel-2.pdf`，331 頁，第 1–6 章＋附錄 A–D，共 **50 節／50 篇**）

**全案規劃 98 節（實際成文 100 篇），以一小節一篇為原則**，涵蓋處理器與 ARM64 架構、ARM64 核心啟動與頁表、記憶體管理（夥伴系統／Slab／vmalloc／缺頁／RMAP／回收／規整／KSM／調優）、進程管理與排程（fork／CFS／PELT／SMP 負載均衡／EAS 綠色節能排程）、併發與同步（原子／屏障／MCS／qspinlock／Mutex／RWSEM／RCU）、中斷與 Workqueue、核心除錯與效能分析（QEMU／ftrace／KASAN／lockdep／perf／eBPF）、x86_64 與 ARM64 Kdump/Crash 宕機實戰，以及 Meltdown／Spectre 安全漏洞剖析。

> 目前進度：**98 / 98 節（100 / 100 篇，雙卷 100% 全部完工！）**——卷 1 全卷 9 章（50 篇）＋ 卷 2 全卷 6 章與附錄 A–D（50 篇）均已通過全庫連結、PNG 視覺檢核與 PDF 引文頁次驗證。
>
> **寫作策略提醒**：卷 1 第 3–5 章與 `../linux-mm`（Linux 6.x / x86-64）主題重疊，本專案改採「**Linux 5.0 + ARM64 差異視角**」撰寫並交叉連結 `../linux-mm`；推進順序優先處理非重疊章節（ARM64、進程排程、卷 2 全卷）。

---

## 怎麼讀

每篇筆記獨立成篇，參照 `../linux-mm` 風格融合「系統架構＋呼叫鏈追蹤」與「原書原文 PDF 頁次考據」雙重視角：

| 你想做什麼 | 從哪裡開始 |
| --- | --- |
| 搞懂 ARMv8 暫存器、A64 指令、呼叫規範與異常模型 | [卷1 1.2 ARM64 架構](notes/vol1/ch01/1.2-arm64-architecture.md) → [1.3 ARMv8 暫存器](notes/vol1/ch01/1.3-armv8-registers.md) → [1.7 ARM64 異常處理](notes/vol1/ch01/1.7-arm64-exception-handling.md) |
| 追通 ARM64 頁表、Cache、TLB 與 `head.S` 開機彙編 | [卷1 2.1 ARM64 記憶體管理](notes/vol1/ch02/2.1-arm64-memory-management.md) → [2.6 Linux 核心彙編程式碼分析](notes/vol1/ch02/2.6-linux-kernel-assembly.md) |
| 掌握 Linux 5.0 記憶體配置、缺頁、RMAP 與回收規整 | [卷1 4.1 頁面分配之快速路徑](notes/vol1/ch04/4.1-page-alloc-fastpath.md) → [4.7 缺頁異常處理](notes/vol1/ch04/4.7-page-fault-handling.md) → [5.2 RMAP](notes/vol1/ch05/5.2-rmap.md) → [5.3a 頁面回收（上）](notes/vol1/ch05/5.3a-page-reclaim-lru-kswapd.md) → [5.3b 頁面回收（下）](notes/vol1/ch05/5.3b-page-reclaim-shrink.md) |
| 看懂行程建立、CFS、PELT 負載計算與 EAS 節能排程 | [卷1 7.3 程式碼分析：進程的建立和終止](notes/vol1/ch07/7.3-process-creation-termination-code.md) → [8.1 CFS](notes/vol1/ch08/8.1-cfs.md) → [8.4 綠色節能調度器](notes/vol1/ch08/8.4-eas-scheduler.md) |
| 徹底拆解原子操作、記憶體屏障、MCS / qspinlock 與 RCU | [卷2 1.1 原子操作](notes/vol2/ch01/1.1-atomic-operations.md) → [1.4 MCS 鎖](notes/vol2/ch01/1.4-mcs-lock.md) → [1.5 排隊自旋鎖](notes/vol2/ch01/1.5-qspinlock.md) → [1.10 RCU](notes/vol2/ch01/1.10-rcu.md) |
| 搞懂 GIC、IRQ 映射、ARM64 中斷上下半部與 Workqueue | [卷2 2.1 中斷控制器](notes/vol2/ch02/2.1-interrupt-controller.md) → [2.4 ARM64 底層中斷處理](notes/vol2/ch02/2.4-arm64-lowlevel-irq.md) → [2.7 工作佇列](notes/vol2/ch02/2.7-workqueue.md) |
| 上手核心除錯與效能分析工具箱（ftrace / perf / eBPF） | [卷2 3.2 ftrace](notes/vol2/ch03/3.2-ftrace.md) → [3.3 記憶體檢測](notes/vol2/ch03/3.3-memory-detection.md) → [3.6 使用 perf 優化效能](notes/vol2/ch03/3.6-perf-optimization.md) → [3.8 eBPF 和 BCC](notes/vol2/ch03/3.8-ebpf-and-bcc.md) |
| 練功 Kdump + Crash 解決 x86_64 與 ARM64 實戰宕機 | [卷2 4.4 crash 命令](notes/vol2/ch04/4.4-crash-commands.md) → [4.11 複雜宕機案例](notes/vol2/ch04/4.11-case6-complex-crash.md) → [5.5 ARM64 複雜宕機案例](notes/vol2/ch05/5.5-arm64-case4-complex-crash.md) |
| 搞懂 Meltdown／Spectre 漏洞原理與核心緩解 | [卷2 6.2 CPU 熔斷漏洞分析](notes/vol2/ch06/6.2-meltdown-analysis.md) → [6.3 CPU「幽靈」漏洞](notes/vol2/ch06/6.3-spectre-analysis.md) |
| 補齊 MESI 狀態轉換、獨占存取與 Cache/屏障圖解 | [附錄 B 獨占訪問指令](notes/vol2/appendix/B-arm64-exclusive-access.md) → [附錄 C 圖解 MESI](notes/vol2/appendix/C-mesi-state-transitions.md) → [附錄 D 高速緩存與記憶體屏障](notes/vol2/appendix/D-cache-and-memory-barrier.md) |

---

## 筆記長什麼樣

每篇固定採以下結構（完整規範見 [`notes/BRIEF.md`](notes/BRIEF.md)）：

| 區塊 | 內容 |
| --- | --- |
| **開頭（為什麼）** | 1~3 句回答「沒有這個機制／工具會怎樣」，不放 code |
| **1. 基本概念** | 名詞與核心觀念先講清楚，同類 API / 暫存器 / flags / 指令 ≥ 4 個用表格 |
| **2. 框架與檔案地圖** | 自繪等比例 SVG 佈局圖或 PlantUML 架構圖（皆轉 `.png` 嵌入並開圖檢查）＋分層說明＋檔案地圖 |
| **3. 總流程** | 縮排呼叫樹或排查決策樹（含行尾註解、編號與重點關注標記）＋自繪 `.png` 流程／時序圖 |
| **4. 詳細分析** | 小節標題即函式名／結構名／案例步驟；每節附**原書關鍵原文 1~3 句＋PDF 頁次**、帶行上繁中註解與 `檔案:行號` 的程式碼或除錯輸出，以及一段中文總結 |
| **5. 名詞表** | 本節核心術語對照表 |
| **6. 重點整理** | 3~6 條一句話總結（附俗話釘住概念、呼應章首高頻面試考點）＋「所以呢」銜接後續章節 |

---

# 目錄

> 狀態標記：`[x]` 已完成並附連結；`[ ]` 待撰寫。頁碼皆為對應 PDF 檔案之 **PDF 頁次**。

## 卷 1：基礎架構（`running-kernel-1.pdf`，945 頁，48 節／50 篇）

### 第 1 章：處理器架構（卷1 p.22–120）
- [x] [1.1 處理器架構介紹](notes/vol1/ch01/1.1-processor-architecture-intro.md)（卷1 p.26–74）
- [x] [1.2 ARM64 架構](notes/vol1/ch01/1.2-arm64-architecture.md)（卷1 p.74–78）
- [x] [1.3 ARMv8 暫存器](notes/vol1/ch01/1.3-armv8-registers.md)（卷1 p.78–85）
- [x] [1.4 A64 指令集](notes/vol1/ch01/1.4-a64-instruction-set.md)（卷1 p.85–108）
- [x] [1.5 GCC 內聯彙編](notes/vol1/ch01/1.5-gcc-inline-assembly.md)（卷1 p.108–112）
- [x] [1.6 函數呼叫標準和棧佈局](notes/vol1/ch01/1.6-pcs-and-stack-layout.md)（卷1 p.112–115）
- [x] [1.7 ARM64 異常處理](notes/vol1/ch01/1.7-arm64-exception-handling.md)（卷1 p.115–120）

### 第 2 章：ARM64 在 Linux 核心中的實現（卷1 p.121–214）
- [x] [2.1 ARM64 記憶體管理](notes/vol1/ch02/2.1-arm64-memory-management.md)（卷1 p.122–155）
- [x] [2.2 高速緩存管理](notes/vol1/ch02/2.2-cache-management.md)（卷1 p.155–160）
- [x] [2.3 TLB 管理](notes/vol1/ch02/2.3-tlb-management.md)（卷1 p.160–165）
- [x] [2.4 記憶體屬性](notes/vol1/ch02/2.4-memory-attributes.md)（卷1 p.165–172）
- [x] [2.5 記憶體屏障](notes/vol1/ch02/2.5-memory-barriers.md)（卷1 p.172–175）
- [x] [2.6 Linux 核心彙編程式碼分析](notes/vol1/ch02/2.6-linux-kernel-assembly.md)（卷1 p.175–208）
- [x] [2.7 關於頁表的常見疑問](notes/vol1/ch02/2.7-page-table-faq.md)（卷1 p.208–214）

### 第 3 章：記憶體管理之預備知識（卷1 p.215–254）
- [x] [3.1 從硬體角度看記憶體管理](notes/vol1/ch03/3.1-mm-hardware-perspective.md)（卷1 p.218–223）
- [x] [3.2 從軟體角度看記憶體管理](notes/vol1/ch03/3.2-mm-software-perspective.md)（卷1 p.223–232）
- [x] [3.3 實體記憶體管理之預備知識](notes/vol1/ch03/3.3-physical-mm-preliminaries.md)（卷1 p.232–254）

### 第 4 章：實體記憶體與虛擬記憶體（卷1 p.255–426）
- [x] [4.1 頁面分配之快速路徑](notes/vol1/ch04/4.1-page-alloc-fastpath.md)（卷1 p.258–286）
- [x] [4.2 slab 分配器](notes/vol1/ch04/4.2-slab-allocator.md)（卷1 p.286–319）
- [x] [4.3 vmalloc()](notes/vol1/ch04/4.3-vmalloc.md)（卷1 p.319–324）
- [x] [4.4 虛擬記憶體管理之進程地址空間](notes/vol1/ch04/4.4-process-address-space.md)（卷1 p.324–347）
- [x] [4.5 malloc()](notes/vol1/ch04/4.5-malloc.md)（卷1 p.347–367）
- [x] [4.6 mmap](notes/vol1/ch04/4.6-mmap.md)（卷1 p.367–375）
- [x] [4.7 缺頁異常處理](notes/vol1/ch04/4.7-page-fault-handling.md)（卷1 p.375–426）

### 第 5 章：記憶體管理之進階主題（卷1 p.427–603）
- [x] [5.1 page](notes/vol1/ch05/5.1-page.md)（卷1 p.430–447）
- [x] [5.2 RMAP](notes/vol1/ch05/5.2-rmap.md)（卷1 p.447–464）
- [x] [5.3a 頁面回收（上）：LRU、第二次機會法與 kswapd](notes/vol1/ch05/5.3a-page-reclaim-lru-kswapd.md)（卷1 p.464–485，原書 5.3.1–5.3.5）
- [x] [5.3b 頁面回收（下）：`shrink_node()`、掃描比例與 Refault Distance](notes/vol1/ch05/5.3b-page-reclaim-shrink.md)（卷1 p.485–516，原書 5.3.6–5.3.12）
- [x] [5.4 匿名頁面生命週期](notes/vol1/ch05/5.4-anon-page-lifecycle.md)（卷1 p.516–521）
- [x] [5.5 頁面遷移](notes/vol1/ch05/5.5-page-migration.md)（卷1 p.521–532）
- [x] [5.6 記憶體規整](notes/vol1/ch05/5.6-memory-compaction.md)（卷1 p.532–549）
- [x] [5.7a KSM（上）：使能、兩棵紅黑樹與鏈式穩定節點](notes/vol1/ch05/5.7a-ksm-basics.md)（卷1 p.549–567，原書 5.7.1–5.7.4）
- [x] [5.7b KSM（下）：掃描對象、合併頁面與 `page->index`](notes/vol1/ch05/5.7b-ksm-merge.md)（卷1 p.567–583，原書 5.7.5–5.7.9）
- [x] [5.8 頁面分配之慢速路徑](notes/vol1/ch05/5.8-page-alloc-slowpath.md)（卷1 p.583–593）
- [x] [5.9 記憶體碎片化管理](notes/vol1/ch05/5.9-memory-fragmentation.md)（卷1 p.593–603）

### 第 6 章：記憶體管理之實戰案例分析（卷1 p.604–681）
- [x] [6.1 記憶體管理日誌資訊和調試資訊](notes/vol1/ch06/6.1-mm-logs-and-debug.md)（卷1 p.605–641）
- [x] [6.2 記憶體管理調優參數](notes/vol1/ch06/6.2-mm-tuning-parameters.md)（卷1 p.641–651）
- [x] [6.3 記憶體管理實戰案例分析](notes/vol1/ch06/6.3-mm-case-studies.md)（卷1 p.651–681）

### 第 7 章：進程管理之基本概念（卷1 p.682–741）
- [x] [7.1 關於進程的基本概念](notes/vol1/ch07/7.1-process-basics.md)（卷1 p.683–698）
- [x] [7.2 與進程建立和終止相關的作業系統原語](notes/vol1/ch07/7.2-process-primitives.md)（卷1 p.698–707）
- [x] [7.3 程式碼分析：進程的建立和終止](notes/vol1/ch07/7.3-process-creation-termination-code.md)（卷1 p.707–728）
- [x] [7.4 進程調度原語](notes/vol1/ch07/7.4-scheduling-primitives.md)（卷1 p.728–741）

### 第 8 章：進程管理之調度與負載均衡（卷1 p.742–916）
- [x] [8.1 CFS](notes/vol1/ch08/8.1-cfs.md)（卷1 p.745–799）
- [x] [8.2 負載計算](notes/vol1/ch08/8.2-load-tracking-pelt.md)（卷1 p.799–822）
- [x] [8.3 負載均衡](notes/vol1/ch08/8.3-smp-load-balancing.md)（卷1 p.822–861）
- [x] [8.4 綠色節能調度器](notes/vol1/ch08/8.4-eas-scheduler.md)（卷1 p.861–908）
- [x] [8.5 即時調度](notes/vol1/ch08/8.5-realtime-scheduling.md)（卷1 p.908–916）

### 第 9 章：進程管理之調試與案例分析（卷1 p.917–945）
- [x] [9.1 進程管理之調試](notes/vol1/ch09/9.1-process-debugging.md)（卷1 p.918–927）
- [x] [9.2 綜合案例分析——系統調度](notes/vol1/ch09/9.2-system-scheduling-case.md)（卷1 p.927–931）
- [x] [9.3 進程管理（原書 9.3.1 起討論進程的本質）](notes/vol1/ch09/9.3-essence-of-process.md)（卷1 p.931–945）

---

## 卷 2：調試與案例分析（`running-kernel-2.pdf`，331 頁，50 篇）

### 第 1 章：併發與同步（卷2 p.19–92）
- [x] [1.1 原子操作](notes/vol2/ch01/1.1-atomic-operations.md)（卷2 p.21–29）
- [x] [1.2 記憶體屏障](notes/vol2/ch01/1.2-memory-barriers.md)（卷2 p.29–32）
- [x] [1.3 經典自旋鎖](notes/vol2/ch01/1.3-classic-spinlock.md)（卷2 p.32–37）
- [x] [1.4 MCS 鎖](notes/vol2/ch01/1.4-mcs-lock.md)（卷2 p.37–43）
- [x] [1.5 排隊自旋鎖](notes/vol2/ch01/1.5-qspinlock.md)（卷2 p.43–54）
- [x] [1.6 信號量](notes/vol2/ch01/1.6-semaphore.md)（卷2 p.54–57）
- [x] [1.7 互斥鎖](notes/vol2/ch01/1.7-mutex.md)（卷2 p.57–66）
- [x] [1.8 讀寫鎖](notes/vol2/ch01/1.8-rwlock.md)（卷2 p.66–67）
- [x] [1.9 讀寫信號量](notes/vol2/ch01/1.9-rwsem.md)（卷2 p.67–78）
- [x] [1.10 RCU](notes/vol2/ch01/1.10-rcu.md)（卷2 p.78–81）
- [x] [1.11 案例分析：記憶體管理中的鎖](notes/vol2/ch01/1.11-case-mm-locks.md)（卷2 p.81–92）

### 第 2 章：中斷管理（卷2 p.93–145）
- [x] [2.1 中斷控制器](notes/vol2/ch02/2.1-interrupt-controller.md)（卷2 p.93–97）
- [x] [2.2 硬體中斷號和 Linux 中斷號的映射](notes/vol2/ch02/2.2-irq-domain-mapping.md)（卷2 p.97–103）
- [x] [2.3 註冊中斷](notes/vol2/ch02/2.3-request-irq.md)（卷2 p.103–107）
- [x] [2.4 ARM64 底層中斷處理](notes/vol2/ch02/2.4-arm64-lowlevel-irq.md)（卷2 p.107–113）
- [x] [2.5 ARM64 高層中斷處理](notes/vol2/ch02/2.5-arm64-highlevel-irq.md)（卷2 p.113–120）
- [x] [2.6 軟中斷和 tasklet](notes/vol2/ch02/2.6-softirq-and-tasklet.md)（卷2 p.120–127）
- [x] [2.7 工作佇列](notes/vol2/ch02/2.7-workqueue.md)（卷2 p.127–145）

### 第 3 章：核心調試與效能優化（卷2 p.146–205）
- [x] [3.1 打造 ARM64 實驗平台](notes/vol2/ch03/3.1-arm64-lab-setup.md)（卷2 p.146–162）
- [x] [3.2 ftrace](notes/vol2/ch03/3.2-ftrace.md)（卷2 p.162–175）
- [x] [3.3 記憶體檢測](notes/vol2/ch03/3.3-memory-detection.md)（卷2 p.175–181）
- [x] [3.4 死鎖檢測](notes/vol2/ch03/3.4-deadlock-detection.md)（卷2 p.181–186）
- [x] [3.5 核心調試方法](notes/vol2/ch03/3.5-kernel-debug-methods.md)（卷2 p.186–192）
- [x] [3.6 使用 perf 優化效能](notes/vol2/ch03/3.6-perf-optimization.md)（卷2 p.192–197）
- [x] [3.7 SystemTap](notes/vol2/ch03/3.7-systemtap.md)（卷2 p.197–199）
- [x] [3.8 eBPF 和 BCC](notes/vol2/ch03/3.8-ebpf-and-bcc.md)（卷2 p.199–205）

### 第 4 章：基於 x86_64 解決宕機難題（卷2 p.206–254）
- [x] [4.1 Kdump 和 Crash 工具](notes/vol2/ch04/4.1-kdump-and-crash.md)（卷2 p.206–207）
- [x] [4.2 x86_64 架構基礎知識](notes/vol2/ch04/4.2-x86-64-basics.md)（卷2 p.207–210）
- [x] [4.3 在 CentOS 7.6 中安裝和配置 Kdump 和 Crash](notes/vol2/ch04/4.3-centos-kdump-setup.md)（卷2 p.210–212）
- [x] [4.4 crash 命令](notes/vol2/ch04/4.4-crash-commands.md)（卷2 p.212–220）
- [x] [4.5 案例 1：一個簡單的宕機案例](notes/vol2/ch04/4.5-case1-simple-crash.md)（卷2 p.220–224）
- [x] [4.6 案例 2：訪問被刪除的鏈表](notes/vol2/ch04/4.6-case2-deleted-list.md)（卷2 p.224–227）
- [x] [4.7 案例 3：一個真實的驅動崩潰案例](notes/vol2/ch04/4.7-case3-real-driver-crash.md)（卷2 p.227–230）
- [x] [4.8 死鎖檢查機制](notes/vol2/ch04/4.8-deadlock-check-mechanism.md)（卷2 p.230–232）
- [x] [4.9 案例 4：一個簡單的死鎖案例](notes/vol2/ch04/4.9-case4-simple-deadlock.md)（卷2 p.232–234）
- [x] [4.10 案例 5：分析和推導參數的值](notes/vol2/ch04/4.10-case5-deduce-args.md)（卷2 p.234–240）
- [x] [4.11 案例 6：一個複雜的宕機案例](notes/vol2/ch04/4.11-case6-complex-crash.md)（卷2 p.240–251）
- [x] [4.12 關於 Crash 工具的調試技巧彙總](notes/vol2/ch04/4.12-crash-tips-summary.md)（卷2 p.251–254）

### 第 5 章：基於 ARM64 解決宕機難題（卷2 p.255–269）
- [x] [5.1 搭建 Kdump 實驗環境](notes/vol2/ch05/5.1-arm64-kdump-setup.md)（卷2 p.255–257）
- [x] [5.2 案例 1：一個簡單的宕機案例](notes/vol2/ch05/5.2-arm64-case1-simple-crash.md)（卷2 p.257–258）
- [x] [5.3 案例 2：恢復函數呼叫棧](notes/vol2/ch05/5.3-arm64-case2-recover-stack.md)（卷2 p.258–259）
- [x] [5.4 案例 3：分析和推導參數的值](notes/vol2/ch05/5.4-arm64-case3-deduce-args.md)（卷2 p.259–262）
- [x] [5.5 案例 4：一個複雜的宕機案例](notes/vol2/ch05/5.5-arm64-case4-complex-crash.md)（卷2 p.262–269）

### 第 6 章：安全漏洞分析（卷2 p.270–290）
- [x] [6.1 側信道攻擊](notes/vol2/ch06/6.1-side-channel-attacks.md)（卷2 p.270–272）
- [x] [6.2 CPU 熔斷漏洞分析](notes/vol2/ch06/6.2-meltdown-analysis.md)（卷2 p.272–283）
- [x] [6.3 CPU「幽靈」漏洞](notes/vol2/ch06/6.3-spectre-analysis.md)（卷2 p.283–290）

### 附錄（卷2 p.291–331）
- [x] [附錄 A：使用 DS-5 調試 ARM64 Linux 核心](notes/vol2/appendix/A-ds5-debug-arm64.md)（卷2 p.291–306）
- [x] [附錄 B：ARM64 中的獨占訪問指令](notes/vol2/appendix/B-arm64-exclusive-access.md)（卷2 p.307–312）
- [x] [附錄 C：圖解 MESI 狀態轉換](notes/vol2/appendix/C-mesi-state-transitions.md)（卷2 p.313–320）
- [x] [附錄 D：高速緩存與記憶體屏障](notes/vol2/appendix/D-cache-and-memory-barrier.md)（卷2 p.321–331）

---

## 讀這兩本書會撞到的坑（PDF 電子版注意事項）

- **兩本 PDF 皆無印刷頁碼**：`running-kernel-1.pdf` 與 `running-kernel-2.pdf` 皆由 EPUB 電子書轉出，頁面無印刷頁眉頁腳；本專案所有頁碼一律標註 **PDF 頁次**（`卷1 p.XX` / `卷2 p.XX`）。
- **核心版本鎖定 Linux 5.0**：相較於 `../linux-mm`（Linux 6.x，`struct folio`、Maple Tree），本書核心版本為 **Linux 5.0**（以 `struct page`、紅黑樹 VMA、舊版 SLAB/SLUB 並存為主），且架構以 **ARM64（ARMv8-A）** 為核心主軸；閱讀記憶體章節時可與 `../linux-mm` 對照理解 5.0 → 6.x 的演進。
- **卷 1 PDF 標題抽取排版拆行**：`running-kernel-1.pdf` 以 `pdftotext` 抽取時，部分二級節號（如 `1.2`、`2.1`、`4.2`）會獨立換行並與節標題前後倒置；對照原文時請留意前後 2~3 行上下文。
- **雙卷內容交叉參照**：卷 1 第 1–2 章的 MESI 與記憶體屏障、卷 2 第 1 章的原子操作與鎖機制，分別在卷 2 附錄 B／C／D 有更完整的硬體時序圖解，建議搭配閱讀。
- **已核實的原書勘誤與排版錯漏（持續累計）**：
  - **卷 1 Ch1（1.1–1.7）**：p.30「微指令」誤拼為 `macro-ops`（應為 `micro-ops`）；p.57–58 MESI 表 1.4 部分欄位簡寫與對應關係有排版混淆；p.63 `__attribute__` 語法漏括號；p.70 誤拼 `Non-Unirform`、p.73 誤拼 `DynmaIQ`、p.76/78 誤拼 `_Elx`、p.81 誤拼 `CurrenEL`；p.80/83 `DAIF.D` 遮罩說明方向前後反置，p.84 `CurrentEL` 位元欄位說明與圖示位元範圍有落差；p.86 將 32 位元暫存器 `Wd` 誤述為 64 位元；p.91 表 1.10 出現 2 運算元筆誤；p.92 助記符後多印逗號；p.94 條件式印作 `n!=V`（應為 `N!=V`）；p.97 印作 `$offset`、p.103 誤拼 `lable`、p.105 `SBC` 公式進位號正負有誤；p.108 `Msr SPsel` 註解與 p.109 未閉合引號／誤拼 `PSTAT`；p.111 `&` earlyclobber 說明簡略易誤解；p.113 `X8` 用途描述（間接結果位置暫存器）不完整；p.114–115 棧底／棧頂方向措辭前後略有混用。
  - **卷 1 Ch2（2.1–2.7）**：p.130 表 2.1 `SH[1:0]` 重複印了兩個 `00`（第二項應為 `01：保留`）；p.134–135 正文將 `PUD_SHIFT`／`PMD_SHIFT` 筆誤為 `PUDIR_SHIFT`／`PMDIR_SHIFT`；p.135/188/192/202 多處標頭檔路徑誤印為 `arm/arm64/...`（應為 `arch/arm64/...`）；p.148 註解誤拼 `start_kenrel()`；p.164 正文將 `__flush_tlb_range()` 寫成單底線 `_flush_tlb_range()`；p.171 正文述「Linux 只定義 5 種」而同頁程式碼實際定義索引 0–5 共 6 種（含 `MT_DEVICE_GRE`）；p.185 誤印 `_primary_switch`、p.205 錯字「流水钱」、p.207 路徑 `<init/init.c>` 實為 `init/init_task.c`。
  - **卷 1 Ch3（3.1–3.3）**：p.229 `[heap]` 區間 `0x272dd000–0x272ff000` 正文誤算 140KB（實為 `0x22000 = 136KB`，同次頁 `smaps`）、第 2 LOAD 段 `0x2020` 為 FileSiz 而非 MemSiz（`0x3628`）、`0x48100` 漏末位 `0`；p.232「同态」應為「动态」；p.245 稱 `zone->vm_stat` 已全移至 `pglist_data`（5.0 仍保留區級 `vm_stat`，僅節點級統計與 `lru_lock` 移出）；p.246 誤寫 `CONFIG_DMA32`；p.250 枚舉沿用 4.4 前已移除的 `MIGRATE_RESERVE`；p.252 路徑誤印 `memzone.h`（應為 `mmzone.h`）。
  - **卷 1 Ch4（4.1–4.7）**：p.265 表 4.6 稱 `GFP_ATOMIC`「保證分配會成功」與 p.266「可能會失敗」矛盾；p.269–271 兩處將 `ZONELIST_FALLBACK` 與 `ZONELIST_NOFALLBACK` 含義寫反；p.276 路徑誤寫 `/proc/sys/kernel/vm`（應為 `/proc/sys/vm/`）；p.281 稱新頁原始 `_mapcount` 為 `0`（實為 `-1`，經 `page_mapcount()` 加 1 後為 0）；p.304 `free_object` 漏 `s`、p.318 誤拼 `bacthcount` 且新 slab 遷出物件後實掛入 `slabs_partial` 而非 `slabs_free`；p.327/330 稱 `mm->mmap` 為「單鏈表」（5.0 為雙向鏈表）；p.343 誤拼 `proff`（應為 `pgoff`）；p.352 誤稱 `mm->brk` 為堆「底部」（實為頂部）；p.364 誤印 `VM_PFN_MAP`、p.366 小結貼出 4.x 8 參數舊版 `get_user_pages()`；p.370 誤拼 `nmap`/`MMAP_THREASHOLD`；p.378–379 表 4.13 `HVC32` 誤寫 AArch64、`BRK64` 誤寫 `BKPT`；p.387 缺頁位址來源誤寫 `FSR`（ARM64 實為 `FAR_EL1`）；p.410 誤拼 `dd_page`；p.411–415 多處誤印 `TCL_EL1`（應為 `TCR_EL1`）、`DMB`（應為 `DBM`）、`<arch/arm/...>`（缺 `64`）與 `<mm.memory.c>`。
  - **卷 1 Ch5（5.1–5.9）**：p.437 與 p.444 對 `PAGE_MAPPING_KSM` 定義前後矛盾（p.437 寫 `2`，p.444 寫 `ANON|MOVABLE = 3`，以後者為準）；p.480 稱 kswapd 由最高 zone 向最低 zone 掃描，而 p.515 問答反向寫成「從低端 zone 到高端 zone」；p.524 對回寫頁（writeback）處理描述與 Linux 5.0 實作相反（可由 p.549 佐證），p.531 `__ClearPageMovable()` 實清 `mapping` 指標而非清 `MOVABLE` 位；p.583–593 表 5.12 的 `5/8`、`3/4` 係 `ALLOC_HARDER`/`ALLOC_OOM` 疊加 `ALLOC_HIGH` 後的結果；p.596 頁塊大小「`2^(MAX_ORDER−1)` 位元組」單位應為「頁」；其餘錯字包含 p.436 `LAST_CPUID`、p.440 `PG_swapable`、p.442 `PG_Locked`、p.536 起 `mm/compation.c`、p.569 `stable_nale_dup`。
  - **卷 1 Ch6（6.1–6.3）**：p.607/612/630 將 `NR_KERNEL_STACK_KB` 單位誤述為「頁面數」（實為 KB）；p.623 將 `VmRSS` 誤述為「最大物理內存」（`VmHWM` 才是峰值，`VmRSS` 為當前值）；p.635 將 ARM64 故障位址暫存器誤寫為 `FSR_EL1`（應為 `FAR_EL1`）；p.637 空指針判斷漏「不」字（「不是 EL1 訪問權限問題」）；p.642 將 `lowmem_kbytes` 扣除的 `highmem_pages` 誤述為「高水位頁面」；p.646 `lowmem_reserve` 試算混淆頁數與 KB（正確為 `(7610+43)×4KB=30612KB`）；p.647 稱 `node_reclaim_mode` 為巨集（實為全域 `int`）；p.672 誤將缺頁日誌引為 6.1.7 節（實為 6.1.8 節）；另有多處拼寫如 `devtmfs`、`page->mmaping`、`PDG`、`ZONE_NOMAL`、`flash` 核心執行緒、`struct pt-regs`。
  - **卷 1 Ch7（7.1–7.4）**：p.686 稱全域進程鏈表 `tasks` 為「單鏈表」（p.694 正確寫雙向鏈表）；p.693 表 7.2 誤述 `sibling` 掛在父進程 `sibling` 下（實為父進程 `children`）；p.707 7.3 定題含「終止」但正文僅析 `fork()` 建立鏈；p.716 誤寫複製「內核堆」（應為「內核棧」）；p.718 誤稱 `STACK_END_MAGIC` 設於核心棧「最高位址」（ARM64 向下成長實為最低位址）；p.722 `dup_mmap()` 精簡碼漏對 `oldmm->mmap_sem` 解鎖；p.732 `sched_prio_to_weight[40]` PDF 第 5 欄折行錯位；p.734 `SCHED_NORMAL` 末句誤植「Linux内核没有实现这类调度策略」；p.735 稱 `fair_policy()` 等巨集依「優先級」判斷（實為 `static inline` 函式比對 `policy`）。
  - **卷 1 Ch8（8.1–8.5）**：8.1：p.742/747 沿用舊名 `prio_to_weight`（5.0 為 `sched_prio_to_weight`）、p.752–756 將 `dl`/`dl_rq` 誤標為「實時」而非 Deadline、p.774 `#define` 誤譯 `#定义`、p.787 `SIMD` 誤拼 `SMID`；8.2：p.804 式 (8.10) 將 $L_3 y^3$ 誤印 $L_3 y^2$、p.811 誤拼 `sched-ptlt.h`、p.818 `scale_freq`/`scale_cpu` 多處誤拼 `cale_freq`、p.820 表 8.8 出現 HTML 實體 `se - gt; avg.load_avg` 與 `running_loadavg`；8.3：p.830–836 多處誤拼 `topolopy.c`、p.833 `build_sched_domain()` 實為 6 參數而非 5 參數、p.844 `sg_lb_stats`/`sd_lb_stats` 註解互換、p.853–854 `select_task_rq_fair()` 快／慢路徑對 `sd == NULL` 敘述寫反；8.4：p.873 `est_power()` 範例 `if (...); return` 多印分號、p.876/885 將 `OPP` 誤植 `OOP`、p.891 混淆 `sd_asym_cpucapacity`（DIE 異構域）與 `sd_llc`（MC 緩存域）、p.898 將 `current_capacity` 誤述為額定算力、p.901 誤將 `overutilized` 判斷標於 `find_busiest_queue()`（實為 `find_busiest_group()`）；8.5：p.909 `spinlock_irq()`、p.913 `rt-patchesset` 等拼寫錯漏。
  - **卷 1 Ch9（9.1–9.3）**：p.922 `MAX_vruntime` 誤印小寫 `max_vruntime`；p.927 檔名誤拼 `kernel/sched/sech_features.h`（應為 `features.h`）；p.936 誤拼 `PETL`（應為 `PELT`）；p.943 `finishtask switch()` 漏底線、p.944 `_schedule()` 漏底線、p.945 倒裝「帧栈」。
  - **卷 2 Ch1（1.1–1.11）**：1.3（p.33）將 ticket 鎖亦簡稱「排隊自旋鎖」易與 1.5 qspinlock 混淆，且所引 `arch_spin_lock()` 為 Linux 4.0 程式碼；1.4（p.40）`smp_load_acquire()` 取自 32 位元 `arch/arm/` 而非 ARM64；1.5（p.44）稱未用 4 個 qnode 與同節 `grab_mcs_node()` 及 p.91 腳註 `[3]` 矛盾、p.51 `tail_cpu=3` 應為 `4`、正文寫 `atomic_cmpxchg_relaxed()` 實為 `atomic_try_cmpxchg_relaxed()`；1.9（p.68）以 32 位元為例卻用 64 位元 `Bit[0:31]`/`Bit[32:63]` 描述 `count`、p.73「−101070」應為 `−131070` 且「第 23 行」與前文第 552 行對不上；1.10（p.78）路徑誤印 `Documents/RCU/whatisRCU.txt`（應為 `Documentation/`），範例程式 `kthread_run` 函式簽章不符且缺 `module_exit`；1.11（p.83/84/87）誤拼 `unmmap`/`do_unmmap`（應為 `munmap`），另 `zone->lru_lock`、`SLAB_DESTROY_BY_RCU` 在 Linux 5.0 實已分別遷至 `pglist_data` 及改名 `SLAB_TYPESAFE_BY_RCU`；其餘錯字包含 p.35 `stxz`/`ower`、p.36 `local_irg`、p.48 `pre-cpu`、p.50 `MSC`、p.57「没有未被持有」、p.59「判布尔值」、p.76 `ANONYMOUSLY_WNED` 及 PDF 程式碼位元反相 `~` 常被排成全形「`～`」。
  - **卷 2 Ch2（2.1–2.7）**：p.97 路徑誤拼 `<kenrel/irq/manage.c>`；p.98 參數漏字 `onst char`；p.101 誤將 `__irq_alloc_descs()` 標於 `irqdomain.c`（實為 `irqdesc.c`）；p.106 `ONESHOT` 誤拼 `CNESHOT`；p.117–118 路徑誤寫 `kernel/irq/manager.c`（應為 `manage.c`）；p.119 錯字「EIO 信号」（應為 EOI）；p.122 `_raise_softirq_irqoff()` 漏底線；p.131 出現「`alloc_工作队列()`」、p.135–137 誤拼 `kernel/workqeueue.c`、p.140 漏字 `ancel_work_sync()` 與 `PENGING`、p.141 誤拼 `scheddule()`。
  - **卷 2 Ch3（3.1–3.8）**：p.149/153/176/189 多處將 `noinitrd` 誤印 `noinintrd`；p.153 `qdb-multiarch`（應為 `gdb-multiarch`）與全形 `–fsdev`；p.158 `ldr pc, =on_sdram` 屬 ARM32 語法（ARM64 須用 `ldr x8, =...; br x8`）；p.161 路徑 `<arm/arm64/...>`；p.162 漏字 `/sys/kernel/debug/trace`（應為 `tracing`）；p.163 表 3.1 `wakeup`/`wakeup_rt` 敘述順序顛倒（實為「被喚醒到獲得排程」）；p.167 過濾條件全形 `～` 與異常字元 `ø`；p.170 將收集命令 `trace-cmd record` 誤寫為 `report`；p.179 KASAN 全稱誤拼 `SANtizer` 且同時列出互斥的 `KASAN_OUTLINE` 與 `KASAN_INLINE`；p.181–185 Lockdep 兩案例敘述反置（案例一實為遞迴死鎖非 AB-BA，案例二 `possible circular locking dependency` 實為循環死鎖非遞迴，且 `DEFINE_TIMER` 沿用 4.15 前 4 參數舊版介面）；p.186 表 3.2 左右表頭顛倒；p.188 dynamic_debug 漏 `file` 關鍵字；p.196 表 3.6 `perf stat` 指定 CPU 選項誤寫小寫 `-c`（應為 `-C`）；p.198–199 `hello-word.stp` 與 `staprun` 檔名不一致、p.199 誤拼 `Fliter`。
  - **卷 2 Ch4（4.1–4.12）**：p.206/208 多處將 `x86_64` 誤印為 `x84_64`；p.208 誤稱 x86_64 僅 6 個 XMM 暫存器（實為 16 個 `XMM0–15`）；p.210 `kexec-toolscrash` 缺空格、p.211 `vmore-dmesg.txt` 漏 `c`、p.212/221 `–y` 誤用全形破折號；p.214 將 `sym` 命令誤印為 `sys`；p.220 範例寫 `"ben"` 而 p.222/224 hex 實解碼為 `"figo"`；p.226 路徑誤印 `list/list_debug.c` 與 `posion.h`；p.232 誤把 `hung_task_timeout_secs` 當成 Softlockup/Hardlockup 逾時（應為 `watchdog_thresh`）；p.237 棧幀差 `0x90` 誤算為 `0x98`；p.239 誤寫「`mmap_sem` 基地址+0x78」（應為 `mm_struct`）；p.247 圖 4.8 誤標 `-0x68(RBP)` 與 `down_reod`（實為 `-0x60(%rbp)` 與 `down_read`）；p.250 圖 4.11 誤將卡死於 `vm_mmap_pgoff()` 畫成 `demodrv_mmap()`；p.252 敘述遍歷「運行態」卻下 `foreach UN`（不可中斷睡眠）。
  - **卷 2 Ch5（5.1–5.5）**：p.255 章首導言第一段誤貼自第 3 章（提及 ftrace/SystemTap/記憶體檢測）；p.258 正文誤稱 `LR - 4` 為「本函式入口位址」（實為父函式呼叫點 PC）；p.261 圖 5.7 誤將參數 3 標為 `x3`（實為 `x2`）；p.267 誤稱 `x19–x28` 為臨時暫存器（實為 AAPCS64 Callee-saved），且誤將 `add x24, x25, #0x60` 敘述為記憶體載入；p.268 `pid = 2899` 與同轉儲前文 `pid = 715` 不一致。
  - **卷 2 Ch6（6.1–6.3）**：p.271 第 6 行說明誤寫 `index==1`（實應為 `value&1==1`）；p.283 誤拼 `Branch Histroy Table, BHB`；p.286 誤引「图 6.10」（實應為圖 6.13）；p.287–288 64 位元遮罩多印一組 `FFFF`（印作 5 組 `0xFFFF FFFF FFFF FFFF FFFF`）。
  - **卷 2 附錄 A–D（p.291–331）**：p.291 版本號誤印 `v5.19.1`（p.295 實為 `v5.29.1`）、p.294 圖 A.6 誤拼 `SCTRL_EL1`、p.304 圖 A.29 漏底線 `_primary_switch`；p.307「开发访问状态」應為「开放访问状态」、p.308「本地独立监控器」應為「本地独占监控器」、p.309 偽碼定義 `retry:` 卻跳往 `try`、p.310 `BusRdx` 應為 `BusRdX`；p.313 漏字「状态转」／「保存S不变」、p.317 C.3 重複列 `BusRdX` 與 `BusUpgr`；p.324/327/329 程式碼塊漏濾出 HTML `<strong>` 標籤、p.326–328 `BusUpgr` 誤拼為 `BusUgr`/`BusUprg`、p.329 表 D.1 內聯彙編漏引號 `asm volatile("dsb ld : : : memory")`、p.330 D.4 誤將 D.1 案例 1 引成「D.2 节的案例 1」。
