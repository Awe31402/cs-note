# 第 15 章：Greedy Algorithms（貪婪演算法）

> 對應原書 PDF p.552–592｜**完整版**

## 這章在幹嘛

解最佳化問題（optimization problems）時，第 14 章的動態規劃（Dynamic Programming）會通盤考量所有子問題的解再做決策；但對許多問題而言，DP 其實「殺雞用牛刀」——只要每一步都做當下看起來最好的局部選擇（locally optimal choice），就能直接拼出全域最優解。這就是 **Greedy Algorithm（貪婪演算法）**。

整章由淺入深走過四個階段，同時教會你「如何設計」與「如何證明貪心真的對」：

1. **活動選擇問題（15.1）**：先從 DP 轉移式出發，再透過 **Theorem 15.1** 發現只需做單一貪心選擇，最終把遞迴版改寫成 $\Theta(n)$ 的迭代演算法
2. **貪婪策略核心要素（15.2）**：歸納兩大判準——**Greedy-Choice Property（貪心選擇性質）** 與 **Optimal Substructure（最優子結構）**，並用「0-1 背包 vs. 分數背包」畫出貪心與 DP 的分水嶺
3. **Huffman Codes（15.3）**：以無前綴變長編碼實踐無失真資料壓縮，搭配 min-heap 在 $O(n \lg n)$ 建樹，完整示範「交換論證 + 反證法」的嚴謹證明
4. **離線快取 Offline Caching（15.4）**：CLRS 第 4 版代表性新章節，證明 **Furthest-in-Future（最遠未來驅逐策略）** 能最小化 cache misses，為第 27 章線上演算法立下理論基準線

---

## 重點 1：貪婪演算法的定位與全書版圖（導論）

最佳化問題通常由一連串決策步驟組成。動態規劃會在每個步驟評估多個子問題的結果，而貪婪演算法則採取最果斷的策略——**每一步只選眼下最好的**，期待局部最優能直接導向全域最優（PDF p.552）：

> **原文引用（PDF p.552）**
> "For many optimization problems, using dynamic programming to determine the best choices is overkill, and simpler, more efficient algorithms will do. A greedy algorithm always makes the choice that looks best at the moment. That is, it makes a locally optimal choice in the hope that this choice leads to a globally optimal solution."

作者在開篇就打下兩個重要預防針（PDF p.552–553）：
- **貪心不是萬靈丹**：它不保證對每個最佳化問題都產出最優解，因此**正確性證明**比寫出程式更關鍵。
- **前置與全書延伸**：閱讀本章前應先讀第 14 章（特別是 14.3 節）；後續章節中的 **Minimum Spanning Trees（第 21 章）**、**Dijkstra 最短路徑（22.3 節）** 與 **Greedy Set-Covering（35.3 節）**，本質上都是貪婪法的經典應用。

**要記住的觀點**：貪心法是比 DP 更輕量、更快的設計典範，但因為「選了不回頭」，每用一次都必須有嚴格的數學根據。

---

## 重點 2：Activity-Selection Problem——從 DP 遞迴式走向單一貪心選擇（15.1）

**活動選擇問題（Activity-Selection Problem）**：有 $n$ 個活動 $S = \{a_1, a_2, \dots, a_n\}$ 競爭同一間會議室（一次只能辦一場）。每個活動 $a_i$ 佔用半開區間 $[s_i, f_i)$（$0 \le s_i < f_i < \infty$）；兩活動 $a_i, a_j$ **相容（compatible）** 意指區間不重疊（$s_i \ge f_j$ 或 $s_j \ge f_i$）。目標是選出**個數最多**的兩兩相容活動子集（PDF p.553）。

先假設活動已依**結束時間單調遞增**排好序（式 15.1）：

$$f_1 \le f_2 \le \dots \le f_n$$

以原書 Fig. 15.1 的 11 個活動為例：`{a3, a9, a11}` 雖然相容卻不是最大；最大子集有 4 個活動，例如 `{a1, a4, a8, a11}` 與 `{a2, a4, a9, a11}`（PDF p.553–554）。

### 先看 DP 視角：最優子結構（PDF p.554–555）
令 $S_{ij}$ 表示「在 $a_i$ 結束後開始、且在 $a_j$ 開始前結束」的活動集合。若 $S_{ij}$ 的最優解 $A_{ij}$ 包含某活動 $a_k$，問題會被切為兩個子問題 $S_{ik}$ 與 $S_{kj}$，且由標準 **cut-and-paste（剪貼論證）** 可知 $A_{ik}$ 與 $A_{kj}$ 必分別是兩子問題的最優解。令 $c[i, j]$ 為 $S_{ij}$ 的最優解大小，即得 DP 轉移式（式 15.2）：

$$c[i, j] = \begin{cases} 0 & \text{if } S_{ij} = \emptyset \\ \max_{a_k \in S_{ij}} \{ c[i, k] + c[k, j] + 1 \} & \text{if } S_{ij} \ne \emptyset \end{cases}$$

### 關鍵轉折：做出貪心選擇，子問題從 2 個縮為 1 個（PDF p.556）
DP 之所以慢，是因為不知道該選哪個 $a_k$，只好把 $S_{ij}$ 裡每個候選都試一遍。但直覺告訴我們：**選「最早結束」的活動 $a_1$**，能把會議室最早空出來留給後面的活動：

> **原文引用（PDF p.556）**
> "Intuition suggests that you should choose an activity that leaves the resource available for as many other activities as possible. Of the activities you end up choosing, one of them must be the first one to finish. Intuition says, therefore, choose the activity in S with the earliest finish time, since that leaves the resource available for as many of the activities that follow it as possible."

而且因為 $s_1 < f_1$ 且 $f_1$ 已是全部活動中最早的結束時間，**不可能有任何活動在 $s_1$ 之前結束**——選了 $a_1$ 之後，左側子問題永遠是空的，只剩下**唯一一個子問題** $S_1 = \{a_i \in S : s_i \ge f_1\}$！

**要記住的觀點**：選「最早結束」的活動不只直覺合理，更把雙邊切分 $S_{ij}$ 簡化成單邊縮減 $S_k$，直接省去遍歷所有分割點的 DP 開銷。

---

## 重點 3：Theorem 15.1 交換證明與遞迴／迭代實作（15.1）

直覺仍需證明：**最早結束的活動 $a_m$，是否一定存在於某個最優解中？**

- **Theorem 15.1（PDF p.557）**：對任意非空子問題 $S_k$，令 $a_m$ 為其中最早結束的活動，則 $a_m$ 必包含於 $S_k$ 的某個最大相容子集中。
- **證明核心一步（交換論證）**：任取 $S_k$ 的一個最優解 $A_k$，令 $a_j$ 為 $A_k$ 中最早結束的活動。若 $a_j = a_m$ 則已證畢；若 $a_j \ne a_m$，則構造 $A'_k = (A_k - \{a_j\}) \cup \{a_m\}$。因為 $a_m$ 結束時間 $f_m \le f_j$，而 $A_k$ 裡其餘活動都在 $f_j$ 之後才開始，換成 $a_m$ 絕不會產生重疊，且 $|A'_k| = |A_k|$——因此 $A'_k$ 也是最優解，且包含 $a_m$！

這揭示了貪心與 DP 在執行方向上的根本差異（PDF p.557）：

> **原文引用（PDF p.557）**
> "Greedy algorithms typically have this top-down design: make a choice and then solve a subproblem, rather than the bottom-up technique of solving subproblems before making a choice."

### 遞迴版與迭代版偽代碼（PDF p.558, 561）
遞迴版引入虛擬活動 $a_0$（$f_0 = 0$，使 $S_0 = S$），從 `RECURSIVE-ACTIVITY-SELECTOR(s, f, 0, n)` 啟動；因為它幾乎是**尾遞迴（tail recursive）**，可以直接改寫成無遞迴開銷的迭代版：

```text
RECURSIVE-ACTIVITY-SELECTOR(s, f, k, n)
1  m = k + 1
2  while m <= n and s[m] < f[k]       // 找 S_k 中第一個結束（相容）的活動
3      m = m + 1
4  if m <= n
5      return {a_m} ∪ RECURSIVE-ACTIVITY-SELECTOR(s, f, m, n)
6  else return ∅

GREEDY-ACTIVITY-SELECTOR(s, f, n)
1  A = {a_1}
2  k = 1
3  for m = 2 to n
4      if s[m] >= f[k]                // a_m 是否落在 S_k 中？
5          A = A ∪ {a_m}
6          k = m
7  return A
```

- **為何只比對最後加入的 $f_k$ 就夠了？** 因輸入已按結束時間遞增排序，滿足式 (15.3)：$f_k = \max\{f_i : a_i \in A\}$，只要 $s_m \ge f_k$ 就保證與 $A$ 中所有已選活動相容。
- **時間複雜度**：若已排序，兩版本對每個活動都只檢查一次，時間皆為 **$\Theta(n)$**；若未排序則需先花 $O(n \lg n)$ 依結束時間排序（PDF p.558–559, 562）。

> **原書文字勘誤備註**：PDF p.561–562 內文呼叫迭代版時寫作 `GREEDY-ACTIVITY-SELECTOR(s, f)`，漏列了偽代碼定義（p.561）中的第三個參數 `n`。

**要記住的觀點**：交換論證的威力在於「不必證明貪心解是唯一最優，只要證明把任意最優解的第一步換成貪心選擇後不會變差」即可。

---

## 重點 4：貪婪策略的兩大支柱與三步設計流程（15.2）

雖然「幾乎每個貪心演算法背後，都藏著一個較笨重的 DP 解」（PDF p.565），但實戰中不必每次都先寫雙指標 DP。CLRS 給出直接設計貪心演算法的**標準三步驟**（PDF p.564）：

1. **單一子問題塑模**：把最佳化問題寫成「做一個選擇後，只剩一個子問題待解」。
2. **證明貪心選擇安全**：證明原問題必存在某個最優解包含該貪心選擇。
3. **展示最優子結構**：證明「已做的貪心選擇 + 剩餘子問題的最優解」等於原問題的最優解（隱含數學歸納法）。

背後支撐這套流程的是**兩大核心性質**（PDF p.565–566）：

- **Greedy-Choice Property（貪心選擇性質）**：只需看當前狀態就能做出局部最優選擇，**不必先解子問題**，也不依賴未來的選擇。實作上常透過**預排序**或**優先佇列（priority queue）**加速挑選。
- **Optimal Substructure（最優子結構）**：整體最優解必內含子問題的最優解（與 DP 共享的性質，但貪心只需對「做完貪心選擇後剩下的單一子問題」論證即可）。

> **原文引用（PDF p.565）**
> "In a greedy algorithm, you make whatever choice seems best at the moment and then solve the subproblem that remains. The choice made by a greedy algorithm may depend on choices so far, but it cannot depend on any future choices or on the solutions to subproblems. Thus, unlike dynamic programming, which solves the subproblems before making the first choice, a greedy algorithm makes its first choice before solving any subproblems."

| 比較維度 | 貪婪演算法（Greedy） | 動態規劃（Dynamic Programming） |
|---|---|---|
| **決策依據** | 只看當前與過去選擇，不看子問題結果 | 必須先解出子問題，再比較決定當前選擇 |
| **推進方向** | 通常 **Top-Down**（先選，再縮減為單一子問題） | 通常 **Bottom-Up**（或 Top-Down 搭配 memoization） |
| **必備性質** | Optimal Substructure + **Greedy-Choice Property** | Optimal Substructure + Overlapping Subproblems |

**要記住的觀點**：最優子結構是 DP 與貪心的公約數；真正決定能不能用貪心的分水嶺，在於「是否不需要看子問題答案就能安心下決定」（貪心選擇性質）。

---

## 重點 5：Greedy vs. DP 的經典試金石——0-1 背包與分數背包（15.2）

為了防止「該用貪心卻寫 DP」或「該用 DP 卻誤用貪心」，CLRS 用同一情境的兩個變體做對照（PDF p.567–569）：

- **0-1 Knapsack Problem（0-1 背包）**：小偷背包限重 $W$ 磅，第 $i$ 件物品重 $w_i$ 磅、值 $v_i$ 元（皆整數）。每件物品像**金條（gold ingot）**，只能「整件拿（1）或不拿（0）」。
- **Fractional Knapsack Problem（分數背包）**：條件相同，但每件物品像**金粉（gold dust）**，可以拿取任意比例。

兩者都具備**最優子結構**：拿走整件（或重量 $w$ 的）物品 $j$ 後，剩下重量 $W - w_j$（或 $W - w$）必是剩餘物品的最優裝法。但貪心策略（依**單位價值 $v_i / w_i$** 由高到低拿取）只對分數背包有效（排序後 $O(n \lg n)$；★ Exercise 15.2-6 更可優化至 $O(n)$），對 0-1 背包卻會失敗！

![貪心與動態規劃的分水嶺：0-1 背包 vs. 分數背包（CLRS Fig. 15.3）](images/ch15-knapsack-greedy-vs-dp.png)

書中 Fig. 15.3 的反例（$W = 50$ lb）：物品 1（10 lb, $60 → $6/lb）、物品 2（20 lb, $100 → $5/lb）、物品 3（30 lb, $120 → $4/lb）。在 0-1 背包裡，拿了單位價值最高的物品 1 反而害背包裝不滿，兩種方案（$160 與 $180）都輸給「捨棄物品 1、改拿物品 2+3」（$220）：

> **原文引用（PDF p.568）**
> "Taking item 1 doesn't work in the 0-1 problem, because the thief is unable to fill the knapsack to capacity, and the empty space lowers the effective value per pound of the load. In the 0-1 problem, when you consider whether to include an item in the knapsack, you must compare the solution to the subproblem that includes the item with the solution to the subproblem that excludes the item before you can make the choice."

**要記住的觀點**：能否「切分填滿不留空洞」決定了單位價值貪心是否成立——0-1 背包因無法預測空洞代價，必須同時比較「選與不選」兩個子問題，落入重疊子問題與 DP（$O(nW)$）的領域。

---

## 重點 6：Huffman Codes 與 Prefix-Free Code 的樹狀表示（15.3）

**Huffman Coding（霍夫曼編碼）** 利用字元出現頻率做資料壓縮，實務上常省下 **20% 至 90%** 空間（PDF p.570–571）。以 100,000 字元、6 種字母 `a–f` 的檔案為例（Fig. 15.4）：

| 字元 | `a` | `b` | `c` | `d` | `e` | `f` | 總位元數 |
|---|---|---|---|---|---|---|---|
| **Frequency（千次）** | 45 | 13 | 12 | 16 | 9 | 5 | 100,000 字元 |
| **Fixed-length codeword（定長碼）** | `000` | `001` | `010` | `011` | `100` | `101` | 300,000 bits |
| **Variable-length codeword（變長碼）** | `0` | `101` | `100` | `111` | `1101` | `1100` | **224,000 bits（省 ~25%）** |

為了讓變長碼**解碼無歧義**，我們限制採用 **Prefix-Free Code（無前綴碼）**——沒有任何碼字是另一個碼字的前綴。如此解碼時從位元串開頭掃描，永遠能唯一辨認第一個字元（如 `100011001101` 唯一切為 `100·0·1100·1101` → `cafe`）：

> **原文引用（PDF p.572）**
> "We consider here only codes in which no codeword is also a prefix of some other codeword. Such codes are called prefix-free codes. Although we won't prove it here, a prefix-free code can always achieve the optimal data compression among any character code, and so we suffer no loss of generality by restricting our attention to prefix-free codes."

### 用 Full Binary Tree 表示前綴碼與定義樹成本（PDF p.572–573）
將每個字元放在二元樹的**葉節點**（往左走標 `0`、往右走標 `1`；注意它**不是 BST**，葉節點不需排序，內部節點不存字元）。最優前綴碼對應的樹必為 **Full Binary Tree（每個非葉節點皆恰好有 2 個子節點）**，因此若字母表為 $C$（所有頻率為正），最優樹必有 $|C|$ 個葉節點與 $|C| - 1$ 個內部節點：

> **原文引用（PDF p.573）**
> "An optimal code for a file is always represented by a full binary tree, in which every nonleaf node has two children (see Exercise 15.3-2)."

令 $c.\text{freq}$ 為字元 $c$ 的頻率、$d_T(c)$ 為 $c$ 在樹 $T$ 中的深度（即碼字長度），整份檔案的編碼總位元數（樹的成本，式 15.4）為：

$$B(T) = \sum_{c \in C} c.\text{freq} \cdot d_T(c)$$

**要記住的觀點**：把字元限制在葉節點就天然保證無前綴性；任何非滿（只有單子）的內部節點都能把子節點往上提一格來降成本，故最優編碼樹必是 Full Binary Tree。

---

## 重點 7：`HUFFMAN(C)` 演算法與 $O(n \lg n)$ 複雜度（15.3）

`HUFFMAN(C)` 採**由下而上（bottom-up）**建樹：一開始將 $|C| = n$ 個字元葉節點放進以 `freq` 為鍵值的 **Min-Priority Queue $Q$**，反覆執行 $n - 1$ 次「取出最小兩個節點 → 合併成新節點（頻率相加）→ 放回佇列」，最後剩下的唯一節點即為樹根（PDF p.574–576）：

```text
HUFFMAN(C)
 1  n = |C|
 2  Q = C
 3  for i = 1 to n - 1
 4      allocate a new node z
 5      x = EXTRACT-MIN(Q)
 6      y = EXTRACT-MIN(Q)
 7      z.left = x
 8      z.right = y
 9      z.freq = x.freq + y.freq
10      INSERT(Q, z)
11  return EXTRACT-MIN(Q)   // 佇列中最後剩下的唯一節點即為樹根
```

（將 `x, y` 互換作為左右子節點會得到不同碼字，但總成本完全相同。）

### 為什麼是 $O(n \lg n)$？（PDF p.576）
以第 6 章的 **Binary Min-Heap** 實作 $Q$：

> **原文引用（PDF p.576）**
> "For a set C of n characters, the BUILD-MIN-HEAP procedure discussed in Section 6.3 can initialize Q in line 2 in O(n) time. The for loop in lines 3–10 executes exactly n − 1 times, and since each heap operation runs in O(lg n) time, the loop contributes O(n lg n) to the running time. Thus, the total running time of HUFFMAN on a set of n characters is O(n lg n)."

**要記住的觀點**：總編碼成本等於所有合併步驟的頻率總和（Exercise 15.3-4），因此每步挑兩個最小頻率合併，就是在做「當下代價最小」的貪心選擇。

---

## 重點 8：Huffman 演算法正確性證明——Lemma 15.2、15.3 與 Theorem 15.4（15.3）

CLRS 用兩個引理精準落實 15.2 節的兩大支柱，合併即得 **Theorem 15.4**（`HUFFMAN` 必產出最優前綴碼，PDF p.576–579）：

### 1. Lemma 15.2（Greedy-Choice Property，PDF p.576–578）
**定理**：設 $x, y \in C$ 是頻率最低的兩個字元，則必存在一個最優前綴碼，使 $x$ 與 $y$ 的碼字**等長且僅最後一個位元不同**（即在樹中為**最深層的兄弟葉節點**）。

> **原文引用（PDF p.576）**
> "The idea of the proof is to take the tree T representing an arbitrary optimal prefix-free code and modify it to make a tree representing another optimal prefix-free code such that the characters x and y appear as sibling leaves of maximum depth in the new tree. In such a tree, the codewords for x and y have the same length and differ only in the last bit."

**證明關鍵一步（兩次交換）**：
- 任取一棵最優樹 $T$，令 $a, b$ 為樹中最大深度的某對兄弟葉節點，不失一般性設 $a.\text{freq} \le b.\text{freq}$ 與 $x.\text{freq} \le y.\text{freq}$，故 $x.\text{freq} \le a.\text{freq}$ 且 $y.\text{freq} \le b.\text{freq}$。
- 若 $x.\text{freq} = b.\text{freq}$，四者頻率全相等（Exercise 15.3-1），結論顯然成立；否則 $x \ne b$，確保兩次交換互不干擾。
- 先交換 $a \leftrightarrow x$ 得 $T'$，再交換 $b \leftrightarrow y$ 得 $T''$。第一次交換的成本差為：

$$B(T) - B(T') = (a.\text{freq} - x.\text{freq})\bigl(d_T(a) - d_T(x)\bigr) \ge 0$$

  因為 $x$ 頻率最低（前括號 $\ge 0$）且 $a$ 深度最大（後括號 $\ge 0$），故 $B(T') \le B(T)$；同理 $B(T'') \le B(T') \le B(T)$。又 $T$ 已是最優樹，必有 $B(T'') = B(T)$，$T''$ 即為所求最優樹！

![Huffman 最優前綴碼樹與 Lemma 15.2 交換論證（CLRS Fig. 15.5–15.7）](images/ch15-huffman-tree-and-swap.png)

### 2. Lemma 15.3（Optimal Substructure，PDF p.578–579）
**定理**：將最低頻的 $x, y$ 合併成新字元 $z$（$z.\text{freq} = x.\text{freq} + y.\text{freq}$）構成縮小的字母表 $C' = (C - \{x, y\}) \cup \{z\}$。若 $T'$ 是 $C'$ 的最優樹，把 $T'$ 中的葉節點 $z$ 展開為內含子節點 $x, y$ 的內部節點所得之樹 $T$，必為 $C$ 的最優樹。

**證明關鍵一步（成本恆等式 + 反證法）**：
- 展開 $z$ 只讓 $x, y$ 深度各自多 1，其餘字元深度不變，因此精確滿足：
  $$B(T) = B(T') + x.\text{freq} + y.\text{freq}$$
- 若 $T$ 不是 $C$ 的最優樹，存在更優樹 $T''$ 使 $B(T'') < B(T)$；由 Lemma 15.2 可假設 $x, y$ 在 $T''$ 中互為兄弟。把 $T''$ 中 $x, y$ 的共同父節點縮回單一葉 $z$ 得 $T'''$，則 $B(T''') = B(T'') - x.\text{freq} - y.\text{freq} < B(T) - x.\text{freq} - y.\text{freq} = B(T')$，與「$T'$ 是 $C'$ 的最優樹」矛盾！

**要記住的觀點**：Lemma 15.2 告訴我們「先把最低頻兩個綁成最深手足絕不吃虧」，Lemma 15.3 告訴我們「綁完視為一個合併節點後，問題直接無損降階 $n \to n - 1$」。

---

## 重點 9：Offline Caching 問題建模與最優子結構（15.4）

**Offline Caching（離線快取）** 模擬快取（blocks，常見 32/64/128 bytes）或虛擬記憶體分頁（pages，常見 4096 bytes）的置換問題：程式依序發出 $n$ 次記憶體存取請求 $b_1, b_2, \dots, b_n$，快取初始為空、容量為 $k$ 個 blocks（PDF p.581–583）。

每次請求 $b_i$ 落入三種情境之一：
1. **Cache Hit**：$b_i$ 已在快取中，快取不變。
2. **Compulsory Miss（強制失誤）**：$b_i$ 不在快取且目前快取未滿（$< k$），直接放入（任何決策都無法避免）。
3. **Full-Cache Miss**：$b_i$ 不在快取且快取已滿（$= k$），必須**驅逐（evict）**一個既有 block 騰出空間。

目標是最小化總 cache misses。現實中快取多半是**線上問題（online）**，不知道未來請求；那為何要研究**預知完整請求序列**的離線版？CLRS 指出三個價值（PDF p.582–583）：
1. **實務確實存在**：例如把主記憶體當作磁碟／SSD 的快取，部分演算法會預先排定整批讀寫計畫。
2. **線上演算法的理論基準線（Baseline）**：用離線最優 miss 數衡量 LRU 等線上策略有多接近理想（第 27.3 節的主軸）。
3. **跨領域資源排程模型**：如管理 $k$ 位人員覆蓋已排程的 $n$ 場活動地點，最小化人員移動次數。

> **原文引用（PDF p.582）**
> "To solve this offline problem, you can use a greedy strategy called furthest-in-future, which chooses to evict the block in the cache whose next access in the request sequence comes furthest in the future."

> **原文引用（PDF p.583）**
> "Furthermore, we can use the number of cache misses produced by an optimal algorithm as a baseline for comparing how well online algorithms perform. We'll do just that in Section 27.3."

### 最優子結構與遞迴式（PDF p.583–584）
定義子問題 $(C, i)$：在請求 $b_i$ 到來瞬間、快取狀態為 $C$（$|C| \le k$）時，處理後續請求 $b_i, \dots, b_n$ 所需的最小 miss 數 $\text{miss}(C, i)$。令 $R_{C,i}$ 為處理 $b_i$ 後所有合法的新快取狀態集合（hit 時為 $\{C\}$；未滿 miss 為 $\{C \cup \{b_i\}\}$；已滿 miss 為 $\{(C - \{x\}) \cup \{b_i\} : x \in C\}$），由剪貼論證可得最優子結構與遞迴式：

$$\text{miss}(C, i) = \begin{cases} 0 & \text{if } i > n \\ \text{miss}(C, i + 1) & \text{if } i \le n \text{ and } b_i \in C \\ 1 + \min_{C' \in R_{C, i}} \text{miss}(C', i + 1) & \text{if } i \le n \text{ and } b_i \notin C \end{cases}$$

**要記住的觀點**：離線快取看似不切實際，實則是整個快取置換理論的黃金標尺——沒有它，就無法定量評估 LRU 等線上演算法的競爭比（competitive ratio）。

---

## 重點 10：Furthest-in-Future 與 Theorem 15.5 證明直覺（15.4）

**Furthest-in-Future** 策略在快取已滿且發生 miss 時，驅逐快取中**下一次被存取時間最遠**的 block $z = b_m$（若某 block 此後永不再出現，視為在虛擬尾端 $b_{n+1}$ 被存取並優先驅逐，PDF p.584–585）。

- **Theorem 15.5（貪心選擇性質，PDF p.584–589）**：對滿載且發生 miss 的子問題 $(C, i)$，驅逐最遠未來才會用到的 $z = b_m$ 必屬於某個最優解。

> **原文引用（PDF p.585）**
> "So now suppose that optimal solution S evicts some other block x when block bi is requested. We'll construct another solution S' to subproblem (C, i) which, upon the request for bi, evicts block z instead of x and induces no more cache misses than S does, so that S' is also optimal."

**證明直覺（四條同步追蹤不變量，PDF p.585–589）**：
這個交換論證比活動選擇與 Huffman 更精巧，因為兩組方案在後續步驟的**快取內容會出現分歧**。作者讓構造出的 $S'$ 一路「貼身模仿」最優解 $S$，直到 $b_m = z$ 被請求為止，同時維持四條性質：

1. **最多只差一格**：對 $j = i+1, \dots, m$，兩者共同快取 $D_j = C_{S,j} \cap C_{S',j}$ 至少有 $k - 1$ 個元素；若不同，必為 $C_{S,j} = D_j \cup \{z\}$ 與 $C_{S',j} = D_j \cup \{y\}$（$y \ne z$）。
   - 遇到兩者皆命中（$b_j \in D_j$）就同步不動；若 $S$ 發生 miss：
     - $S$ 若踢掉 $z$，則 $S'$ 要麼剛好命中 $y$、要麼踢掉 $y$，**兩快取瞬間合流相等**！
     - $S$ 若踢掉某個共同元素 $w \in D_j$，而 $S'$ 剛好命中 $y$，則差異元素就由 $y$ 換成 $w$（註：Exercise 15.4-3 指出這就是為何不能硬把 $y$ 鎖死為初始的 $x$）；若 $S'$ 也 miss，就跟著踢掉同一個 $w$。
2. **中段絕不吃虧**：在 $b_i, \dots, b_{m-1}$ 期間，只要 $S$ 是 hit，$S'$ 也必是 hit。
3. **終點強制合流**：到了請求 $b_m = z$ 之後（所有 $j > m$），若兩快取仍不同，$S'$ 趁機踢掉 $y$ 載入 $z$，使 $C_{S,m+1} = C_{S',m+1}$，之後 $S'$ 完全照抄 $S$。
4. **總 miss 數必不大於 $S$（關鍵反證）**：唯一怕吃虧的瞬間是在 $b_m = z$ 時「$S$ 命中、但 $S'$ 失誤」。作者反證：若前段 $b_{i+1}, \dots, b_{m-1}$ 從未出現過「$S$ 失誤、$S'$ 命中」來抵銷，那麼兩快取不但沒合流，差異元素也從沒換過——一路都是 $y = x$！但依 $z = b_m$「最遠未來」的定義，**$x$ 一定早在 $b_{i+1}, \dots, b_{m-1}$ 之間就被請求過**，那一次必然是「$S'$ 命中、$S$ 失誤」，矛盾！

**要記住的觀點**：Theorem 15.5 的精髓在於「延遲結帳」——$S'$ 在 $b_m$ 那一刻即便多吃一次 miss，也必定早在 $b_m$ 之前就靠留在快取裡的較近元素 $x$ 賺回一次 hit，整體只賺不賠。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 15 章末的 *Chapter Notes*（PDF p.592）梳理了本章各經典理論的歷史出處：

- **貪婪法理論起源**：更多貪婪演算法專論見 **Lawler** 與 **Papadimitriou & Steiglitz**；「greedy algorithm」一詞最早出現在組合最佳化文獻中，是 **Edmonds（1971）** 的論文。
- **活動選擇證明**：本章 15.1 節的正確性證明改編自 **Gavril**。
- **Huffman 編碼**：由 **Huffman（1952）** 發明；**Lelewer & Hirschberg（1987）** 綜述了當時主要的資料壓縮技術。
- **離線快取策略**：**Furthest-in-Future** 由 **Belady** 針對虛擬記憶體系統提出（學界常稱 Belady's Algorithm）；其他最優性證明可見 **Lee et al.** 與 **Van Roy** 的論文。

> **原文引用（PDF p.592）**
> "The greedy algorithm first appeared in the combinatorial optimization literature in a 1971 article by Edmonds [131]."

> **原文引用（PDF p.592）**
> "The furthest-in-future strategy was proposed by Belady [41], who suggested it for virtual-memory systems."

---

## 精選習題／思考題

- **Exercise 15.1-3**（PDF p.562）：針對活動選擇問題，分別舉反例戳破三種「看似有理卻是錯的」貪心準則：選持續時間最短、選與其他活動重疊最少、選開始時間最早。
- **Exercise 15.1-4 & 15.1-5**（PDF p.562–563）：比較兩個活動排程變形——15.1-4 用最少教室排完所有活動（**區間圖著色 interval-graph coloring**，可用貪心）；15.1-5 每個活動帶權重 $v_i$ 求最大總價值（退化為加權區間排程，須改用 DP 在多項式時間求解）。
- **★ Exercise 15.2-6**（PDF p.570）：不靠 $O(n \lg n)$ 排序，如何結合線性選擇把分數背包壓到 **$O(n)$** 時間？
- **Exercise 15.3-3 & 15.3-8**（PDF p.580–581）：當字元頻率是前 $n$ 個 Fibonacci 數時，Huffman 樹會長成什麼形狀（極度偏斜的線性退化樹）？以及用鴿籠原理證明「不存在對所有檔案都能嚴格縮短長度的無失真壓縮法」。
- **Problem 15-1（Coin changing）& Problem 15-2（Scheduling to minimize average completion time）**（PDF p.590–591）：探討哪些硬幣面額（美制硬幣、$c^k$ 次方）適合貪心找零、何時必須用 $O(nk)$ DP；以及最小化平均完成時間的排程（非搶佔式依最短處理時間 SPT、帶釋放時間的搶佔式依最短剩餘時間 SRPT）。

---

## 我的整理：本章帶走的 5 句話

1. **貪心與 DP 的真正分水嶺是「要不要先看子問題答案」**：兩者都有最優子結構，但貪心靠「貪心選擇性質」先做局部最優決策，直接把問題降成單一子問題。
2. **沒有證明，就別相信貪心直覺**：活動選擇中「最早開始／最短時間」全有反例，0-1 背包「高單位價值優先」也會因空洞翻車；想用貪心，先想交換論證能不能寫通。
3. **交換論證是證明貪心的萬用武器**：任取一個最優解，把它的某一步換成貪心選擇（或一路貼身追蹤直到合流），只要證明「結果不變差」，就證明了存在包含貪心選擇的最優解。
4. **Huffman 用 Min-Heap 實現最優無前綴碼**：反覆合併頻率最小的兩節點（$O(n \lg n)$），把低頻沉到最深、高頻留在淺層，最小化加權深度和 $B(T) = \sum c.\text{freq} \cdot d_T(c)$。
5. **Belady 的 Furthest-in-Future 是所有快取策略的理論天花板**：雖然現實系統只能「以過去推未來」（如 LRU），但離線最優解提供了衡量線上演算法效能的絕對基準。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.6 Heapsort（Min-Priority Queue）` + `Ch.9 Medians and Order Statistics（線性選擇，對應 ★ 15.2-6）` + `Ch.14 Dynamic Programming（Optimal Substructure）` → **本章 `Ch.15 Greedy Algorithms`** → `Ch.21 Minimum Spanning Trees（Kruskal / Prim）` + `Ch.22 Single-Source Shortest Paths（22.3 Dijkstra）` + `Ch.27 Online Algorithms（27.3 線上快取競爭分析）` + `Ch.35 Approximation Algorithms（35.3 Greedy Set-Covering）`
- **另一本書對應**：[Thareja 第 9 章 Trees（9.5 Huffman's Tree）](../thareja/ch09-trees.md)
  - **關鍵差異**：Thareja 將 Huffman 放在二元樹章節，從擴展二元樹路徑長恆等式 $L_E = L_I + 2n$ 切入，著重手動建樹與查表操作，**未證明最優性**；CLRS 則以貪婪演算法典範統整活動選擇、背包對比、Huffman 編碼與離線快取，完整給出貪心選擇性質與最優子結構的形式化證明，並明確分析 binary min-heap 的 $O(n \lg n)$ 複雜度。
- **本專案實作對應**：[29-greedy/README.md](../../29-greedy/README.md)（含 C 語言實作 `greedy.c` 與 `test_greedy.c`，涵蓋活動選擇、Huffman 編碼、分數背包與離線快取，並對照 CLRS 原書範例、枚舉／DP 基準與 5 題 LeetCode 題解）
