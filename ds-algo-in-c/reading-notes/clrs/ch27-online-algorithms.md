# 第 27 章：Online Algorithms（線上演算法）

> 對應原書 PDF p.1025–1059｜**精簡版**

## 這章在幹嘛

前面大多數章節都假設輸入在執行前已完整給定；然而在股票交易、工作排程、庫存訂貨與系統快取等場景裡，演算法必須在**不知道未來輸入**的情況下逐步做決策。本章正式介紹**線上演算法（online algorithm）**與最壞情況評估方法**競爭分析（competitive analysis）**，透過三個遞進案例展現核心武器：

1. **等電梯問題（27.1）**：建立競爭比定義與「**對沖下注（hedging your bets）**」的線上決策哲學。
2. **維護搜尋串列（27.2）**：以 **勢能法＋反序數**證明 `MOVE-TO-FRONT` 達到常數競爭比 4。
3. **線上快取（27.3）**：從確定性策略的 $\Theta(n/k)$ 與下界 $\Omega(k)$，一路推進到對抗無知敵手的隨機化 `RANDOMIZED-MARKING`，把期望競爭比大幅壓低至 $O(\lg k)$。

---

## 重點 1：線上演算法與競爭分析框架（Competitive Analysis）

相對於事前取得完整輸入的**離線演算法（offline algorithm）**，**線上演算法**隨著時間逐步接收輸入（Part III 的動態資料結構與 Ch.16 的動態表其實都隱含此情境，PDF p.1025）。面對未知未來，除了建立機率模型（如排隊理論或機器學習）外，本章採最保守的最壞情況視角——不對未來分佈做任何假設，而是將線上演算法 $A$ 與**預知未來的最佳離線演算法 $F$** 比較，稱作**競爭分析（competitive analysis）**（PDF p.1026）。

> **原文引用（PDF p.1025）**
> "An online algorithm receives its input progressively over time, rather than having the entire input available at the start, as in an offline algorithm."

> **原文引用（PDF p.1026）**
> "We’ll analyze online algorithms by comparing the solution produced by the online algorithm with a solution produced by an optimal algorithm that knows the future inputs, and taking a worst-case ratio over all possible instances. We call this methodology competitive analysis."

對最小化問題，令 $U$ 為所有可能輸入的集合，$A(I)$ 與 $F(I)$ 分別代表線上演算法與預知未來的最佳解成本，則 $A$ 的**競爭比（competitive ratio）**定義為 $\max\{A(I)/F(I) : I \in U\}$（PDF p.1027–1028）。若此比值為 $c$，稱 $A$ 為 **$c$-competitive**；競爭比必 $\ge 1$，越接近 $1$ 越好。

**要記住的觀點**：競爭分析不要求「絕不出錯」，而是保證無論未來輸入多刁鑽，線上代價都不會超過「事後諸葛亮」的 $c$ 倍。

---

## 重點 2：等電梯問題與「對沖下注」哲學（27.1）

目標是上 $k$ 樓：走樓梯每層 1 分鐘，固定花 $k$ 分鐘；電梯抵達大廳需整數 $m$ 分鐘（已知上界 $0 \le m \le B - 1$，且 $B \gg k$），搭電梯上 $k$ 樓固定花 1 分鐘，總耗時 $m + 1$。預知未來的先知（seer）策略為 $t(m) = \min(m + 1, k)$（PDF p.1027–1029）。

| 線上策略 | 耗時函數 | 最壞發生於 | 競爭比 | 評價 |
|---|---|---|---|---|
| 永遠走樓梯 | $k$ | $m = 0$（電梯立刻到，$t(0)=1$） | $k$ | 與樓層 $k$ 成正比 |
| 永遠等電梯 | $m + 1$ | $m = B - 1$（$t(B-1)=k$） | $B / k$ | 與上界 $B$ 成正比 |
| **先等 $k$ 分鐘，未到改走樓梯** | $m \le k-1: m+1$<br>$m \ge k: 2k$ | $m \ge k$（先等 $k$ 再爬 $k$，$t(m)=k$） | **$2$** | 與 $k, B$ 完全無關 |

> **原文引用（PDF p.1029）**
> "This example illustrates a common philosophy in online algorithms: we want an algorithm that guards against any possible worst case. Initially, waiting for the elevator guards against the case when the elevator arrives quickly, but eventually switching to the stairs guards against the case when the elevator takes a long time to arrive."

**要記住的觀點**：線上演算法的核心哲學是「兩邊避險」——前期觀望防備極佳情況，達門檻果斷轉向防備極端最壞情況，即可將競爭比鎖死在常數。

---

## 重點 3：維護搜尋串列與 `MOVE-TO-FRONT`（27.2）

在以串鏈法（chaining，§11.2）處理碰撞的雜湊表中，每個槽位都是一條鏈結串列，重排元素可顯著加速搜尋。成本模型（PDF p.1031–1032）：對含 $n$ 個元素的雙向鏈結串列 $L$，搜尋位於第 $r_L(x)$ 格的 $x$ 成本為 $r_L(x)$；只能透過**相鄰元素交換（swap）**重排，每次交換成本 $1$。線上演算法 **`MOVE-TO-FRONT(L, x)`** 搜尋到 $x$ 後，以 $r_L(x) - 1$ 次相鄰交換將其搬至前端，單次總成本為 $2r_L(x) - 1$。

**Theorem 27.1（PDF p.1035–1037）**：`MOVE-TO-FRONT` 具有競爭比 **4（4-competitive）**。

**證明關鍵一步（勢能法 × 反序數，PDF p.1033–1037）**：
- 令 $L_M^i, L_F^i$ 分別為第 $i$ 次搜尋後 `MOVE-TO-FRONT` 與最佳離線演算法 `FORESEE` 的串列，定義兩串列間的**反序數（inversion count）** $I(L, L')$ 為相對順序相反的元素對數。任何一次相鄰交換皆使 $I(L, L')$ 恰好 $+1$ 或 $-1$。
- 設勢能函數 $\Phi_i = 2 I(L_M^i, L_F^i)$（直覺：每個反序代表未來可能多付 1 搜尋＋1 交換）；兩者同起點故 $\Phi_0 = 0$ 且恆有 $\Phi_i \ge 0$。
- 搜尋 $x$ 前將其餘元素分為三集：$BB$（兩串列皆在 $x$ 前）、$BA$（只在 $L_M$ 於 $x$ 前）、$AB$（只在 $L_F$ 於 $x$ 前）。則 MTF 實際成本 $c_i^M = 2(|BB|+|BA|) + 1$，而 `FORESEE` 成本 $c_i^F = |BB| + |AB| + 1 + t_i$（$t_i$ 為其未知的交換次數）。
- MTF 將 $x$ 移至前端時，跨過每個 $BB$ 反序 $+1$、跨過每個 $BA$ 反序 $-1$，勢能變化 $2(|BB| - |BA|)$；`FORESEE` 的 $t_i$ 次交換至多使勢能 $+2t_i$。故第 $i$ 步攤還成本：
  $$\hat{c}_i^M = c_i^M + \Phi_i - \Phi_{i-1} \le [2|BB| + 2|BA| + 1] + 2(|BB| - |BA|) + 2t_i = 4|BB| + 1 + 2t_i \le 4 c_i^F$$
- **$2|BA|$ 被勢能下降完全抵銷**！加總 $m$ 步並由 $\Phi_m \ge \Phi_0 = 0$，即證總實際成本 $\le 4 \sum c_i^F$。（若移至前端免交換費，Ex. 27.2-4 改以 $\Phi_i = I(L_M^i, L_F^i)$ 可證 2-competitive。）

> **原文引用（PDF p.1037）**
> "Isn’t it amazing that we can compare MOVE-TO-FRONT with the optimal algorithm FORESEE when we have no idea of the swaps that FORESEE makes? We were able to relate the performance of MOVE-TO-FRONT to the optimal algorithm by capturing how particular properties (swaps in this case) must evolve relative to the optimal algorithm, without actually knowing the optimal algorithm."

**要記住的觀點**：即使完全不知道離線最佳解怎麼交換，只要把「兩者狀態差異（反序數）」寫進勢能函數，就能精準對消未知項。

---

## 重點 4：確定性線上快取：無界策略、LRU 上界與 $\Omega(k)$ 下界（27.3.1）

延續 §15.4 的快取問題（容量 $k$、$n > k$ 次請求且含至少 $k$ 個相異區塊、不預取 prefetching、初始為空），線上策略只差在快取滿時淘汰哪塊：**FIFO**（最早進入）、**LIFO**（最晚進入）、**LRU**（最久未使用）、**LFU**（存取次數最少）（PDF p.1039–1040）。

- **Theorem 27.2（LIFO 為無界 $\Theta(n/k)$，PDF p.1041–1042）**：構造 $1, 2, \dots, k, k+1, k, k+1, \dots$，LIFO 步步 miss（共 $n$ 次）；離線在 $k+1$ 進來時淘汰非 $k$ 區塊，總共只 miss $k+1$ 次，故下界 $\Omega(n/k)$；又任何演算法至多 $n$ 次 miss 且至少 $k$ 次 miss，故上界 $O(n/k)$。隨 $n$ 成長稱為**無界（unbounded）**；Ex. 27.3-2 顯示 **LFU** 同為 $\Theta(n/k)$。*(註：p.1039 引言簡稱將看到 $\Theta(n)$ 演算法，正文 Theorem 27.2 精確界為 $\Theta(n/k)$。)*
- **Theorem 27.3（LRU 為 $O(k)$，PDF p.1042–1043）**：將序列切成 **epochs（時期）**——Epoch 1 自首個請求起；Epoch $i$ 自上段開頭算起的第 $k+1$ 個相異區塊起。每段內每個區塊僅**首次出現**可能 miss（後續必為最近 $k$ 塊而 hit），故 LRU 每段至多 $k$ 次 miss；而離線最佳解在每段**首個請求**必 miss（距上次存取已隔 $k$ 個其他區塊），故每段至少 1 次 miss，競爭比 $O(k)$。（Ex. 27.3-3：FIFO 亦為 $O(k)$。）
- **Theorem 27.4（所有確定性演算法下界 $\Omega(k)$，PDF p.1043–1044）**：只用 $\{1, \dots, k+1\}$，前 $k$ 步填滿後，**敵手（adversary）**每步專挑「線上演算法剛淘汰的區塊」請求，使線上 miss $n$ 次；離線最佳解 **furthest-in-future**（§15.4）每淘汰一塊至少未來 $k$ 步不會再被請求，總 miss $\le k + n/k$。當 $n \ge k^2$ 時比值 $\ge \frac{n}{k + n/k} \ge k/2 = \Omega(k)$。

> **原文引用（PDF p.1043）**
> "We could show lower bounds of Ω(k) on LRU and FIFO, but in fact, we can make a much stronger statement: any deterministic online caching algorithm must have a competitive ratio of Ω(k). The proof relies on an adversary who knows the online algorithm being used and can tailor the future requests to cause the online algorithm to incur more cache misses than the optimal offline algorithm."

**要記住的觀點**：LRU／FIFO 已達確定性演算法理論極限 $\Theta(k)$，但只要演算法是確定性的，敵手就能完全預測其快取狀態並逼出 $\Omega(k)$。

---

## 重點 5：敵手模型與 `RANDOMIZED-MARKING` 演算法（27.3.2）

要突破 $\Omega(k)$ 高牆必須引入隨機化，並明確定義敵手的能力（PDF p.1045–1047）：
- **Oblivious adversary（無知敵手）**：知道演算法與機率分佈，但**不知道演算法實際抽出的隨機選擇**（等同事前固定輸入序列），是隨機線上分析的標準模型。
- **Nonoblivious adversary（知情敵手）**：每步都看得到演算法的隨機結果，幾乎可把隨機演算法當確定性演算法針對，大幅削弱隨機威力。
- **期望競爭比（expected competitive ratio）**：對所有輸入 $I$ 滿足 $E[A(I)] \le c \cdot F(I)$（期望取自 $A$ 的隨機選擇）。

`MARKING` 用每塊 1-bit 的 `mark` 近似 LRU（「最近用過」）；確定性 `MARKING` 仍為 $\Theta(k)$（Ex. 27.3-4），但改成**均勻隨機淘汰未標記區塊**即得 `RANDOMIZED-MARKING`（PDF p.1046）：

```text
RANDOMIZED-MARKING(b)
1  if block b resides in the cache
2      b.mark = 1
3  else
4      if all blocks b' in the cache have b'.mark = 1
5          unmark all blocks b' in the cache, setting b'.mark = 0
6      select an unmarked block u with u.mark = 0 uniformly at random
7      evict block u
8      place block b into the cache
9      b.mark = 1
```

> **原文引用（PDF p.1045）**
> "With randomization, we must ask whether the adversary also knows the random choices made by the online algorithm. An adversary who does not know the random choices is oblivious, and an adversary who knows the random choices is nonoblivious."

> **原文引用（PDF p.1047）**
> "The key to the improved competitive ratio is that the adversary cannot always make a request for a block that is not in the cache, since an oblivious adversary does not know which blocks are in the cache."

---

## 重點 6：`RANDOMIZED-MARKING` 的 $O(\lg k)$ 證明直覺（27.3.2）

**Theorem 27.5（PDF p.1047–1054）**：對抗無知敵手，`RANDOMIZED-MARKING` 的期望競爭比為 **$O(\lg k)$**（較確定性 $\Omega(k)$ 指數級改善）。

![線上快取的 Epoch 分段分析與競爭比躍遷](images/ch27-online-caching-epochs.png)

每次執行第 5 行全部清零即開啟新 **epoch**（與 Theorem 27.3 分段完全等價）。因為同段內重複請求必 hit，每段只需看 $k$ 個相異區塊的首次請求（末段不足可補虛擬項），分為 **$r_i \ge 1$ 個 New（上段未出現，必 miss）**與 **$k - r_i$ 個 Old（上段已出現，機率 miss）**。證明緊扣三步（PDF p.1047–1054）：

1. **抽球引理（Lemma 27.6）**：袋中有 $x - 1$ 藍球、$y$ 白球、$1$ 紅球，隨機抽至累積 $m \le x$ 顆藍／紅球為止（白球擱置不影響機率），由伸縮積（telescoping product）得抽中紅球機率恰為 $m / x$。
2. **線上期望上界（單一 Epoch $i$）**：考慮第 $j$ 個 Old 請求，其前有 $n_{ij} \le r_i$ 個 New 與 $o_{ij} = j - 1$ 個 Old 請求。無論前面的 Old 請求是否觸發淘汰，皆等同有 $o_{ij}$ 顆白球排除在外，套用 Lemma 27.6（$x = k - o_{ij}, m = n_{ij}$）得其 miss 機率恰為 $\frac{n_{ij}}{k - j + 1} \le \frac{r_i}{k - j + 1}$。以指示隨機變數（§5.2）加總全部 New 與 Old 請求：
   $$E[X_i] \le r_i + \sum_{j=1}^{k-r_i} \frac{r_i}{k - j + 1} \le r_i H_k \implies E[X] \le H_k \sum_{i=1}^p r_i$$
3. **離線最佳下界（必須合併連續兩段！）**：單看一段離線可能 0 miss；但合併連續兩段 $i - 1$ 與 $i$，共有 $k + r_i$ 個相異區塊，故 $m_{i-1} + m_i \ge r_i$。加上初始空快取 $m_1 = r_1$ 跨所有段加總，得離線總失誤 $\sum_{i=1}^p m_i \ge \frac{1}{2} \sum_{i=1}^p r_i$。兩式相除消去 $\sum r_i$，期望競爭比至多 **$2H_k = O(\lg k)$**。

**要記住的觀點**：隨機化讓每個 Old 區塊的失誤率隨剩餘未標記空間依調和級數收斂，而「跨兩段配對」則繞過了離線快取內容未知的難題。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 27 章 *Chapter Notes*（PDF p.1058–1059）指出：經典線上演算法綜述見 Borodin & El-Yaniv、Fiat & Woeginger 及 Albers。§27.2 的 `MOVE-TO-FRONT` 與 §27.3 的快取競爭分析皆源自 **Sleator 與 Tarjan** 早期在攤還分析上的奠基工作；`RANDOMIZED-MARKING` 則由 **Fiat 等人**提出與分析（另有 Young 綜述快取與分頁、Buchbinder & Naor 綜述原始－對偶線上演算法）。作者也延伸介紹兩個以不同名稱發展的線上演算法分支：
- **動態圖演算法（Dynamic graph algorithms）**：圖的點、邊或權重逐步增刪修改時，不必重算即可維護 MST、最短路徑、連通性或匹配（首篇論文歸功於 Even & Shiloach）。
- **串流演算法（Streaming algorithms）**：資料龐大到無法全數存下（如圖僅允許 $O(n)$ 空間或 $n$ 個數僅允許 $O(\lg n)$ 空間），同時以**資料掃描次數（passes）**與執行時間衡量效率。

> **原文引用（PDF p.1058）**
> "The move-to-front heuristic from Section 27.2 was analyzed by Sleator and Tarjan [416, 417] as part of their early work on amortized analysis. This rule works quite well in practice."

> **原文引用（PDF p.1058）**
> "Competitive analysis of online caching also originated with Sleator and Tarjan [417]. The randomized marking algorithm was proposed and analyzed by Fiat et al. [141]."

---

## 精選習題／思考題

- **Exercise 27.1-2（滑雪租買問題 Ski-rental）**（PDF p.1030）：租雪板每日 $r$ 元、買斷 $b$ 元（$b > r$），在不知總滑雪天數下設計 2-competitive 演算法（等電梯問題的經典等價變體）。
- **Exercise 27.2-3**（PDF p.1038）：若改以「歷史存取頻率遞減」排序鏈結串列，它是否是 $O(1)$-competitive？（檢驗歷史頻率無法適應局部性驟變的盲點。）
- **Exercise 27.3-5（$l$-lookahead 快取）**（PDF p.1055）：證明即使確定性快取演算法能預看未來常數 $l$ 步請求，其競爭比下界依然是 $\Omega(k)$。
- **Problem 27-1（Cow-path problem）**（PDF p.1055–1056）：在長步道上遺失書本且不知方向與距離 $x \ge 1$，設計左右交替倍增探索的常數競爭比演算法。
- **Problem 27-2（Online scheduling to minimize average completion time）**（PDF p.1056–1058）：單機不可搶占（nonpreemptive）排程離線已屬 NP-hard，透過先線上模擬可搶占 **SRPT** 並依其完成順序非搶占排程，證明可達 2-competitive。

---

## 我的整理：本章帶走的 4 句話

1. **競爭比是未知未來的安全網**：將線上演算法與預知未來的離線最佳解取最壞比值；透過「對沖下注」（等電梯門檻切換）可避免極端輸入造成的崩潰。
2. **勢能法能對抗未知的離線最佳解**：`MOVE-TO-FRONT` 用兩串列反序數作勢能 $\Phi_i = 2I(L_M^i, L_F^i)$，直接消去未知操作細節證出 4-competitive。
3. **確定性快取有 $\Omega(k)$ 的理論高牆**：LIFO／LFU 隨輸入長度 $n$ 退化至無界 $\Theta(n/k)$；LRU／FIFO 雖用 epoch 分段證出最優確定性界 $\Theta(k)$，卻無法逃過敵手專挑剛淘汰者的 $\Omega(k)$ 下界。
4. **隨機化對抗無知敵手能指數破牆**：`RANDOMIZED-MARKING` 隨機淘汰未標記區塊，配合抽球引理、調和級數 $H_k$ 與連續兩段離線下界，將快取期望競爭比從 $\Omega(k)$ 大降至 $O(\lg k)$。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.5 Probabilistic Analysis](ch05-probabilistic-analysis.md)（指示隨機變數）+ [Ch.10 Elementary Data Structures](ch10-elementary-data-structures.md)（雙向鏈結串列）+ [Ch.11 Hash Tables](ch11-hash-tables.md)（串鏈法應用與敵手概念）+ [Ch.15 Greedy Algorithms](ch15-greedy-algorithms.md)（§15.4 離線快取 furthest-in-future 與 Problem 15-2 排程）+ [Ch.16 Amortized Analysis](ch16-amortized-analysis.md)（勢能法）→ **本章 `Ch.27 Online Algorithms`** → [Ch.31 Number-Theoretic Algorithms](ch31-number-theoretic-algorithms.md)（隨機與敵手思想）+ [Ch.34 NP-Completeness](ch34-np-completeness.md)（Problem 27-2 離線排程之 NP-hardness）+ [Ch.35 Approximation Algorithms](ch35-approximation-algorithms.md)（同樣以最壞最佳解比值評估演算法品質）。
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
