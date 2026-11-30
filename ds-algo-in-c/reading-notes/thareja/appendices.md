# 附錄 A–F：Memory Allocation、GC、Backtracking、Josephus、File Handling 與 Address Calculation Sort

> 對應原書 p.505–521（PDF p.519–535，換算：`PDF 頁 = 書頁 + 14`；跳過附錄 G 習題答案）｜**精簡版**

## 這章在幹嘛

原書附錄 A–F 是一組獨立短篇，補齊正文以外的 C 系統實務與專題演算法，涵蓋三個面向：**（1）記憶體管理**——Appendix A 詳解 C 的三種配置模式與 `malloc`/`calloc`/`realloc`/`free`（含二維陣列配置），Appendix B 對照自動垃圾回收（Garbage Collection）的三種策略與權衡；**（2）演算法專題**——Appendix C 介紹回溯法（Backtracking）的 DFS 搜尋樹與剪枝，Appendix D 標題雖印為 Josephus Problem、實則講解雙階段排程的 Johnson's Algorithm，Appendix F 示範結合雜湊分桶與排序鏈結串列的位址計算排序（Address Calculation Sort）；**（3）檔案實務**——Appendix E 以兩個短程式示範二進位結構檔的讀寫。

---

## 重點 1：Appendix A — C 記憶體分區、動態配置 API 與二維陣列（p.505–511）

C 支援三種記憶體配置方式：**Static allocation**（全域／靜態變數，固定大小且執行期不變）、**Automatic allocation**（參數與區域變數，進入複合敘述時配置、離開時自動釋放）、**Dynamic allocation**（執行期透過指標向 **Heap** 申請）。概念上記憶體分為 **Program memory**（`main()` 與其他函式常駐）與 **Data memory**（Global、Stack、Heap；遞迴時系統 Stack 保存一份函式與多份區域變數副本，Fig. A1，p.505–506）。

> **原文引用（p.506）**
> "Dynamic memory allocation gives best performance in situations in which we do not know memory requirements in advance."

`<stdlib.h>` 提供四個核心函式（Table A1，p.506–509），溢位或空間不足時皆回傳 `NULL`，**使用前務必檢查**：

| Function（函式） | Task（功能與重點） |
|---|---|
| `malloc(byte-size)` | 配置指定位元組區塊並回傳 `void *`，內容未初始化 |
| `calloc(n, elem-size)` | 為 `n` 個等大元素配置連續空間（contiguous memory allocation），並將所有位元組**初始化為 0** |
| `free(ptr)` | 歸還先前動態配置的區塊回 Heap 的 free list |
| `realloc(ptr, newsize)` | 調整已配置區塊大小且不遺失原資料；`newsize` 為 `0` 等同 `free()` |

> **原文引用（p.509）**
> "If realloc() was able to make the old block of memory bigger, it returns the same pointer. Otherwise, if realloc() has to go elsewhere to get enough contiguous memory then it returns a pointer to the new memory, after copying your old data there."

動態配置二維陣列採「**指標的指標（`int **arr`）**」兩階段配置（Fig. A2，p.509–511）：先 `malloc(ROWS * sizeof(int *))` 取得列指標陣列，再逐列 `arr[i] = malloc(COLS * sizeof(int))`；存取仍可用 `arr[i][j]`，傳入函式原型為 `func(int **arr, int ROWS, int COLS)`，結束時須**先逐列 `free(arr[i])` 再 `free(arr)`**。

![C 程式記憶體分區與二維陣列動態配置](images/app-memory-layout.png)

> **原書印刷勘誤提醒**：p.510 範例程式中 `scanf("%d %d", ROWS, COLS);` 漏寫取址運算子 `&`（應為 `&ROWS, &COLS`）。

**要記住的觀點**：Heap 讓空間隨執行期需求伸縮，每次配置必檢 `NULL`、用畢必配對 `free()`；多維動態陣列採「列指標 + 各列區塊」兩層結構。

---

## 重點 2：Appendix B — Garbage Collection（垃圾回收）機制與取捨（p.512–513）

**Garbage Collection（GC）** 是自動記憶體管理的動態機制，負責辨識不再使用的記憶體區塊並回收重用（如 Java、C#、.NET 內建，p.512）。書中整理三種實作途徑：

1. **Mark-and-sweep（標記－清除）**：記憶體耗盡時，找出所有可達（accessible）記憶體，並回收其餘空間。
2. **Reference counting（參照計數）**：為每個配置物件維護參照次數；計數歸零即標記為垃圾並釋放回 Heap。
3. **Copy collection（複製回收）**：維護兩個記憶體分區；第一區滿時將所有可達資料結構複製到第二區並緊縮（compact），得到連續可用空間。

> **原文引用（p.512）**
> "Garbage collection is a dynamic approach used for automatic memory management to reduce the memory leak problems. The garbage collection process identifies unused memory blocks and reallocates that storage for reuse."

- **優點（p.512）**：免除手動釋放，消除或大幅降低 **dangling pointer（懸置指標）**、**double free（重複釋放）** 與 **memory leak（記憶體洩漏）** 三類錯誤，也有助於實作持久性資料結構（persistent data structures）。
- **缺點（p.513）**：消耗運算資源判斷可回收區塊；執行時機不可預測，會造成零星停頓（stalls），不適合即時系統、交易處理或互動式程式（增量／並行／即時 GC 雖可緩解但各有取捨）；此外部分由 GC 處理的錯誤具安全隱患。
- **有效自動 GC 的四項要求（p.513）**：必須能辨識垃圾、被判定的物件必須確實是垃圾、低額外開銷（less overhead）、執行期暫停延遲須最小化。

> **原文引用（p.513）**
> "The time at which the garbage collection process will be executed is unpredictable which may lead to stalls scattered throughout a session. This is unacceptable in real-time environments, transaction processing, or in interactive programs."

**要記住的觀點**：GC 用額外運算開銷與不可預測的停頓，換取免除 dangling pointer、double free 與 memory leak 的手動管理負擔。

---

## 重點 3：Appendix C — Backtracking（回溯法）與搜尋樹剪枝（p.514–515）

**Backtracking（回溯法）** 是通用演算法框架（原書稱 meta-heuristic algorithm，仰賴使用者提供合法性檢查與候選擴展程序）：逐步建構部分候選解（partial candidate `c`），一旦判定 `c` 無法補完為合法解就立刻捨棄並退回上一層（p.514）。

> **原文引用（p.514）**
> "Backtracking is a general algorithm that finds all or some solutions to any computational problem that incrementally builds candidates to the solutions. At each step, while the valid candidates to the solution are extended, the other candidates are discarded. That is, each partial candidate c is immediately abandoned after it is determined that c cannot be a possible and valid solution to the problem."

- **適用條件與應用（p.514）**：問題須支援「部分候選解」及「快速判定可否補完」；廣泛用於約束滿足謎題（Sudoku、八皇后、填字、算術謎題、Solitaire）、組合最佳化（parsing、Knapsack）、邏輯程式語言（Icon、Planner、Prolog）以及 MediaWiki 的 `diff` 引擎。
- **DFS 搜尋樹運作（p.514–515）**：將部分解視為樹節點、單步擴展視為子節點，從根節點**遞迴深度優先（depth-first）**走訪；若節點 `c` 不可能導向合法解，就**剪除整棵以 `c` 為根的子樹（prune）**。書中以 Root → Solution A/B → C(bad), D(bad), E(bad), F(good) 七步驟追蹤回溯過程（p.515）。

> **原文引用（p.515）**
> "Backtracking is not an optimization technique. It just reduces the search space."

**要記住的觀點**：回溯法的本質是「DFS 搜尋樹 + 及早剪枝」，藉此把指數級搜尋空間壓縮到可行範圍，而非最佳化技巧。

---

## 重點 4：Appendix D — 標題誤植為 Josephus Problem，實為 Johnson's Algorithm（p.516–517）

> **原書重大印刷勘誤提醒**：Appendix D 的標題與頁眉皆印為 **Josephus Problem**，但內文從頭到尾講解的是作業系統排程用的 **Johnson's algorithm**（真正的約瑟夫問題已在書中前文 Ch.8 介紹）。本節忠實整理 Appendix D 實際正文內容。

**問題設定（p.516）**：有 $n$ 個獨立工作 $T_1, T_2, \dots, T_n$，每個工作都必須依序經過兩個獨立程序 $P_1$ 與 $P_2$（$P_1$ 必須先於 $P_2$ 完成），求使整體完工時間最短的最佳執行順序。

> **原文引用（p.516）**
> "The Johnson's algorithm is used in such applications where an optimal order of execution of different activities has to be determined."

**演算法核心步驟（p.516–517）**：列出每個工作在 $P_1, P_2$ 的耗時並準備兩個佇列 $Q_1$（前段 `HEAD`）與 $Q_2$（後段 `TAIL`）；對每個工作取 `MINTIME = min(P1, P2)`，若 $P_1 \le P_2$（含平手）歸類 `HEAD` 置入 $Q_1$ 尾端，否則歸類 `TAIL` 置入 $Q_2$ 前端（多筆 $P_1$ 或 $P_2$ 平手時取先出現者）；最後依 `MINTIME` 遞增排序分配後串接 `Q1 + Q2`（書中以 6 個工作示範，p.516–517）。

> **原文引用（p.517）**
> "When calculating the efficiency of the Johnson's algorithm, we see that the data is processed as one observation at a time, thereby taking O(n) time where n is the volume of the data. Then the data must be sorted which will again take at least O(n × log n) time. Since, O(n × log n) term dominates. Johnson's algorithm gives an optimal schedule in O(n log n) time."

**要記住的觀點**：Johnson's algorithm 靠「$P_1$ 短的往前排、$P_2$ 短的往後排」並依最短耗時排序，以 $O(n \log n)$ 得出雙階段最佳排程。

---

## 重點 5：Appendix E — C 語言二進位檔結構紀錄讀寫（p.518–519）

Appendix E 透過兩支獨立短程式，補強第 16 章檔案處理的二進位結構檔（binary file）實務操作（以 `struct employee { int emp_code; char name[20]; }` 為例）：

1. **二進位寫入（`"wb"`，p.518）**：`fopen("employee.txt", "wb")` 檢查 `fp == NULL` 後，在迴圈中讀入員工資料，以 `fwrite(&e[i], sizeof(e[i]), 1, fp)` 直接將整個結構位元組寫入檔案並 `fclose(fp)`。
2. **二進位讀取（`"rb"`，p.518–519）**：`fopen("employee.txt", "rb")` 後在 `while (1)` 中反覆呼叫 `fread(&e, sizeof(e), 1, fp)`，緊接著檢查 `if (feof(fp)) break;` 再印出紀錄，最後 `fclose(fp)`。

> **原文引用（p.518）**
> "Write a program to store records of an employee in employee file. The data must be stored using binary file."

> **原書印刷／語法勘誤提醒**：兩支範例皆沿用 Turbo C 的 `<conio.h>`、`clrscr()`、`getch()`，且漏含 `<stdlib.h>`（呼叫 `exit(1)`）、`typedef struct employee { ... };` 漏寫型別別名，p.518 `scanf(„%d", ...)` 亦有排版引號誤植。

**要記住的觀點**：在 C 中存取固定長度的 `struct` 紀錄檔，以 `"wb"`／`"rb"` 搭配 `fwrite()`／`fread()` 直接搬移結構位元組最簡潔。

---

## 重點 6：Appendix F — Address Calculation Sort（位址計算排序）（p.520–521）

Appendix F 給出 **Address Calculation Sort** 的 C 實作：本質上結合「位址函數分桶」與「桶內有序鏈結串列插入」，將待排序元素分散到 10 條排序好的單向鏈結串列 `struct node *nodes[10]`（p.520–521）。

> **原文引用（p.520）**
> "Write a program to sort elements of an array using address calculation sort."

核心演算法骨架（整理自 p.520–521）：

```c
for (i = 0; i < n; i++) {                 // 1. 依高位數分桶並有序插入鏈結串列（範例設值 0..99）
    pos = arr[i] / 10;
    nodes[pos] = insert(nodes[pos], arr[i]);
}
for (i = 0; i < 10; i++)                  // 2. 依桶編號 0..9 走訪寫回 arr[]
    while (nodes[i] != NULL) {
        arr[j++] = nodes[i]->data;
        nodes[i] = nodes[i]->next;
    }
```

> **原書程式碼勘誤提醒**：p.520 `insert()` 中的 `while ((ptr->next->data <= num) && (ptr->next != NULL))` 條件順序寫反，會在串列尾端先解參考 `NULL` 指標；且當新值小於頭節點時應在進入迴圈前處理，實作時須修正。

**要記住的觀點**：Address Calculation Sort 用保序的位址函數（如 `arr[i] / 10`）將鍵值映射到有序子串列，再依序串回，是介於雜湊分桶與桶排序之間的排序法。

---

## 本章總結（原書收尾）

原書附錄 A–F 屬獨立補充單元，**未設獨立的 *Points to Remember* 段落**；從全篇橫跨的系統實作與演算法視角，可提煉三條收束主線：
1. **手動 vs. 自動記憶體管理（App. A–B）**：C 透過 Heap API 精準掌控記憶體但須防呆與手動釋放；GC 以 Mark-and-sweep、Reference counting、Copy collection 換取安全，代價是運算資源與停頓不可預測。
2. **結構化搜尋與排程（App. C–D）**：Backtracking 靠 DFS 剪枝削減指數搜尋空間；Johnson's algorithm 靠兩端佇列與最短耗時排序在 $O(n \log n)$ 達成雙階段排程最佳化。
3. **檔案與排序實務補遺（App. E–F）**：`fwrite`/`fread` 處理結構二進位檔，Address Calculation Sort 以保序分桶 + 鏈結串列排序完成資料重排。

> **原文引用（p.515）**
> "Advantage: By terminating searches and not exploring candidates that cannot lead to valid possible solutions, the backtracking technique reduces the number of nodes examined. The algorithm can be used to solve exponential time problems in a reasonable amount of time."

---

## 精選習題／思考題

原書附錄 A–F 未另列章末 Review Questions，以下精選附錄內含的實作題與核心檢核點：
- **Appendix A 程式題 1–2**（p.507–508）：分別以 `malloc()` 與 `calloc()` 動態配置整數陣列並讀寫元素，比較兩者在初始化行為與 `NULL` 檢查上的異同。
- **Appendix A 程式題 3**（p.509–510）：以 `int **arr` 動態配置 `ROWS × COLS` 二維陣列，實作正確的 `scanf` 讀取、函式傳遞與兩層 `free()` 釋放。
- **Appendix B 思考題**（p.512–513）：比較 Mark-and-sweep、Reference counting 與 Copy collection 的回收機制，並說明為何即時系統難以容忍一般 GC。
- **Appendix D 追蹤題**（p.516–517）：將 p.516 表格的 6 個工作手算套用 Johnson's algorithm，驗證最終 `Q1 + Q2` 的工作排程順序與 $O(n \log n)$ 瓶頸來源。
- **Appendix F 除錯題**（p.520–521）：修正原書 `insert()` 中的空指標解參考錯誤，並測試輸入 `23 53 14 78 22` 輸出 `14 22 23 53 78`。

---

## 我的整理：本章帶走的 4 句話

1. **C 動態配置四件套口訣**：`malloc` 不歸零、`calloc` 全歸零、`realloc` 縮放保資料（可能搬家）、`free` 必配對，且**每次申請都要驗 `NULL`**。
2. **GC 不是免費午餐**：它能根治 dangling pointer、double free 與 memory leak，但用 CPU 開銷與不可預測的停頓（stalls）交換。
3. **Backtracking 靠剪枝救指數時間**：本質是對部分解做 DFS 並在不可能合法時立刻回退，目標是**縮小搜尋空間**而非直接做最佳化。
4. **讀 Thareja 附錄要留意勘誤**：Appendix D 標題寫 Josephus Problem 實為 $O(n \log n)$ 的 Johnson's algorithm；Appendix A/E/F 程式碼各有缺 `&`、漏別名或指標條件寫反等小錯誤，切忌盲貼。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.1 Introduction to C](ch01-introduction-to-c.md)（指標與儲存類別）+ [Ch.6 Linked Lists](ch06-linked-lists.md) + [Ch.8 Queues](ch08-queues.md) + [Ch.14 Searching and Sorting](ch14-searching-and-sorting.md) + [Ch.15 Hashing and Collision](ch15-hashing-and-collision.md) + [Ch.16 Files](ch16-files.md) → **本篇 `Appendices A–F`（系統實務與專題補遺）**
- **另一本書對應**：[CLRS 附錄 A–D](../clrs/appendices.md)
  - **關鍵差異**：兩書附錄定位截然不同——CLRS 附錄 A–D 聚焦**數學基礎工具**（級數求和、集合與關係、計數與機率、矩陣），而 Thareja 附錄 A–F 聚焦 **C 語言記憶體／檔案實作與雜項演算法專題**（附錄 G 為習題答案，本導讀跳過）。
- **本專案實作對應**：本專案未實作（動態記憶體配置 `malloc`/`free` 貫穿本專案所有 C 模組實作，二維陣列與回溯／排序等延伸概念亦散見於相關章節）。
