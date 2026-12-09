# The Linux Memory Manager 讀書筆記

《*The Linux Memory Manager*》（Lorenzo Stoakes，No Starch Press Early Access 2025-02-07，1,300 頁）的中文重點摘要筆記。

**規劃 103 篇，以一小節一篇為原則**，涵蓋全書 14 章（實體記憶體、虛擬記憶體、行程記憶體、mmap、Page Fault、反向映射、使用者記憶體操作、Page Cache、Writeback、Reclaim、Swap、OOM Killer 與實務除錯）。

> 目前進度：**103 / 103 篇**（Chapter 1–14 全部完成）。

---

## 怎麼讀

每篇筆記獨立成篇，並融合了「系統架構＋呼叫鏈追蹤」與「原書原文頁碼考據」兩種視角：

| 你想做什麼 | 從哪裡開始 |
| --- | --- |
| 了解全書架構與讀法 | [1.1 Approach](notes/ch01/1.1-approach.md) → [1.3 Book Overview](notes/ch01/1.3-book-overview.md) |
| 搞懂核心資料結構如何塞進 64 bytes | [2.1 struct page](notes/ch02/2.1-struct-page.md) |
| 追蹤一次實體頁面配置的完整呼叫鏈 | [2.8 Allocator implementation](notes/ch02/2.8-allocator-implementation.md) |
| 搞懂頁表、Direct Mapping 與 `vmalloc` | [3.1 Page Tables](notes/ch03/3.1-page-tables.md) → [3.5 vmalloc](notes/ch03/3.5-vmalloc.md) |
| 看清行程位址空間、VMA、Page Cache 全景 | [4.2 Userland memory overview](notes/ch04/4.2-userland-memory-overview.md) → [4.4 VMAs](notes/ch04/4.4-vmas.md) |
| 徹底拆解 `mmap()`、`munmap()` 與 VMA 合併切分 | [5.0b mmap()](notes/ch05/5.0b-mmap.md) → [5.1 VMA merge and split](notes/ch05/5.1-vma-merge-and-split.md) |
| 追蹤缺頁中斷、CoW 與寫保護生死順序 | [6.1 Hardware page fault](notes/ch06/6.1-hardware-page-fault-handling.md) → [6.9 Write-protected page fault](notes/ch06/6.9-write-protected-page-fault.md) |
| 搞懂 `anon_vma` 反向映射與跨核 TLB Shootdown | [7.0a Reverse Mapping Concepts](notes/ch07/7.0a-reverse-mapping-concepts.md) → [7.1 Freeing userland memory & TLB](notes/ch07/7.1-freeing-userland-memory-and-tlb.md) |
| 掌握 `uaccess`、GUP / `FOLL_PIN` 與 `madvise` | [8.1 Accessing User Memory](notes/ch08/8.1-accessing-user-memory-from-kernel.md) → [8.2 Userland APIs](notes/ch08/8.2-userland-memory-manipulation-apis.md) |
| 徹底掌握 Page Cache、XArray、Readahead 與 Folio 鎖 | [9.1 VFS](notes/ch09/9.1-vfs.md) → [9.5 Page Cache 讀取與無鎖協定](notes/ch09/9.5-reading-page-cache-entries.md) → [9.11 Folio 鎖](notes/ch09/9.11-folio-locking-and-waiting.md) |
| 搞懂髒頁追蹤、flusher 寫回與 `balance_dirty_pages()` 節流 | [10.1 Dirty Tracking](notes/ch10/10.1-dirty-tracking-in-the-kernel.md) → [10.10 Writing Back](notes/ch10/10.10-writing-back-to-disk.md) → [10.12 Flusher Thread](notes/ch10/10.12-flusher-thread-operation.md) → [10.14 Dirty Throttling](notes/ch10/10.14-dirty-throttling.md) → [10.23 Core Dirty Throttling](notes/ch10/10.23-core-dirty-throttling.md) |
| 徹底掌握 OOM Killer 評分選拔、`SIGKILL` 與 `oom_reaper` | [13.1 Causes of OOM](notes/ch13/13.1-causes-of-out-of-memory-conditions.md) → [13.2 Score Adjustment](notes/ch13/13.2-oom-killer-score-adjustment.md) → [13.4 Kernel Interface](notes/ch13/13.4-kernel-interface.md) |
| 實務量測記憶體、解讀 OOM 報告、查 `procfs`/`pagemap` 與共享記憶體 | [14.1 Measuring free memory](notes/ch14/14.1-measuring-free-memory.md) → [14.4 Interpreting OOM reports](notes/ch14/14.4-interpreting-oom-reports.md) → [14.5 procfs](notes/ch14/14.5-procfs-memory-interfaces.md) → [14.6 Tunables](notes/ch14/14.6-memory-tunables.md) → [14.7 Sharing memory](notes/ch14/14.7-sharing-memory.md) |
| 查某個子系統（Reclaim / Swap） | 直接從下方目錄跳對應章節 |

---

## 筆記長什麼樣

每篇固定採以下結構（完整規範見 [`notes/BRIEF.md`](notes/BRIEF.md)）：

| 區塊 | 內容 |
| --- | --- |
| **開頭（為什麼）** | 1~3 句回答「沒有這個機制會怎樣」，不放 code |
| **1. 基本概念** | 名詞與觀念先講清楚，同類 API / flags ≥ 4 個用表格 |
| **2. 框架與檔案地圖** | 自繪比例式 SVG 結構／布局圖或 PlantUML 架構圖（皆轉為 `.png` 嵌入）＋分層說明＋檔案地圖 |
| **3. 總流程** | 縮排呼叫樹（含行尾註解與編號）＋自繪 `.png` 流程／時序圖 |
| **4. 詳細分析** | 小節標題即函式名／結構名；每節附**原書英文原文 1~3 句 + 書本頁碼**、帶行上中文註解與 `檔案:行號` 的程式碼，以及一段中文總結 |
| **5. 名詞表** | 本節核心術語對照表 |
| **6. 重點整理** | 3~6 條一句話總結（附俗話釘住概念）＋「所以呢」銜接後續章節 |

---

# 目錄

> 狀態標記：`[x]` 已完成並附連結；`[ ]` 待撰寫。

### Chapter 1: Introduction（p.1–3）
- [x] [1.1 Approach](notes/ch01/1.1-approach.md)（p.1–2）
- [x] [1.2 Who Is This Book For?](notes/ch01/1.2-who-is-this-book-for.md)（p.2）
- [x] [1.3 Book Overview](notes/ch01/1.3-book-overview.md)（p.2–3）

### Chapter 2: Physical Memory（p.5–122）
- [x] [2.1 struct page](notes/ch02/2.1-struct-page.md)（p.8–32）
- [x] [2.2 struct folio](notes/ch02/2.2-struct-folio.md)（p.32–39）
- [x] [2.3 Physical memory model](notes/ch02/2.3-physical-memory-model.md)（p.39–46）
- [x] [2.4 Nodes and Zones](notes/ch02/2.4-nodes-and-zones.md)（p.46–59）
- [x] [2.5 Migrate types](notes/ch02/2.5-migrate-types.md)（p.59–61）
- [x] [2.6 GFP flags](notes/ch02/2.6-gfp-flags.md)（p.61–67）
- [x] [2.7 Buddy allocator](notes/ch02/2.7-buddy-allocator.md)（p.67–72）
- [x] [2.8 Allocator implementation](notes/ch02/2.8-allocator-implementation.md)（p.72–110）
- [x] [2.9 Freeing pages](notes/ch02/2.9-freeing-pages.md)（p.110–122）

### Chapter 3: Virtual Memory（p.123–208）
- [x] [3.1 Page Tables](notes/ch03/3.1-page-tables.md)（p.125–143）
- [x] [3.2 The Address Space](notes/ch03/3.2-the-address-space.md)（p.143–147）
- [x] [3.3 Direct Mapping](notes/ch03/3.3-direct-mapping.md)（p.147–175）
- [x] [3.4 An Introduction to the Translation Lookaside Buffer](notes/ch03/3.4-tlb.md)（p.175–176）
- [x] [3.5 The Kernel Virtual Memory Allocator (vmalloc)](notes/ch03/3.5-vmalloc.md)（p.176–208）

### Chapter 4: Process Memory（p.209–270）
- [x] [4.1 Overcommit](notes/ch04/4.1-overcommit.md)（p.211–214）
- [x] [4.2 Userland memory from 50,000 feet](notes/ch04/4.2-userland-memory-overview.md)（p.214–216）
- [x] [4.3 The process address space](notes/ch04/4.3-process-address-space.md)（p.216–243）
- [x] [4.4 Virtual Memory Areas (VMAs)](notes/ch04/4.4-vmas.md)（p.243–263）
- [x] [4.5 An introduction to the page cache](notes/ch04/4.5-page-cache-intro.md)（p.263–267）
- [x] [4.6 Per-process memory management statistical counters](notes/ch04/4.6-per-process-mm-counters.md)（p.267–270）

### Chapter 5: Memory Mapping（p.271–344）
> 原書 EA 版遺漏 5.0 節標題，將前 6 小節直接編為 `5.0.1`–`5.0.6`，此處按主題整併為 `5.0a`–`5.0c`。
- [x] [5.0a Program break](notes/ch05/5.0a-program-break.md)（原書 5.0.1，p.272–277）
- [x] [5.0b mmap() and Kernel Implementation](notes/ch05/5.0b-mmap.md)（原書 5.0.2–5.0.5，p.278–309）
- [x] [5.0c Unmapping memory](notes/ch05/5.0c-unmapping-memory.md)（原書 5.0.6，p.310–315）
- [x] [5.1 VMA merge and split](notes/ch05/5.1-vma-merge-and-split.md)（p.316–344）

### Chapter 6: Page Faults（p.345–434）
- [x] [6.1 Hardware page fault handling](notes/ch06/6.1-hardware-page-fault-handling.md)（p.346–367）
- [x] [6.2 Page fault handling](notes/ch06/6.2-page-fault-handling.md)（p.367–378）
- [x] [6.3 Anonymous page fault](notes/ch06/6.3-anonymous-page-fault.md)（p.378–385）
- [x] [6.4 Non-anonymous page fault](notes/ch06/6.4-non-anonymous-page-fault.md)（p.385–388）
- [x] [6.5 Non-anonymous read page fault](notes/ch06/6.5-non-anonymous-read-page-fault.md)（p.388–393）
- [x] [6.6 Non-anonymous MAP_PRIVATE Copy on Write page fault](notes/ch06/6.6-non-anonymous-cow-page-fault.md)（p.393–394）
- [x] [6.7 Non-anonymous shared write fault](notes/ch06/6.7-non-anonymous-shared-write-fault.md)（p.394–397）
- [x] [6.8 Shared non-anonymous fault logic](notes/ch06/6.8-shared-non-anonymous-fault-logic.md)（p.397–402）
- [x] [6.9 Write-protected page fault](notes/ch06/6.9-write-protected-page-fault.md)（p.402–420）
- [x] [6.10 Stack expansion](notes/ch06/6.10-stack-expansion.md)（p.420–424）
- [x] [6.11 Userland bad area handling](notes/ch06/6.11-userland-bad-area-handling.md)（p.424–427）
- [x] [6.12 Special mappings](notes/ch06/6.12-special-mappings.md)（p.427–434）

### Chapter 7: Reverse Mappings（p.435–536）
> 原書 EA 版遺漏 7.0 節標題，將反向映射主體編為 `7.0.1`–`7.0.17`，此處按主題整併為 `7.0a`–`7.0d`。
- [x] [7.0a Reverse Mapping Concepts and Types](notes/ch07/7.0a-reverse-mapping-concepts.md)（原書 7.0.1–7.0.4，p.436–448）
- [x] [7.0b anon_vma Lifecycle](notes/ch07/7.0b-anon-vma-lifecycle.md)（原書 7.0.5–7.0.11，p.449–464）
- [x] [7.0c Folio Reverse Mapping Operations and Unlinking](notes/ch07/7.0c-folio-rmap-operations.md)（原書 7.0.12–7.0.14，p.465–475）
- [x] [7.0d Walking Reverse Mappings and VMAs](notes/ch07/7.0d-walking-rmaps-and-vmas.md)（原書 7.0.15–7.0.17，p.476–493）
- [x] [7.1 Freeing userland memory and the TLB](notes/ch07/7.1-freeing-userland-memory-and-tlb.md)（p.493–536）

### Chapter 8: Manipulating Userland Memory（p.537–624）
- [x] [8.1 Accessing User Memory from the Kernel](notes/ch08/8.1-accessing-user-memory-from-kernel.md)（p.537–606）
- [x] [8.2 Userland Memory Manipulation APIs](notes/ch08/8.2-userland-memory-manipulation-apis.md)（p.606–624）

### Chapter 9: The Page Cache（p.625–794）
- [x] [9.1 The Virtual File System (VFS)](notes/ch09/9.1-vfs.md)（p.626–629）
- [x] [9.2 A Brief Digression: eXtensible Arrays (xarrays)](notes/ch09/9.2-xarrays.md)（p.629–646）
- [x] [9.3 Reading From a File](notes/ch09/9.3-reading-from-a-file.md)（p.646–656）
- [x] [9.4 File-Backed Read Faults](notes/ch09/9.4-file-backed-read-faults.md)（p.656–670）
- [x] [9.5 Reading Page Cache Entries](notes/ch09/9.5-reading-page-cache-entries.md)（p.670–698）
- [x] [9.6 Reading Folios From Disk](notes/ch09/9.6-reading-folios-from-disk.md)（p.698–701）
- [x] [9.7 Readahead](notes/ch09/9.7-readahead.md)（p.701–731）
- [x] [9.8 Fault-Around](notes/ch09/9.8-fault-around.md)（p.731–738）
- [x] [9.9 Removing Page Cache Entries and Truncation](notes/ch09/9.9-removing-page-cache-and-truncation.md)（p.738–766）
- [x] [9.10 Buffers and Block I/O](notes/ch09/9.10-buffers-and-block-io.md)（p.766–781）
- [x] [9.11 Folio Locking and Waiting](notes/ch09/9.11-folio-locking-and-waiting.md)（p.781–794）

### Chapter 10: Writeback（p.795–938）
- [x] [10.1 Dirty Tracking in the Kernel](notes/ch10/10.1-dirty-tracking-in-the-kernel.md)（p.796–798）
- [x] [10.2 Marking the Folio Dirty](notes/ch10/10.2-marking-the-folio-dirty.md)（p.798–799）
- [x] [10.3 Marking the inode Dirty](notes/ch10/10.3-marking-the-inode-dirty.md)（p.799–803）
- [x] [10.4 Page Fault Dirty Tracking](notes/ch10/10.4-page-fault-dirty-tracking.md)（p.803–810）
- [x] [10.5 File Write Dirty Tracking](notes/ch10/10.5-file-write-dirty-tracking.md)（p.810–816）
- [x] [10.6 Synchronising to Disk](notes/ch10/10.6-synchronising-to-disk.md)（p.816–817）
- [x] [10.7 sync](notes/ch10/10.7-sync.md)（p.817–819）
- [x] [10.8 syncfs](notes/ch10/10.8-syncfs.md)（p.819–821）
- [x] [10.9 fsync](notes/ch10/10.9-fsync.md)（p.821–824）
- [x] [10.10 Writing Back to Disk](notes/ch10/10.10-writing-back-to-disk.md)（p.824–842）
- [x] [10.11 File System and Background Writeback](notes/ch10/10.11-file-system-and-background-writeback.md)（p.842–855）
- [x] [10.12 Flusher Thread Operation](notes/ch10/10.12-flusher-thread-operation.md)（p.855–889）
- [x] [10.13 File Writeback](notes/ch10/10.13-file-writeback.md)（p.889–897）
- [x] [10.14 Dirty Throttling](notes/ch10/10.14-dirty-throttling.md)（p.897–902）
- [x] [10.15 Rate-Limited Dirty Throttling](notes/ch10/10.15-rate-limited-dirty-throttling.md)（p.902–905）
- [x] [10.16 Dirty Throttle Statistics](notes/ch10/10.16-dirty-throttle-statistics.md)（p.905–907）
- [x] [10.17 Bandwidth Updates](notes/ch10/10.17-bandwidth-updates.md)（p.907–911）
- [x] [10.18 Dirty Position Control Ratio](notes/ch10/10.18-dirty-position-control-ratio.md)（p.911–916）
- [x] [10.19 Dirty Limits](notes/ch10/10.19-dirty-limits.md)（p.916–920）
- [x] [10.20 Dirty Poll Interval](notes/ch10/10.20-dirty-poll-interval.md)（p.920–921）
- [x] [10.21 Dirty Rate Limit](notes/ch10/10.21-dirty-rate-limit.md)（p.921–926）
- [x] [10.22 Maximum and Minimum Pause Time](notes/ch10/10.22-maximum-and-minimum-pause-time.md)（p.926–928）
- [x] [10.23 Core Dirty Throttling](notes/ch10/10.23-core-dirty-throttling.md)（p.928–935）
- [x] [10.24 Writeback Chunk Size](notes/ch10/10.24-writeback-chunk-size.md)（p.935–936）
- [x] [10.25 Background Writeback Threshold](notes/ch10/10.25-background-writeback-threshold.md)（p.936–938）

### Chapter 11: Reclaim and Memory Pressure（p.939–1112）
- [x] [11.1 Physical Allocation Slow Path](notes/ch11/11.1-physical-allocation-slow-path.md)（p.941–956）
- [x] [11.2 LRU Vectors](notes/ch11/11.2-lru-vectors.md)（p.956–967）
- [x] [11.3 Direct Reclaim](notes/ch11/11.3-direct-reclaim.md)（p.967–976）
- [x] [11.4 Indirect Reclaim](notes/ch11/11.4-indirect-reclaim.md)（p.976–998）
- [x] [11.5 The Reclaim Mechanism](notes/ch11/11.5-the-reclaim-mechanism.md)（p.998–1072）
- [x] [11.6 Reclaim Throttling](notes/ch11/11.6-reclaim-throttling.md)（p.1072–1082）
- [x] [11.7 Folio Batches](notes/ch11/11.7-folio-batches.md)（p.1082–1112）

### Chapter 12: Swap Memory（p.1113–1176）
- [x] [12.1 The Swap Cache](notes/ch12/12.1-the-swap-cache.md)（p.1114–1122）
- [x] [12.2 Swapping Out](notes/ch12/12.2-swapping-out.md)（p.1122–1144）
- [x] [12.3 Swapping In](notes/ch12/12.3-swapping-in.md)（p.1144–1176）

### Chapter 13: The Out Of Memory (OOM) Killer（p.1177–1216）
- [x] [13.1 Causes of Out of Memory Conditions](notes/ch13/13.1-causes-of-out-of-memory-conditions.md)（p.1178–1180）
- [x] [13.2 OOM Killer Score Adjustment](notes/ch13/13.2-oom-killer-score-adjustment.md)（p.1180–1182）
- [x] [13.3 OOM Killer Alternative Behaviours](notes/ch13/13.3-oom-killer-alternative-behaviours.md)（p.1182）
- [x] [13.4 Kernel Interface](notes/ch13/13.4-kernel-interface.md)（p.1182–1216）

### Chapter 14: Practical Memory Management（p.1217–1286）
- [x] [14.1 Measuring free memory](notes/ch14/14.1-measuring-free-memory.md)（p.1219–1224）
- [x] [14.2 Measuring the memory usage of a process](notes/ch14/14.2-measuring-process-memory-usage.md)（p.1224–1226）
- [x] [14.3 Memory mapping using mmap()](notes/ch14/14.3-memory-mapping-using-mmap.md)（p.1226–1233）
- [x] [14.4 Interpreting Out Of Memory reports](notes/ch14/14.4-interpreting-oom-reports.md)（p.1233–1251）
- [x] [14.5 procfs memory interfaces](notes/ch14/14.5-procfs-memory-interfaces.md)（p.1251–1270）
- [x] [14.6 Memory tunables](notes/ch14/14.6-memory-tunables.md)（p.1270–1276）
- [x] [14.7 Sharing memory](notes/ch14/14.7-sharing-memory.md)（p.1276–1286）

---

## 讀這本書會撞到的坑（Early Access 版）

- **PDF 頁碼與書本頁碼差 15 頁**：全書固定偏移 `PDF 頁次 = 書本頁碼 + 15`（例如書本 p.1 在 PDF 第 16 頁）。本筆記所有頁碼一律標**書本頁碼**。
- **Ch5 與 Ch7 缺少第二層節標題**：原書 EA 版把第 5 章的 `5.0.1`–`5.0.6` 與第 7 章的 `7.0.1`–`7.0.17` 直接掛在 `.0` 底下；本筆記已依主題整併並在標題旁標註原書小節號。
- **部分交互參照與拼字待校稿**：書中偶見 `Figure ??`、`listing ??`（例如 p.72、p.77、p.108、p.443、p.624）、`Transaction Lookaside Buffer`（3.4 節標題筆誤，應為 Translation）、`ALLOC_FRAGMENT`（p.99，應為 `ALLOC_NOFRAGMENT`）、`ZONE_BOSTED_WATERMARK`（p.104）、`compound_head` "high bit set"（p.17，實為 bit 0）、`VM_SHRED`（p.141，應為 `VM_SHARED`）、4.4 節多處引用 Listing 5-xx（實為 4-xx）、p.275 `brk()` 正文對 `MCL_FUTURE` 觸發 `mm_populate()` 的敘述與程式碼相反、p.305 分數 `5/6` 誤排為 `56`、Ch6–Ch8 則有 Figure 6-4 右下角 `wp_page_shared()` 誤標 `pfn_mkwrite`（實為 `page_mkwrite`）、p.412 `address_mapping`（應為 `address_space`）、p.427 `task_sched->thread`（應為 `task_struct->thread`）、p.471/473 引用 `Listing 7-73/7-74`（實為 7-25/7-27）、p.484 `rmap_walk_file()` 正文誤述「ensure that the folio is not locked」（程式碼 `VM_BUG_ON_FOLIO(!folio_test_locked)` 要求**必須已上鎖**）、p.584 誤述 `FOLL_DIRTY`（實為 `FOLL_WRITE`）、p.593 誤述呼叫 `__gup_longterm_locked()`（實為 `__gup_longterm_unlocked()`）及 p.613 `MADV_SEQUENTIAL` 誤植為設 `VM_RAND_READ`（實為 `VM_SEQ_READ`）；Ch9 另有 p.629「Read-Create-Update」（應為 Read-Copy-Update）、p.636 `XA_CHUNK_SIZE`（應為 `XA_CHUNK_SHIFT`）、p.636/638/640 指數 `2^6`/`2^9` 排為 `26`/`29`、p.695 誤述 `__filemap_add_folio()` 成功時會解鎖（實為持鎖回傳）、p.723 誤述 `get_init_ra_size()` 會平方、p.736/738 `VM_FAULT_NOPAGE` 與 `folio_try_get_rcu()` 解說有誤、p.761 誤述 `down_read(&sb->s_umount)` 為放鎖（實為加鎖）、p.764 誤述 `find_lock_entries()` 尋找已鎖頁（實為替未鎖頁上鎖）、p.778 誤述 `__block_commit_write()` 於 writeback 完成時呼叫（實為緩衝寫入完成時）及多處未解析 `Listing ??`／`Section ??`；Ch10 另有 p.798/810/836/841/842/898「Section 10.12」等錯誤章節引用（實為 10.1/10.4/10.5）、p.817「Section 10-3」、p.824 `fsync` 的 datasync 條件敘述相反、p.836 Listing 10-5（應為 10-13）、p.837 `nr_pages`（應為 `nr_to_write`）、p.838 `i_wb_list`（應為 `s_inodes_wb`）、p.843/863 `->status`/`->flags`（應為 `->state`）、p.851 `get_nr_dirty_inodes`（應為 `get_nr_dirty_pages`）、p.868 混淆 `dirty_expire` 與 `dirty_writeback_interval`、p.871 `vm.background_*`（應為 `vm.dirty_background_*`）、p.873 `dirtied_when`（應為 `dirtied_before`）、p.881 多處函式名拼錯、p.895 誤述 `mapping_can_writeback`、p.905/910/923 `stats[]`（應為 `stat[]`）、p.921 `dirty_poll_interval()` 回傳 1 的條件敘述有誤、p.931 頻寬更新條件敘述相反（實為距上次更新**超過** 200ms 才更新）、p.936 `DIRTY_SCOPE` 誤述為可弄髒頁的 1/8（實為 `dirty_limit` 的 1/8）、p.938 `wb_over_bg_thresh()` 誤述比較硬門檻（實為 wb 背景門檻）、Listing 10-9/10-94/10-101 行號重複，以及多處未解析 `Listing ??`；Ch11 另有 p.947/968 引用錯的 Listing（11-4↔11-2、11-1→11-4）及 Listing 11-4/11-9/11-21 行號重複、p.962 `struct lru_vec`（應為 `lruvec`）、p.979 `->order`（應為 `->kswapd_order`）、p.984 kswapd 提早醒來的判斷說反（實為 `remaining != 0`）、p.990 `->rs`（應為 `reclaim_state`）、Figure 11-10 與 11-9 重複、p.1026 掃描比例推導分母寫錯（結果正確）、p.1070 誤述 `pageout()` 寫回 32 頁（實為只寫一個 folio）、p.1074 `2^3` 排為 `23` 且誤述 priority 1 掃整個清單（實為 1/2）、p.1086 誤述 callback 會 `folio_get()`（實為 API 端）、p.1100 `mark_page_lazyfree()` 誤標 `MADV_DONTNEED`（實為 `MADV_FREE`）、p.1111 `lru_cache_enable()` 誤述為遞增（實為遞減）；Ch12 另有 p.1117 `nr_swapper_spaces` 誤述存頁數（實為 `address_space` 個數）、p.1135 誤述回收的 rmap walk 持有 `mmap_lock`、p.1144 `try_to_free_swap()` 條件說反（`folio_swapped()` 為真時**不**釋放）、p.1153 `maybe_mkwrite()` 誤述 write-only（實為可寫）、p.1155 誤述換入的 `swap_free()` 立即釋放 slot、p.1159 `SWP_SYNCHRONOUS_IO` 誤述為 sequentially 及 `swap_cluster_readhead` 拼錯、p.1163 `-EEXIST` 意義說錯，以及多處 `Listing ??`／`Section ??`；Ch13 另有 p.1178 `/proc/oom_score_adj`（應為 `/proc/$pid/oom_score_adj`）、p.1184 `constraints`（應為 `constraint`）、p.1194/1206 缺字 `checked via .`（應為 `same_thread_group()`）、p.1196 誤述 `oom_evaluate_task()` 回傳 false 中止迴圈（實為回傳 `1`）、Listing 13-19/13-26 行號異常及多處 `Listing ??`；Ch14 另有 p.1218 `/proc/$pid/kpagecount`（應為 `/proc/kpagecount`）、p.1225 `/proc/smaps`（漏 `$pid`）、p.1244 Table 14-1 與 14-2 的 `DMA32` 列互換且誤排 `37,57,628`、p.1245 `active_file`/`inactive_file` 回收機率說反、p.1247 `MIGRATE_RECLAIMABLE` 誤標 `Movable`、p.1253 `/proc/$pid/numa_map`（應為 `numa_maps`）、p.1272 `dirty_expire_centisecs`/`dirty_writeback_centisecs` 預設值誤寫放大 10 倍（`30,000`/`5,000`，實為 `3,000`/`500`）與多處 `section ??`。筆記皆已依原書 Listing 程式碼核實並在對應處提醒。
- **Slab 章節未收錄**：第 2 章多處提到 "see the slab chapter"，但本 EA 版（p.26 亦自承 "unfortunately slab allocation is out of scope for the book"）並未包含獨立 Slab 章節。
- **核心版本範圍**：書中程式碼同時包含 `struct folio` 與尚未移除的 `CONFIG_SLOB`／`CONFIG_SLAB`（SLOB 於 Linux 6.4 移除），對應 Linux 6.x 早期版本；每段程式碼皆標出原書 Listing 的檔案路徑與行號。
