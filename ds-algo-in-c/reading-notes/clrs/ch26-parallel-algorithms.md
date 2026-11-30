# 第 26 章：Parallel Algorithms（平行演算法）

> 對應原書 PDF p.969–1024｜**精簡版**

## 這章在幹嘛

本書前 25 章幾乎全是為單處理器設計的循序演算法；第 26 章將模型擴展至現代多核心共享記憶體電腦（multicores），引進**任務平行（task-parallel）**與最基礎的 **fork-join 平行模型**。本章只替循序偽代碼加上三個關鍵字（`spawn`、`sync`、`parallel`），並建立一套完整的 **Work / Span 數學分析框架**、排程器效能界線與競爭條件（race condition）辨識方法，隨後實戰平行化**矩陣乘法（26.2）**與**合併排序（26.3）**兩類經典分治演算法。

---

## 重點 1：從執行緒到 Fork-Join 模型與三個平行關鍵字

多核心（multicore）採共享記憶體，跨機器叢集（cluster）則為分散式記憶體；本章聚焦於多核心共享記憶體。直接用底層**執行緒（threads）**寫平行程式極難正確且不易做動態負載平衡，因此轉向**不綁定處理器（processor-oblivious）**的任務平行平台，由執行期排程器（scheduler）自動把工作分配給各核心。

**Fork-join 平行模型**只需替循序偽代碼加入三個關鍵字：
- **`spawn`**：呼叫子程序但父程序**不必等待**，可與子程序同時執行（fork）。
- **`sync`**：等待目前程序所 `spawn` 的所有子程序皆完成，才能讀取其回傳值（join）；程序返回前亦隱含一次 `sync`。
- **`parallel`（`parallel for`）**：標示迴圈各迭代可平行執行。

將這三個關鍵字全部刪除後，即退化為解決同一問題的原始循序演算法，稱為**循序投影（serial projection）**。以教學範例 `P-FIB` 為例（PDF p.975）：

```text
P-FIB(n)
1  if n <= 1
2      return n
3  else x = spawn P-FIB(n - 1)   // 不等待，與下一行平行
4      y = P-FIB(n - 2)
5      sync                      // 等待 spawned 子程序完成
6      return x + y
```

> **原文引用（PDF p.971）**
> "A key aspect of this parallel model, inherited from the task-parallel model but different from the thread model, is that the programmer does not specify which tasks in a computation must run in parallel, only which tasks may run in parallel. The underlying runtime system uses threads to load-balance the tasks across the processors."

**要記住的觀點**：Fork-join 關鍵字表達的是「邏輯上**可以**平行（may）」，不是「強制必須平行（must）」；抽離排程與核心數細節，才能把平行演算法當成純粹的數學物件分析。

---

## 重點 2：平行追蹤 DAG、Work / Span 指標與 Greedy Scheduler 界線

我們將一次平行執行的動態指令流建模為有向無環圖 $G = (V, E)$，稱為**平行追蹤（trace）**。不含任何控制轉移（`spawn`、`sync`、呼叫、返回）的連續指令鏈合併為單一頂點 **strand**，有向邊代表控制相依性。在**理想平行電腦（ideal parallel computer）**假設下，共享記憶體具**循序一致性（sequential consistency）**——所有指令執行效果等價於依 trace 某個**拓撲排序**交錯執行。

![Fork-Join 平行追蹤 DAG 與 Work / Span 分析模型](images/ch26-work-span-dag.png)

Work / Span 分析的核心指標如下（PDF p.980–983）：

| 指標 | 符號／公式 | 白話意義 |
|---|---|---|
| **Work（總工作量）** | $T_1$ | 單核心總耗時（＝循序投影時間；所有 strand 權重總和） |
| **Span（關鍵路徑長）** | $T_\infty$ | 無限核心的最快耗時（＝trace 中最長加權路徑 **critical path**） |
| **Speedup（加速比）** | $T_1 / T_P$ | $P$ 核心相較單核心快了幾倍；**完美線性加速**為 $T_1/T_P = P$ |
| **Parallelism（平行度）** | $T_1 / T_\infty$ | 關鍵路徑每一步平均可平行工作量；也是**任意核心數下的加速比上限** |
| **Parallel Slackness（平行寬裕度）** | $(T_1 / T_\infty) / P$ | 演算法平行度超出機器核心數 $P$ 的倍率 |

兩條基本下界立即成立：**Work Law**（$T_P \ge T_1 / P$）與 **Span Law**（$T_P \ge T_\infty$）。只要 $P > T_1/T_\infty$（寬裕度 $< 1$），完美線性加速就絕不可能達成。

**Theorem 26.1（Greedy Scheduler 上界，PDF p.984–985）**：貪婪排程器（只要有就緒 strand 就不讓核心閒置）必滿足 $T_P \le T_1 / P + T_\infty$。
- **證明關鍵一步**：將每個單位時間步分為兩類——**Complete step**（就緒數 $\ge P$）一次消化 $P$ 單位工作，最多發生 $T_1 / P$ 步；**Incomplete step**（就緒數 $< P$）把**所有**就緒 strand 一次執行完，必涵蓋剩餘子圖 $G'$ 每條最長路徑的起點，因此每步必讓剩餘 span 嚴格減 1，最多發生 $T_\infty$ 步。
- **兩個強大推論**：**Corollary 26.2** 指出貪婪排程永遠在最優排程的 **2 倍以內**（$T_P \le 2 T_P^*$）；**Corollary 26.3** 指出當 $P \ll T_1/T_\infty$（實務經驗法則：**slackness $\ge 10$**）時，$T_P \approx T_1/P$，達成近乎完美線性加速。

> **原文引用（PDF p.984）**
> "The work law tells us that the fastest running time TP that we can hope for on P processors must be at least T1/P. The span law tells us that the fastest possible running time must be at least T∞. The following theorem shows that greedy scheduling is provably good in that it achieves the sum of these two lower bounds as an upper bound."

透過**串並聯組合（series-parallel composition）**即可用遞迴式算 span：串聯取和、並聯取 $\max$。如 `P-FIB(n)` 的 $T_1(n) = \Theta(\phi^n)$、$T_\infty(n) = \max\{T_\infty(n-1), T_\infty(n-2)\} + \Theta(1) = \Theta(n)$，平行度高達 $\Theta(\phi^n / n)$。

**要記住的觀點**：分析平行演算法只需算兩個量——$T_1$（看循序投影）與 $T_\infty$（串聯相加、並聯取最大）；只要平行度遠大於核心數 $P$，貪婪排程就能把多核吃滿。

---

## 重點 3：Parallel Loops、決定性競爭與西洋棋擴展性教訓

1. **`parallel for` 的遞迴展開與 Span 開銷（PDF p.988–991）**：編譯器將 `parallel for` 編譯為二元樹遞迴 `spawn`/`sync`（如矩陣乘向量 `P-MAT-VEC-RECURSIVE`）。內部節點數比葉節點少 1，額外工作可攤還至各迭代，**不影響漸近 Work**；但控制樹高度引入對數級 Span：
   $$T_\infty(n) = \Theta(\lg n) + \max_{1 \le i \le n} \text{iter}_\infty(i)$$
   實務上常透過**粗化葉節點（coarsening）**讓每個葉執行多輪迭代以降低派工開銷（只要寬裕度足夠，不損線性加速）。
2. **決定性競爭（Determinacy Race，PDF p.991–995）**：同一輸入下若結果隨排程變動即為非決定性（nondeterministic）。如 `RACE-EXAMPLE` 兩條平行迭代同時執行 `x = x + 1`，因指令拆成 load / increment / store 而交錯覆寫，可能印出 `1` 而非 `2`；同理 `P-MAT-VEC-WRONG` 平行化內層迴圈會對 `y_i` 寫入競爭。為確保演算法具決定性，任兩條平行 strand 必須**互不干擾（mutually noninterfering）**——共享記憶體位置只能同讀、不可至少一方寫入（迴圈索引變數各迭代獨立，不構成競爭）。
3. **西洋棋程式的真實教訓（A Chess Lesson，PDF p.995–996）**：開發團隊在 32 核上把某基準從 $T_{32}=65\text{s}$「優化」到 $T'_{32}=40\text{s}$，卻主動放棄了這個優化。原因在於原版 $T_1=2048, T_\infty=1$，優化版雖把工作砍半成 $T'_1=1024$，卻把 span 膨脹到 $T'_\infty=8$；以 $T_P \approx T_1/P + T_\infty$ 推估到目標 512 核超級電腦時，原版僅需 $5\text{s}$，優化版反而拖慢兩倍至 $10\text{s}$！

> **原文引用（PDF p.992）**
> "A determinacy race occurs when two logically parallel instructions access the same memory location and at least one of the instructions modifies the value stored in the location."

> **原文引用（PDF p.996）**
> "The moral of the story is that work/span analysis, and measurements of work and span, can be superior to measured running times alone in extrapolating an algorithm's scalability."

**要記住的觀點**：平行程式最險惡的 bug 是偶發的 determinacy race；而評估擴展性絕不能只看小機器跑分，若優化以膨脹 Span 為代價，擴到大機器反而會變慢。

---

## 重點 4：平行矩陣乘法——三種演算法的 Work / Span 取捨

第 26.2 節將第 4 章三種 $n \times n$ 矩陣乘法平行化，展示「迴圈平行」與「分治遞迴 `spawn`」對 Span 的巨大影響（PDF p.998–1003）：

| 演算法 | 平行化策略 | Work $T_1(n)$ | Span $T_\infty(n)$ | Parallelism $T_1/T_\infty$ |
|---|---|---|---|---|
| `P-MATRIX-MULTIPLY` | 外兩層 `i, j` 改 `parallel for`，內層 `k` 維持循序避免 `c_ij` 競爭 | $\Theta(n^3)$ | $\Theta(n)$ | $\Theta(n^2)$ |
| `P-MATRIX-MULTIPLY-RECURSIVE` | 8 個 $n/2 \times n/2$ 子矩陣乘法同時 `spawn`；另建暫存矩陣 $D$ 存後 4 項避開競爭，最後平行加回 $C$ | $\Theta(n^3)$ | $\Theta(\lg^2 n)$ | $\Theta(n^3 / \lg^2 n)$ |
| **Parallel Strassen** | 7 個子矩陣乘法同時 `spawn`；17 個輔助矩陣與合併用雙層 `parallel for` | $\Theta(n^{\lg 7})$ | $\Theta(\lg^2 n)$ | $\Theta(n^{\lg 7} / \lg^2 n)$ |

後兩者的 Span 遞迴式同為 $M_\infty(n) = M_\infty(n/2) + \Theta(\lg n)$（來自雙層 `parallel for` 清零與加總的 $\Theta(\lg n)$ 控制樹），依 Master Theorem Case 2（$k=1$）解得 $\Theta(\lg^2 n)$。

> **原文引用（PDF p.999）**
> "To avoid determinacy races in updating the elements of C, it creates a temporary matrix D to store four of the submatrix products. At the end, it adds C and D together to produce the final result."

**要記住的觀點**：為了同時跑完 8 個遞迴子矩陣乘法而不撞上寫入競爭，需要以空間（暫存矩陣 $D$）換取時間（Span 降至 $\Theta(\lg^2 n)$）；若機器核心數遠小於 $n^3/\lg^2 n$，也可如 Problem 26-2 所示多插一次 `sync` 省掉 $D$。

---

## 重點 5：平行合併排序——為何必須連 `MERGE` 一起平行化？

直接把 `MERGE-SORT` 兩次遞迴改 `spawn`、但仍呼叫循序 `MERGE`（稱為 `P-NAIVE-MERGE-SORT`）會踩到大坑：Work 仍是 $\Theta(n \lg n)$，但 Span 遞迴式為 $T_\infty(n) = T_\infty(n/2) + \Theta(n) = \Theta(n)$，平行度只有可憐的 **$\Theta(\lg n)$**（排一百萬筆資料 $\lg 10^6 \approx 20$，根本無法擴展到數十核）。

瓶頸在循序 `MERGE`。`P-MERGE` 透過分治輔助程序 `P-MERGE-AUX` 打破「合併天生循序」的錯覺（PDF p.1006–1011）：
1. 若第一個子陣列較短，先互換角色確保 $A[p_1:r_1]$ 較長（$n_1 \ge n_2$），取其中位數 $x = A[q_1]$ 當 pivot。
2. 用二分搜尋 `FIND-SPLIT-POINT`（$\Theta(\lg n)$）在較短子陣列 $A[p_2:r_2]$ 找到分割點 $q_2$，使左段 $\le x$、右段 $\ge x$。
3. 直接算出 $x$ 在輸出陣列 $B$ 的最終位置 $q_3 = p_3 + (q_1 - p_1) + (q_2 - p_2)$ 並寫入，再並行 `spawn` 合併「兩左段」與「兩右段」；完成後 `P-MERGE` 用 `parallel for` 把 $B$ 複製回 $A$。

```text
P-MERGE-AUX(A, p1, r1, p2, r2, B, p3)
1  if p1 > r1 and p2 > r2 then return
2  if r1 - p1 < r2 - p2 then exchange (p1, r1) with (p2, r2)
3  q1 = floor((p1 + r1) / 2);  x = A[q1]
4  q2 = FIND-SPLIT-POINT(A, p2, r2, x)       // 二分搜尋，Θ(lg n)
5  q3 = p3 + (q1 - p1) + (q2 - p2);  B[q3] = x
6  spawn P-MERGE-AUX(A, p1, q1 - 1, p2, q2 - 1, B, p3)
7  spawn P-MERGE-AUX(A, q1 + 1, r1, q2, r2, B, q3 + 1)
8  sync
```

> **原文引用（PDF p.1006）**
> "The key idea of the recursive merging algorithm in P-MERGE-AUX is to split each of the two sorted subarrays of A around a pivot x, such that all the elements in the lower part of each subarray are at most x and all the elements in the upper part of each subarray are at least x. The procedure can then recurse in parallel on two subtasks: merging the two lower parts, and merging the two upper parts."

**Work / Span 分析關鍵一步（PDF p.1011–1014）**：
- **子問題上界 $3n/4$**：因為 $n_2 \le n_1$ 且 $x$ 是 $A[p_1:r_1]$ 中位數，即使 $q_2$ 落在極端，單邊遞迴最多只含 $n_1/2 + n_2 = (2n_1 + 4n_2)/4 \le (3n_1 + 3n_2)/4 = 3n/4$ 個元素。
- **`P-MERGE`**：Span 為 $T_\infty(n) \le T_\infty(3n/4) + \Theta(\lg n) = \Theta(\lg^2 n)$（Master Theorem Case 2）；Work 滿足 $T_1(n) = T_1(\alpha n) + T_1((1-\alpha)n) + \Theta(\lg n)$（$1/4 \le \alpha \le 3/4$），代入法假設 $c_1 n - c_2 \lg n$ 證得 $T_1(n) = \Theta(n)$（不增漸近工作量）。
- **`P-MERGE-SORT`**：$T_1(n) = \Theta(n \lg n)$，$T_\infty(n) = T_\infty(n/2) + \Theta(\lg^2 n) = \Theta(\lg^3 n)$（Case 2, $k=2$），平行度大幅躍升至 **$\Theta(n / \lg^2 n)$**（實務上小基底仍會粗化切換至循序排序如 quicksort）。

**要記住的觀點**：分治演算法若只平行遞迴而不平行合併步驟，Span 會被合併鎖死在 $\Theta(n)$；靠「較長半中位數 + 較短半二分搜」保證 $3n/4$ 切分，才能在不增加 Work 的前提下把平行度拉升到 $\Theta(n/\lg^2 n)$。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 26 章末 *Chapter Notes*（PDF p.1023–1024）交代了平行計算模型與排程理論的脈絡：
- **模型演進**：早期版本曾涵蓋排序網路與 PRAM 模型，另有以向量／矩陣運算為原語的 data-parallel 模型；**Lamport** 提出循序一致性（sequential consistency）。
- **Work / Span 與排程理論**：**Graham** 與 **Brent** 證明存在達 Theorem 26.1 界線的排程器；**Eager, Zahorjan, Lazowska** 證出任意貪婪排程皆達此界；**Blelloch** 將 work/span（depth）導入資料平行模型；**Blumofe 與 Leiserson** 提出隨機化分散式**工作竊取（work-stealing）**排程器，達成 $E[T_P] \le T_1/P + O(T_\infty)$。
- **語言與決定性**：本章偽代碼受 **Cilk**（開源專案 OpenCilk）啟發；**Blelloch 等人**並指出決定性平行演算法常可與非決定性版本一樣快甚至更快；平行合併排序靈感源自 **Akl**。

> **原文引用（PDF p.1023）**
> "Blumofe and Leiserson [63] gave a distributed scheduling algorithm for task-parallel computations based on randomized “work-stealing” and showed that it achieves the bound E[TP] ≤ T1/P + O(T∞)."

---

## 精選習題／思考題

- **Exercise 26.1-6**（PDF p.997）：給定某演算法在 4、10、64 核心上的實測時間 $T_4=80, T_{10}=42, T_{64}=10$，利用 Work Law、Span Law 與強化版貪婪上界（Exercise 26.1-4）反證數據不可能成立。
- **Exercise 26.2-3**（PDF p.1004）：如何在不產生競爭的前提下將內層迴圈也平行化，使矩陣乘法維持 $\Theta(n^3)$ Work 但將 Span 壓低至 $\Theta(\lg n)$？
- **Problem 26-2**（PDF p.1016）：如何在 `P-MATRIX-MULTIPLY-RECURSIVE` 中於關鍵位置插入一次 `sync` 以省掉暫存矩陣 $D$，並量化平行度在 $1000 \times 1000$ 矩陣上的取捨。
- **Problem 26-4（Parallel reductions and scan）**（PDF p.1017–1020）：從 $\Theta(n)$ Work、$\Theta(\lg n)$ Span 的平行歸約（`P-REDUCE`）出發，推導兩趟式平行前綴和（`P-SCAN-3` 的 `UP`/`DOWN`）並用於平行檢查括號合法性。
- **Problem 26-5（Simple stencil calculation）**（PDF p.1020–1022）：以 LCS 動態規劃表格為例，分析二維格點相依（stencil）用分治 fork-join 平行化的極限（任何常數切分 $b$ 皆只能達 $o(n)$ 平行度）。

---

## 我的整理：本章帶走的 4 句話

1. **寫平行演算法只標「可平行」，把排程交給系統**：`spawn`、`sync`、`parallel` 讓程式保持清晰的循序投影，免除手動管 thread 負載平衡的泥淖。
2. **Work ($T_1$) 與 Span ($T_\infty$) 是衡量平行擴展性的唯一羅盤**：貪婪排程保證 $T_P \le T_1/P + T_\infty$；只要平行寬裕度 $T_1/(P T_\infty) \ge 10$ 就能逼近線性加速，反之壓低 $T_1$ 卻拉長 $T_\infty$ 會讓大機器越跑越慢。
3. **無競爭才能保決定性**：兩個平行 strand 不可對同一記憶體位置執行「至少一方寫入」的操作；實務上常透過暫存陣列或適度插入 `sync` 消除競爭。
4. **真正的平行化往往要重設計看似循序的瓶頸步驟**：合併排序若只平行遞迴卻用循序 `MERGE`，平行度卡死在 $\Theta(\lg n)$；改以中位數＋二分搜尋切分合併，才釋放出 $\Theta(n/\lg^2 n)$ 的高平行度。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.2 Getting Started（Merge Sort）](ch02-getting-started.md) + [Ch.4 Divide-and-Conquer（Master Theorem、矩陣乘法與 Strassen）](ch04-divide-and-conquer.md) + [Ch.20 Graph（拓撲排序）](ch20-elementary-graph-algorithms.md) + [Ch.22 Shortest Paths（DAG 關鍵路徑）](ch22-single-source-shortest-paths.md) → **本章 `Ch.26 Parallel Algorithms`** → [Ch.28 Matrix Operations（Problem 26-3 平行 LUP 分解）](ch28-matrix-operations.md) + [Ch.30 FFT（Exercise 26.3-4 平行 FFT）](ch30-polynomials-and-fft.md)
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
