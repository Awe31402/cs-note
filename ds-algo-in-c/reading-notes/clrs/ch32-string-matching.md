# 第 32 章：String Matching（字串比對）

> 對應原書 PDF p.1234–1292｜**完整版**

## 這章在幹嘛

文字編輯器的「尋找」、DNA 序列搜尋、搜尋引擎都在做同一件事：給一段長度 $n$ 的**文字（text）** $T$ 與長度 $m$ 的**樣式（pattern）** $P$，找出 $P$ 在 $T$ 中**所有**出現的位置。本章用一條清楚的演進線串起五種解法：**暴力法**每個位移都從頭比（32.1）→ **Rabin-Karp** 把字串當數字、用模數雜湊快速排除不可能的位移（32.2）→ **有限自動機**把樣式預先編成狀態機，每個文字字元只看一次（32.3）→ **KMP** 把自動機的大表格壓成只有 $m$ 格的**前綴函數 π**（32.4）→ **後綴陣列**換一個角度，把文字所有後綴排序，不只能找樣式，還能回答最長重複子字串等問題（32.5）。整章的核心精神是：**比對失敗時，別把已經知道的資訊丟掉。**

---

## 重點 1：問題定義——有效位移（Valid Shift）與前綴／後綴記號

**字串比對問題（string-matching problem）**：文字 $T[1:n]$、樣式 $P[1:m]$（$m \le n$），字元都來自有限**字母表（alphabet）** $\Sigma$。若 $0 \le s \le n-m$ 且 $T[s+1:s+m] = P[1:m]$，就說 $P$ 以**位移（shift）** $s$ 出現在 $T$，$s$ 是**有效位移（valid shift）**（PDF p.1234）。

> **原文引用（PDF p.1234）**
> "The string-matching problem is the problem of finding all valid shifts with which a given pattern P occurs in a given text T."

全章共用的記號（PDF p.1236–1237）：
- $w \sqsubset x$：$w$ 是 $x$ 的**前綴（prefix）**；$w \sqsupset x$：$w$ 是 $x$ 的**後綴（suffix）**。空字串 $\epsilon$ 同時是任何字串的前綴與後綴。
- $P[:k]$ 代表樣式的前 $k$ 個字元，$P[:0] = \epsilon$。於是問題可改寫成：找所有 $s$ 使 $P \sqsupset T[:s+m]$。
- **Lemma 32.1（Overlapping-suffix lemma）**：若 $x \sqsupset z$ 且 $y \sqsupset z$，則較短者必是較長者的後綴（等長則相等）。這個看似平凡的引理，是後面自動機與 KMP 證明的共同基石。
- 書中假設比較兩個等長字串 `x == y` 的成本是 $\Theta(t)$，$t$ 為兩者的最長共同前綴長度——也就是**比到第一個不同字元就停**。

**要記住的觀點**：所有演算法都在回答同一個問題「哪些 $s$ 讓 $P$ 是 $T[:s+m]$ 的後綴」，差別只在怎麼重複利用已比過的資訊。

---

## 重點 2：五種演算法的「預處理＋比對」總表

除暴力法外，每個演算法都分兩階段：先依樣式做**預處理（preprocessing）**，再掃描文字做**比對（matching）**；總時間是兩者相加（PDF p.1235）。

| Algorithm（演算法） | Preprocessing time（預處理） | Matching time（比對） | 關鍵想法 |
|---|---|---|---|
| Naive（暴力法） | $0$ | $O((n-m+1)m)$ | 每個位移逐字比 |
| Rabin-Karp | $\Theta(m)$ | $O((n-m+1)m)$（最壞）| 模數雜湊快篩 |
| Finite automaton（有限自動機）| $O(m\lvert\Sigma\rvert)$ | $\Theta(n)$ | 每字元查一次表 |
| Knuth-Morris-Pratt | $\Theta(m)$ | $\Theta(n)$ | 前綴函數 π，攤還 |
| Suffix array（後綴陣列）| $O(n \lg n)$ | $O(m \lg n + km)$ | 排序後綴＋二分搜尋 |

後綴陣列一列中的 $k$ 是樣式出現次數；預處理可用 Problem 32-2 降到 $\Theta(n)$（PDF p.1292 註 1）。

> **原文引用（PDF p.1235）**
> "Section 32.4 presents the similar, but much cleverer, Knuth-Morris-Pratt (or KMP) algorithm, which has the same Θ(n) matching time, but it reduces the preprocessing time to only Θ(m)."

**要記住的觀點**：Rabin-Karp 贏在「平均快、好推廣」，自動機與 KMP 贏在「最壞也線性」，後綴陣列贏在「一次建好、能回答很多種問題」。

---

## 重點 3：暴力法——滑動模板與它浪費掉的資訊（32.1）

`NAIVE-STRING-MATCHER` 把樣式當成一張「模板」在文字上逐格滑動，每個位移 $s$ 都檢查 $P[1:m] = T[s+1:s+m]$（PDF p.1237–1238）：

```text
NAIVE-STRING-MATCHER(T, P, n, m)
1  for s = 0 to n - m
2      if P[1:m] == T[s+1 : s+m]
3          print "Pattern occurs with shift" s
```

- **最壞情況**：$T = a^n$、$P = a^m$ 時，每個位移都要比滿 $m$ 次，得 $\Theta((n-m+1)m)$；$m = \lfloor n/2 \rfloor$ 時就是 $\Theta(n^2)$。
- **為什麼慢**：例如 $P = \texttt{aaab}$ 且 $s=0$ 有效，那麼 $s = 1, 2, 3$ 根本不可能有效（因為 $T[4] = \texttt{b}$），暴力法卻還是一個個去試。

> **原文引用（PDF p.1238）**
> "The naive string-matcher is inefficient because it entirely ignores information gained about the text for one value of s when it considers other values of s."

**要記住的觀點**：後面每一個演算法，都是在用不同手段把「上一個位移比出來的資訊」帶到下一個位移。

---

## 重點 4：Rabin-Karp——把字串變成數字，滾動計算（32.2）

把每個字元看成 $d$ 進位（$d = |\Sigma|$）的一位數，長度 $m$ 的字串就是一個 $m$ 位數。令 $p$ 為樣式的值、$t_s$ 為 $T[s+1:s+m]$ 的值，則**$s$ 有效 $\iff t_s = p$**（PDF p.1240–1241）。

1. **Horner 法則**在 $\Theta(m)$ 算出 $p$ 與 $t_0$。
2. **滾動更新（rolling）**：從 $t_s$ 常數時間算出 $t_{s+1}$——減掉最高位、整體左移一位、補上新的最低位。書中十進位例子：$t_{s+1} = 10(31415 - 10000 \cdot 3) + 2 = 14152$。
3. **取模**：數字太大放不進一個機器字時，全部改在模質數 $q$ 下計算，並令 $h = d^{m-1} \bmod q$ 為最高位的權重（PDF p.1242–1243）：

$$t_{s+1} = \big(d\,(t_s - T[s+1]\,h) + T[s+m+1]\big) \bmod q$$

選 $q$ 使 $dq$ 剛好放進一個電腦字，所有運算都能用單精度完成。

> **原文引用（PDF p.1240）**
> "Rabin and Karp proposed a string-matching algorithm that performs well in practice and that also generalizes to other algorithms for related problems, such as two-dimensional pattern matching."

**要記住的觀點**：滾動雜湊讓「算下一個視窗的指紋」變成 $O(1)$，這是 Rabin-Karp 能在平均情況接近線性的根本原因。

---

## 重點 5：命中（Hit）與假命中（Spurious Hit）——為何最壞仍是平方、平均卻是線性

模 $q$ 之後，$t_s \equiv p \pmod q$ **不保證** $t_s = p$；但 $t_s \not\equiv p$ **一定**代表 $s$ 無效。所以模數比較是一個**單向篩子**：不相等直接淘汰；相等（稱為 **hit**）就得再逐字驗證，驗證失敗的叫**假命中（spurious hit）**（PDF p.1244；Fig. 32.4 中模 13 時，位置 13 的視窗就是假命中）。

```text
RABIN-KARP-MATCHER(T, P, n, m, d, q)
1  h = d^(m-1) mod q
2  p = 0;  t0 = 0
4  for i = 1 to m                        // preprocessing
5      p  = (d*p  + P[i]) mod q
6      t0 = (d*t0 + T[i]) mod q
7  for s = 0 to n - m                    // matching
8      if p == ts                        // a hit?
9          if P[1:m] == T[s+1 : s+m]     // valid shift?
10             print "Pattern occurs with shift" s
11     if s < n - m
12         t(s+1) = (d*(ts - T[s+1]*h) + T[s+m+1]) mod q
```

- **最壞**：$P = a^m$、$T = a^n$ 時每個位移都有效、都要驗證，仍是 $\Theta((n-m+1)m)$。
- **啟發式平均分析**：假設「模 $q$」像隨機映射，任一 $t_s$ 撞上 $p$ 的機率約 $1/q$，假命中期望 $O(n/q)$ 個，於是期望比對時間為 $O(n) + O(m(v + n/q))$，$v$ 是有效位移數。若 $v = O(1)$ 且選 $q \ge m$，就是 $O(n)$（PDF p.1245–1246）。

> **原文引用（PDF p.1244）**
> "If q is large enough, then you would hope that spurious hits occur infrequently enough that the cost of the extra checking is low."

**要記住的觀點**：Rabin-Karp 的線性只是「期望值」，而且建立在「取模像隨機」的假設上；對手若刻意構造輸入，最壞仍會退化成平方。

---

## 重點 6：有限自動機——狀態就是「目前對上的最長前綴長度」（32.3）

**有限自動機（finite automaton）** 是五元組 $(Q, q_0, A, \Sigma, \delta)$：狀態集、起始狀態、接受狀態集、輸入字母表、**轉移函數（transition function）** $\delta: Q \times \Sigma \to Q$（PDF p.1247）。

為樣式 $P$ 建自動機的關鍵是**後綴函數（suffix function）** $\sigma$：$\sigma(x)$ = 「$P$ 的前綴中，同時是 $x$ 的後綴的**最長**那個的長度」（PDF p.1249–1250）。例：$P = \texttt{ab}$ 時，$\sigma(\texttt{ccaca}) = 1$、$\sigma(\texttt{ccab}) = 2$。於是：

- 狀態集 $Q = \{0, 1, \dots, m\}$，起始 $0$，唯一接受狀態 $m$。
- **轉移定義**：$\delta(q, a) = \sigma(P[:q]\,a)$。
  - 若 $a = P[q+1]$：沿著自動機的「脊椎（spine）」前進到 $q+1$。
  - 若 $a \ne P[q+1]$：退回某個 $\le q$ 的狀態，也就是 $P[:q]a$ 的最長「前綴兼後綴」。

![同一個樣式 ababaca 的有限自動機 δ 與 KMP 前綴函數 π](images/ch32-automaton-vs-prefix-function.png)

以 $P = \texttt{ababaca}$ 為例：在狀態 5（剛讀到 `ababa`），讀 `c` 走到 6；讀 `b` 時最近讀到的是 `ababab`，最長的「前綴兼後綴」是 `abab`，所以 $\delta(5, \texttt{b}) = 4$（PDF p.1252）。

> **原文引用（PDF p.1251）**
> "At any time, the state number q gives the length of the longest prefix of P that matches the most recently seen text characters."

比對本身簡單到只有一個迴圈，每個字元查表一次，$\Theta(n)$：

```text
FINITE-AUTOMATON-MATCHER(T, δ, n, m)
1  q = 0
2  for i = 1 to n
3      q = δ(q, T[i])
4      if q == m
5          print "Pattern occurs with shift" i - m
```

**要記住的觀點**：自動機把「比過的東西」濃縮成一個整數狀態 $q$，所以文字指標永遠不用倒退。

---

## 重點 7：自動機的正確性證明——兩個引理接成一條歸納鏈

要證的不變量是：讀完 $T[:i]$ 後，自動機所在狀態 $\phi(T[:i])$ 恰好等於 $\sigma(T[:i])$（**Theorem 32.4**，PDF p.1254）。證明只靠兩個引理：

1. **Lemma 32.2（Suffix-function inequality）**：$\sigma(xa) \le \sigma(x) + 1$。白話：多讀一個字元，對上的長度**最多**只會多 1。（把 $P[:r]$ 與 $xa$ 尾端的 $a$ 同時拿掉，就得到 $P[:r-1] \sqsupset x$。）
2. **Lemma 32.3（Suffix-function recursion lemma）**：若 $q = \sigma(x)$，則 $\sigma(xa) = \sigma(P[:q]\,a)$。白話：**要判斷整段文字加一個字元後的狀態，只需要看 $P[:q]$ 加那個字元**，文字中更早的部分全部可以忘掉。這一步是整個證明的關鍵，靠的正是 Lemma 32.1 的「重疊後綴」。

接著對 $i$ 歸納：$\phi(T[:i+1]) = \delta(q, a) = \sigma(P[:q]a) = \sigma(T[:i]a)$，最後一個等號就是 Lemma 32.3。

> **原文引用（PDF p.1254）**
> "As noted above, this theorem shows that the automaton is merely keeping track, at each step, of the longest prefix of the pattern that is a suffix of what has been read so far."

**建表成本**：直接照定義算的 `COMPUTE-TRANSITION-FUNCTION` 要 $O(m^3|\Sigma|)$（$m|\Sigma|$ 格 × 最多 $m+1$ 次遞減 × 每次最多比 $m$ 字）；利用 KMP 的 π 可降到 $O(m|\Sigma|)$（Exercise 32.4-8，PDF p.1256）。

**要記住的觀點**：Lemma 32.3 說明「只記住 $q$ 就夠了」，這同時是自動機與 KMP 正確性的共同核心。

---

## 重點 8：KMP 的前綴函數 π——樣式跟自己比對（32.4）

自動機的缺點是表格有 $\Theta(m|\Sigma|)$ 格，字母表大時很貴。KMP 的想法：δ 中「與字元 $a$ 無關」的資訊可以單獨抽出來，只存 $m$ 格（PDF p.1257）。

假設在位移 $s$ 已對上 $q$ 個字元、第 $q+1$ 個失配。因為對上的那段文字就是 $P[:q]$，下一個可能有效的位移 $s'$ 只取決於 **$P[:q]$ 自己的結構**：要找最大的 $k < q$ 使 $P[:k] \sqsupset P[:q]$，然後 $s' = s + (q - k)$，而且新位移的前 $k$ 個字元不必重比（PDF p.1258–1259）。於是定義**前綴函數（prefix function）**：

$$\pi[q] = \max\{k : k < q \text{ and } P[:k] \sqsupset P[:q]\}$$

> **原文引用（PDF p.1259）**
> "That is, π[q] is the length of the longest prefix of P that is a proper suffix of P[:q]."

`ababaca` 的 π 為 $\langle 0, 0, 1, 2, 3, 0, 1 \rangle$（上圖 (c)）。例如 $\pi[5] = 3$：`ababa` 中 `aba` 既是前綴也是真後綴。

```text
KMP-MATCHER(T, P, n, m)
1  π = COMPUTE-PREFIX-FUNCTION(P, m)
2  q = 0                                  // number of characters matched
3  for i = 1 to n                         // scan the text from left to right
4      while q > 0 and P[q+1] != T[i]
5          q = π[q]                       // next character does not match
6      if P[q+1] == T[i]
7          q = q + 1                      // next character matches
8      if q == m                          // is all of P matched?
9          print "Pattern occurs with shift" i - m
10         q = π[q]                       // look for the next match
```

`COMPUTE-PREFIX-FUNCTION` 的結構幾乎一模一樣，只是把 $T$ 換成 $P$ 自己（$q$ 從 2 開始，$\pi[1] = 0$）。

**要記住的觀點**：π 是「樣式跟自己的位移比對結果」，跟文字和字元 $a$ 都無關，所以只要 $\Theta(m)$ 空間與時間就能算好。

---

## 重點 9：KMP 為什麼是線性——聚集法攤還分析

`while` 迴圈看起來可能每次都跑很多輪，但用**聚集分析（aggregate method）** 追蹤變數 $k$（PDF p.1261）：

1. $k$ 只在第 8 行加 1，每次 `for` 迭代最多一次 → **總增加量 $\le m-1$**。
2. 因為 $\pi[q] < q$，`while` 每跑一次 $k$ 都**嚴格變小**。
3. $k$ 永遠 $\ge 0$。

所以「總減少量 ≤ 總增加量」，`while` 全部加起來最多跑 $m-1$ 次。

> **原文引用（PDF p.1261）**
> "Putting these facts together, we see that the total decrease in k from the while loop is bounded from above by the total increase in k over all iterations of the for loop, which is m – 1. Thus, the while loop iterates at most m – 1 times in all, and COMPUTE-PREFIX-FUNCTION runs in Θ(m) time."

同樣的論證套到 `KMP-MATCHER` 的 $q$，比對時間是 $\Theta(n)$（Exercise 32.4-4；32.4-5 要求改用勢能函數證明）。

> **原文引用（PDF p.1262）**
> "Compared with FINITE-AUTOMATON-MATCHER, by using π rather than δ, the KMP algorithm reduces the time for preprocessing the pattern from O(m |∑|) to Θ(m), while keeping the actual matching time bounded by Θ(n)."

**要記住的觀點**：單次失配可能退很多步，但「退的總量不可能超過前進的總量」，這就是攤還分析在字串演算法中最經典的一次登場。

---

## 重點 10：KMP 的正確性——π 鏈列出所有候選，再模擬自動機

正確性分兩層（PDF p.1262–1269）：

1. **π 算得對**：
   - **Lemma 32.5（Prefix-function iteration lemma）**：反覆套用 π 得到的鏈 $\pi^*[q] = \{\pi[q], \pi^{(2)}[q], \dots, 0\}$，**恰好**就是所有「$k < q$ 且 $P[:k] \sqsupset P[:q]$」的 $k$。例：$\pi^*[5] = \{3, 1, 0\}$。證明的關鍵一步是反證：若有某個合格的 $j$ 不在鏈上，取鏈上比它大的最小值 $j'$，由 Lemma 32.1 得 $P[:j] \sqsupset P[:j']$，於是 $\pi[j'] = j$，矛盾。
   - **Lemma 32.6 & Corollary 32.7**：$\pi[q]$ 等於「$\pi^*[q-1]$ 中滿足 $P[k+1] = P[q]$ 的最大 $k$」再加 1（找不到就是 0）。`COMPUTE-PREFIX-FUNCTION` 的 `while` 正是由大到小走過 $\pi^*[q-1]$。
2. **KMP 等於自動機**：證明兩者在第 $i$ 輪檢查 `q == m` 時 $q$ 的值相同。對上就前進到 $q+1$；沒對上就沿 $\pi^*[q]$ 由大到小找第一個 $q'$ 使 $P[q'+1] = T[i]$，再前進到 $q'+1$——這正好等於 $\delta(q, a)$。第 10 行 `q = π[q]` 是必要的，否則找到一次後第 4 行會讀到 $P[m+1]$。

> **原文引用（PDF p.1266）**
> "You can think of the procedure KMP-MATCHER as a reimplemented version of the procedure FINITE-AUTOMATON-MATCHER, but using the prefix function π to compute state transitions."

**要記住的觀點**：KMP 就是「現場用 π 鏈算 δ」的自動機——用時間換空間，但攤還後時間沒變。

---

## 重點 11：後綴陣列與 LCP 陣列——不只找樣式（32.5）

**後綴陣列（suffix array）** $SA[1:n]$：若 $SA[i] = j$，則 $T[j:]$ 是字典序第 $i$ 小的後綴。**最長共同前綴陣列（longest common prefix array）** $LCP[i]$：第 $i$ 名與第 $i-1$ 名後綴的最長共同前綴長度，$LCP[1] = 0$（PDF p.1271）。

![後綴陣列 SA、rank 與 LCP：以 ratatat 為例](images/ch32-suffix-array-ratatat.png)

> **原文引用（PDF p.1271）**
> "A suffix array is simply a compact way to represent the lexicographically sorted order of all n suffixes of a length-n text."

能做的事（PDF p.1271–1272）：
- **找樣式**：每次出現都是某個後綴的開頭，而排序後這些後綴**連在一起**。二分搜尋 $O(m \lg n)$（每次比較 $O(m)$），再往前後延伸，找出全部 $k$ 次出現共 $O(m \lg n + km)$。上圖中 `at` 的 3 次出現排在 $SA[1..3]$。
- **最長重複子字串（longest repeated substring）**：取 LCP 最大值。`ratatat` 中 $LCP[3] = 4$、$SA[3] = 2$，答案是 $T[2:5] = \texttt{atat}$。
- **兩段文字的最長共同子字串**：Exercise 32.5-3。

> **原文引用（PDF p.1270–1271）**
> "A suffix array won’t find all occurrences of a pattern as quickly as, say, the Knuth-Morris-Pratt algorithm, but its additional flexibility makes it well worth studying."

**要記住的觀點**：KMP 只能回答「$P$ 在哪」，後綴陣列則是一個可重複查詢的文字索引。

---

## 重點 12：建構後綴陣列（倍增＋基數排序）與 LCP（Kasai，線性）

**`COMPUTE-SUFFIX-ARRAY`：$\Theta(n \lg n)$**（PDF p.1272–1278）
- **觀察**：把字串切成左右兩半，若左半字典序較小，不論右半是什麼，整串都較小；左半相同才看右半。
- 所以長度 $2l$ 的子字串可以用一對整數 `(left-rank, right-rank)` 代表：左半是長度 $l$ 子字串的 rank，右半是位置 $i+l$ 起長度 $l$ 子字串的 rank（超出結尾為 0）。
- 每輪長度加倍，`MAKE-RANKS` 把排好的序對重新編號成 $1 \dots$，相同序對同號。$\lceil \lg n \rceil - 1$ 輪之後所有後綴都排好了。
- 用一般排序每輪 $O(n \lg n)$，總共 $O(n \lg^2 n)$；但 rank 都是 $0..n$ 的整數，可以用**基數排序**（先依 right-rank、再依 left-rank 做兩次計數排序）每輪 $\Theta(n)$，總共 **$\Theta(n \lg n)$**。

> **原文引用（PDF p.1272）**
> "The key to attaining an O(n lg n)-time algorithm will be to have each pass after the first sort in linear time, which will indeed be possible by using radix sort."

**`COMPUTE-LCP`：$\Theta(n)$**（PDF p.1279–1281）
- 先建 $rank$ 陣列當 SA 的反函數：$rank[SA[i]] = i$。
- **照文字位置** $i = 1, 2, \dots, n$ 處理後綴，而不是照排名。因為 $T[i:]$ 去掉第一個字就是 $T[i+1:]$。
- **Lemma 32.8**：若 $T[i-1:]$ 的 LCP 是 $l > 1$，則 $T[i:]$ 的 LCP $\ge l-1$。所以下一輪從 $l-1$ 繼續比，不用從 0 開始。
- 攤還：$l$ 最多減 $n-1$ 次、永遠 $< n$，所以加 1 的次數少於 $2n$。

```text
COMPUTE-LCP(T, SA, n)
1  for i = 1 to n:  rank[SA[i]] = i
4  LCP[1] = 0;  l = 0
6  for i = 1 to n
7      if rank[i] > 1
8          j = SA[rank[i] - 1]            // T[j:] precedes T[i:]
9          m = max{i, j}
10         while m + l <= n and T[i+l] == T[j+l]
11             l = l + 1
12         LCP[rank[i]] = l
13         if l > 0:  l = l - 1            // peel off first character
15 return LCP
```

> **原文引用（PDF p.1281）**
> "As a simple aggregate analysis shows, the COMPUTE-LCP procedure runs in Θ(n) time."

**要記住的觀點**：倍增法是「用排好的短字串排長字串」；Kasai 是「上一個後綴的 LCP 只會掉 1」——兩者都把重複比較變成可攤還的量。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 32 章 *Chapter Notes*（PDF p.1291–1292）整理了字串比對演算法的來源：

1. **自動機理論**：字串比對與有限自動機理論的關係，見 Aho、Hopcroft 與 Ullman 的論述。
2. **KMP**：由 Knuth 與 Pratt、以及 Morris **各自獨立**發明，後來共同發表；更早 Matiyasevich 就發現過類似演算法，但只適用於二元字母表，而且是針對二維紙帶的圖靈機。Reingold、Urban 與 Gries 提供另一種講法。
3. **Rabin-Karp**：由 Karp 與 Rabin 提出。**Galil 與 Seiferas** 給出一個確定性線性時間演算法，除了樣式與文字外只用 $O(1)$ 額外空間（Problem 32-1 的 `REPETITION-MATCHER` 即其雛形）。
4. **後綴陣列**：概念與 32.5 節的演算法由 **Manber 與 Myers** 首先提出；線性時間 LCP 演算法出自 **Kasai 等人**；Problem 32-2 的線性時間後綴陣列演算法基於 **Kärkkäinen、Sanders 與 Burkhardt 的 DC3**；綜述可看 Puglisi、Smyth 與 Turpin；Burrows-Wheeler 轉換見 Burrows 與 Wheeler、Manzini 的論文。

> **原文引用（PDF p.1291）**
> "The Knuth-Morris-Pratt algorithm [267] was invented independently by Knuth and Pratt and by Morris, but they published their work jointly."

> **原文引用（PDF p.1292）**
> "The suffix-array algorithm in Section 32.5 is by Manber and Myers [312], who first proposed the notion of suffix arrays."

---

## 精選習題／思考題

- **Exercise 32.1-2**（PDF p.1239）：若樣式 $P$ 的字元全部不同，如何把暴力法加速到 $O(n)$？（體會「失配資訊可以拿來跳過位移」的最簡單版本。）
- **Exercise 32.2-3**（PDF p.1246）：把 Rabin-Karp 推廣到在 $n \times n$ 字元陣列中找 $m \times m$ 樣式（可上下左右平移、不可旋轉）。
- **Exercise 32.4-7 & ★32.4-8**（PDF p.1270）：線性時間判斷 $T$ 是否為 $T'$ 的循環旋轉（如 `braze` 與 `zebra`）；以及證明 $\delta(q, a) = \delta(\pi[q], a)$（當 $q = m$ 或 $P[q+1] \ne a$），藉此在 $O(m|\Sigma|)$ 建出自動機。
- **Exercise 32.5-3**（PDF p.1282）：用後綴陣列與 LCP 陣列，在 $O(n \lg n + kl)$ 時間找出兩段文字的所有最長共同子字串。
- **Problem 32-2 & 32-3**（PDF p.1284–1291）：DC3 線性時間後綴陣列（2/3 樣本位置遞迴、遞迴式 $T(n) \le T(2n/3 + 2) + \Theta(n)$）；以及 Burrows-Wheeler 轉換的正、反向計算（如 `rutabaga$` 的 BWT 為 `agtbaa$ur`）。

---

## 我的整理：本章帶走的 5 句話

1. **字串比對的進步史就是「不丟資訊」的歷史**：暴力法每次失配都從零開始，後面每個演算法都在想辦法把已比過的字元帶到下一步。
2. **Rabin-Karp 用雜湊換速度**：滾動計算讓每個視窗的指紋 $O(1)$ 更新，不相等直接淘汰、相等才驗證；平均線性，最壞仍是平方。
3. **自動機的狀態 $q$ 就是全部記憶**：Lemma 32.3 保證「只看 $P[:q]$ 加新字元」就能決定下一步，文字指標永不倒退。
4. **KMP 是把自動機壓成 $m$ 格的 π**：π 只取決於樣式跟自己的重疊；失配時沿 π 鏈往回跳，攤還分析保證總共只跳 $O(n)$ 次。
5. **後綴陣列是可重複查詢的索引**：倍增＋基數排序 $\Theta(n \lg n)$ 建表、Kasai 線性算 LCP，之後找樣式、最長重複子字串、共同子字串都靠它。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.2 Getting Started](ch02-getting-started.md)（Horner 法則、迴圈不變量）+ [Ch.8 Sorting in Linear Time](ch08-sorting-in-linear-time.md)（計數／基數排序，用於後綴陣列）+ [Ch.16 Amortized Analysis](ch16-amortized-analysis.md)（聚集法與勢能法，用於 KMP 與 LCP）+ [Ch.31 Number-Theoretic Algorithms](ch31-number-theoretic-algorithms.md)（模算術，用於 Rabin-Karp）→ **本章 `Ch.32 String Matching`** → [Ch.11 Hash Tables](ch11-hash-tables.md)（雜湊的同一套「快篩＋驗證」思路）；BWT 呼應 [Ch.15 Greedy Algorithms](ch15-greedy-algorithms.md) 的 Huffman 壓縮
- **另一本書對應**：[Thareja 第 4 章 Strings](../thareja/ch04-strings.md)（p.126 起的暴力模式比對 `INDEX`）
  - **關鍵差異**：Thareja 只講到暴力滑動視窗與字串編輯操作；CLRS 本章從暴力法出發，推到 Rabin-Karp、自動機、KMP 與後綴陣列，並給出完整正確性證明與攤還分析。
- **本專案實作對應**：[30-kmp/README.md](../../30-kmp/README.md)（KMP 前綴函數與比對的 C 實作 `kmp.c`、單元測試 `test_kmp.c` 與 LeetCode 題解）；暴力子字串搜尋見 [04-string/README.md](../../04-string/README.md)。Rabin-Karp、有限自動機與後綴陣列本專案未實作
