# 第 5 章：Probabilistic Analysis and Randomized Algorithms（機率分析與隨機演算法）

> 對應原書 PDF p.184–222｜**完整版**

## 這章在幹嘛

前面幾章大多在看「最壞情況」的確定性執行時間，但實務上許多演算法（例如後面的 Quicksort 與 Hash Table）靠的是**平均／期望效能**勝出。本章替整本 CLRS 建立機率分析與隨機演算法的共同數學工具箱。

整章分成四個層層遞進的模組：

1. **僱用問題與兩種思維（5.1）**：以 `HIRE-ASSISTANT` 建立成本模型，明確區分**機率分析（average-case）**與**隨機演算法（expected）**。
2. **指示隨機變數（5.2）**：祭出整本書最常出現的機率神器——**Indicator Random Variables + 期望值線性性**，三行就把複雜機率期望壓平，算出僱用次數只有 $\ln n$。
3. **隨機化與原地洗牌（5.3）**：把「假設輸入隨機」升級成「演算法主動隨機」，用 $k$-permutation 迴圈不變量證明 `RANDOMLY-PERMUTE` 的均勻性，並揭露直覺錯誤的洗牌陷阱。
4. **進階機率工具箱（★5.4）**：透過**生日悖論、球與箱子（集券商問題）、連擲正面最長連續段、線上僱用問題（秘書問題）**四個經典案例，示範互補事件、幾何分布分段、上下界夾擊與積分極值化等核心技巧。

---

## 重點 1：僱用問題（The Hiring Problem）與成本模型

假設你要透過仲介僱用辦公室助理，每天面試 1 位候選人（共 $n$ 位），面試費 $c_i$ 便宜、但僱用費 $c_h$ 昂貴（含解僱現任與支付仲介費）。為了「隨時保有目前為止最好的助理」，只要新候選人勝過現任就立刻換人（PDF p.184–185）：

```text
HIRE-ASSISTANT(n)
1  best = 0    // candidate 0 is a least-qualified dummy candidate
2  for i = 1 to n
3      interview candidate i
4      if candidate i is better than candidate best
5          best = i
6          hire candidate i
```

- **成本模型**：設總共僱用了 $m$ 次，總成本為 $O(c_i n + c_h m)$。無論如何都必須面試 $n$ 人，因此固定成本 $c_i n$ 無法改變，分析重心完全落在隨「抵達順序」波動的**僱用成本 $c_h m$**。
- **最壞情況**：候選人實力剛好由弱到強嚴格遞增時，每面試一人就換一次，共僱用 $n$ 次，僱用成本為 **$O(c_h n)$**（PDF p.186）。
- **計算典範意義**：這不只是人力資源故事，它抽象化了程式中極常見的「掃描序列維護目前最大／最小值，計算更新次數」問題。

> **原文引用（PDF p.185）**
> "This scenario serves as a model for a common computational paradigm. Algorithms often need to find the maximum or minimum value in a sequence by examining each element of the sequence and maintaining a current “winner.” The hiring problem models how often a procedure updates its notion of which element is currently winning."

**要記住的觀點**：分析成本（如僱用費）與分析執行時間本質相同，都是在數特定基本操作被執行了幾次；僱用問題正是「序列掃描時更新當前贏家的次數」的標準模型。

---

## 重點 2：機率分析（Average-Case）vs. 隨機演算法（Expected）

面對未知的到達順序，CLRS 嚴格區分兩種導入機率的方式（PDF p.186–188, 194–197）：

| 面向 | 機率分析（Probabilistic Analysis） | 隨機演算法（Randomized Algorithm） |
|---|---|---|
| 演算法本身 | 確定性（deterministic），如 `HIRE-ASSISTANT` | 內含亂數選擇（`RANDOM(a, b)`），如 `RANDOMIZED-HIRE-ASSISTANT` |
| 隨機性來源 | **假設輸入服從某個機率分布**（例如所有 $n!$ 排列等機率，即 uniform random permutation） | **演算法主動強加隨機分布**（先自行隨機洗牌，再執行） |
| 時間術語 | **Average-case running time（平均時間）** | **Expected running time（期望時間）** |
| 對手攻擊 | 存在固定最壞輸入（例如 $A_1 = \langle 1, 2, \dots, 10 \rangle$ 永遠僱用 10 次） | **沒有任何特定輸入能穩定觸發最壞情況**，只取決於亂數運氣 |

書中用三組長度為 10 的排名序列說明差異（PDF p.195–196）：對確定性的 `HIRE-ASSISTANT` 而言，$A_1 = \langle 1,2,\dots,10\rangle$ 必僱 10 次、$A_2 = \langle 10,9,\dots,1\rangle$ 只僱 1 次、$A_3 = \langle 5,2,1,8,4,7,10,9,3,6\rangle$ 必僱 3 次（排名 5、8、10）。反之，若改用 `RANDOMIZED-HIRE-ASSISTANT` 先將名單隨機重排再面試，即使每次都餵進同一個 $A_3$，執行結果也會隨亂數變化。

```text
RANDOMIZED-HIRE-ASSISTANT(n)
1  randomly permute the list of candidates
2  HIRE-ASSISTANT(n)
```

> **原文引用（PDF p.188）**
> "In general, we discuss the average-case running time when the probability distribution is over the inputs to the algorithm, and we discuss the expected running time when the algorithm itself makes random choices."

> **原文引用（PDF p.196）**
> "For this algorithm and many other randomized algorithms, no particular input elicits its worst-case behavior. Even your worst enemy cannot produce a bad input array, since the random permutation makes the input order irrelevant. The randomized algorithm performs badly only if the random-number generator produces an “unlucky” permutation."

- **書中對 `RANDOM(a, b)` 的假設**（PDF p.187–188）：每次呼叫獨立且等機率回傳閉區間 $[a, b]$ 內的整數（如同擲一顆 $(b - a + 1)$ 面骰子）；實務上程式語言多提供確定性的偽亂數產生器（pseudorandom-number generator）。

**要記住的觀點**：機率分析是「祈禱輸入夠隨機」，隨機演算法是「自己把輸入打亂（或做隨機決策）」——把命運從對手手中搶回來，讓任何輸入都享有相同的期望效能保證。

---

## 重點 3：指示隨機變數（Indicator Random Variables）與期望值線性性

直接用定義 $E[X] = \sum_x x \Pr\{X = x\}$ 計算複雜事件總次數往往極度繁瑣。CLRS 在 5.2 節引入核心工具——**指示隨機變數（indicator random variable）**（PDF p.189–190）：

$$I\{A\} = \begin{cases} 1 & \text{if } A \text{ occurs,} \\ 0 & \text{if } A \text{ does not occur.} \end{cases}$$

- **Lemma 5.1（PDF p.190）**：若 $X_A = I\{A\}$，則 **$E[X_A] = \Pr\{A\}$**。
  - **證明直覺**：$E[X_A] = 1 \cdot \Pr\{A\} + 0 \cdot \Pr\{\overline{A}\} = \Pr\{A\}$，把「算期望值」瞬間轉換成「算單一事件的機率」。
- **真正的殺手鐧——搭配期望值線性性（Linearity of Expectation）**（PDF p.191）：
  - 若把總次數拆成 $X = \sum_{i=1}^n X_i$（例如擲 $n$ 次公正硬幣的正面總數，每個 $X_i = I\{\text{第 } i \text{ 次正面}\}$），則
    $$E[X] = E\!\left[\sum_{i=1}^n X_i\right] = \sum_{i=1}^n E[X_i] = \sum_{i=1}^n \Pr\{A_i\}$$
  - **最關鍵的一件事**：**即使各個隨機變數 $X_i$ 之間彼此相依（not independent），期望值的線性性依然無條件成立！** 這讓我們徹底避開計算複雜聯合機率分布的惡夢。

> **原文引用（PDF p.191）**
> "Linearity of expectation, equation (C.24) on page 1192, to the rescue: the expectation of the sum always equals the sum of the expectations. Linearity of expectation applies even when there is dependence among the random variables. Combining indicator random variables with linearity of expectation gives us a powerful technique to compute expected values when multiple events occur."

**要記住的觀點**：看到「求某件事總共發生幾次的期望值」，第一反射就是拆成一群 $0/1$ 指示變數之和，再用線性性各自求單點機率後加總——完全不用管它們獨不獨立。

---

## 重點 4：用指示隨機變數分析 `HIRE-ASSISTANT`——$O(c_h \ln n)$

套用重點 3 的三步法來算 `HIRE-ASSISTANT` 在均勻隨機排列下的平均僱用次數 $X$（PDF p.191–193）：

1. **定義指示變數**：令 $X_i = I\{\text{candidate } i \text{ is hired}\}$，則總僱用次數 $X = \sum_{i=1}^n X_i$。
2. **計算單點機率 $\Pr\{\text{candidate } i \text{ is hired}\}$**：
   - 第 $i$ 位候選人會被錄取，若且唯若他在「前 $i$ 位候選人」裡實力排名第一。
   - 因為整體是均勻隨機排列，前 $i$ 位候選人的相對順序也等機率隨機，其中任何一人當冠軍的機率完全相同，因此第 $i$ 人是前 $i$ 人中最強的機率恰好為 **$1/i$**。
   - 由 Lemma 5.1 得 $E[X_i] = 1/i$。
3. **線性性加總（調和級數 Harmonic Number）**：
   $$E[X] = E\!\left[\sum_{i=1}^n X_i\right] = \sum_{i=1}^n E[X_i] = \sum_{i=1}^n \frac{1}{i} = \ln n + O(1)$$

- **Lemma 5.2（PDF p.193）**：假設候選人隨機到達，`HIRE-ASSISTANT` 的**平均僱用成本（average-case total hiring cost）**為 **$O(c_h \ln n)$**。
- **Lemma 5.3（PDF p.196）**：改為先隨機洗牌的 `RANDOMIZED-HIRE-ASSISTANT`，不需對輸入做任何假設，其**期望僱用成本（expected hiring cost）**同樣為 **$O(c_h \ln n)$**。

> **原文引用（PDF p.192）**
> "Candidate i is hired, in line 6, exactly when candidate i is better than each of candidates 1 through i – 1. Because we have assumed that the candidates arrive in a random order, the first i candidates have appeared in a random order. Any one of these first i candidates is equally likely to be the best qualified so far. Candidate i has a probability of 1/i of being better qualified than candidates 1 through i – 1 and thus a probability of 1/i of being hired."

**要記住的觀點**：從最壞的 $n$ 次驟降到平均／期望的 $\ln n$ 次（例如 $n = 1{,}000{,}000$ 時只換約 14 次助理），全靠「第 $i$ 人擊敗前 $i-1$ 人的機率是 $1/i$」與調和級數收斂至 $\ln n$。

---

## 重點 5：原地均勻洗牌 `RANDOMLY-PERMUTE` 與迴圈不變量證明

要讓 `RANDOMIZED-HIRE-ASSISTANT` 真的做到每種排列機率都是 $1/n!$（**uniform random permutation**），需要一個原地（in-place）、$\Theta(n)$ 時間的洗牌演算法（PDF p.197）：

```text
RANDOMLY-PERMUTE(A, n)
1  for i = 1 to n
2      swap A[i] with A[RANDOM(i, n)]
```

第 $i$ 輪從尚未定案的後綴 `A[i : n]` 中等機率挑一個元素換到 `A[i]`，之後 `A[i]` 永不再改動。

![機率分析 vs. 隨機演算法，以及 RANDOMLY-PERMUTE 迴圈不變量](images/ch05-probabilistic-vs-randomized.png)

**Lemma 5.4 正確性證明（$k$-permutation 迴圈不變量）**（PDF p.198–199）：
- **名詞**：從 $n$ 個相異元素挑 $k$ 個排成序列稱作 **$k$-permutation**，共有 $n!/(n - k)!$ 種。
- **Loop Invariant**：

> **原文引用（PDF p.198）**
> "Just prior to the ith iteration of the for loop of lines 1–2, for each possible (i – 1)-permutation of the n elements, the subarray A[1 : i – 1] contains this (i – 1)-permutation with probability (n – i + 1)!/n!."

- **證明最關鍵的一步（Maintenance）**：固定任意一個目標 $i$-permutation $\langle x_1, \dots, x_i \rangle$，拆成兩個事件：
  - $E_1$：前 $i-1$ 輪已經在 `A[1 : i-1]` 排好 $\langle x_1, \dots, x_{i-1} \rangle$，依不變量 $\Pr\{E_1\} = \frac{(n - i + 1)!}{n!}$。
  - $E_2$：第 $i$ 輪把 $x_i$ 放進 `A[i]`。在 $E_1$ 發生條件下，$x_i$ 必然還在剩餘的 $n - i + 1$ 個位置 `A[i : n]` 中，故條件機率 $\Pr\{E_2 \mid E_1\} = \frac{1}{n - i + 1}$。
  - 兩者相乘：
    $$\Pr\{E_2 \cap E_1\} = \Pr\{E_2 \mid E_1\} \Pr\{E_1\} = \frac{1}{n - i + 1} \cdot \frac{(n - i + 1)!}{n!} = \frac{(n - i)!}{n!}$$
- **Initialization / Termination**：$i = 1$ 時空子陣列 `A[1 : 0]` 含 0-permutation 機率為 $n!/n! = 1$；迴圈終止於 $i = n + 1$，得 `A[1 : n]` 成為任一指定 $n$-permutation 的機率為 $0!/n! = 1/n!$。

**要記住的觀點**：`RANDOMLY-PERMUTE` 的精髓是每一輪「只從還沒定案的 `i..n` 裡抽樣」；這剛好讓分母 $n-i+1$ 精準消掉階乘，逐輪鎖出嚴格的 $1/n!$ 均勻分布。

---

## 重點 6：常見錯誤洗牌陷阱——為什麼「每個位置機率 $1/n$」不夠？

CLRS 在 5.3 節與習題刻意點破三個面試與工程中極常見的錯誤洗牌實作（PDF p.197, 200–201）：

> **原文引用（PDF p.197）**
> "You might think that to prove that a permutation is a uniform random permutation, it suffices to show that, for each element A[i], the probability that the element winds up in position j is 1/n. Exercise 5.3-4 shows that this weaker condition is, in fact, insufficient."

1. **`PERMUTE-BY-CYCLE`（Exercise 5.3-4，PDF p.201）**：隨機抽一個位移量 `offset = RANDOM(1, n)`，將整個陣列循環右移 `offset` 格。雖然每個元素落到任一位置 $j$ 的邊際機率都是 $1/n$，但整體只可能產生 **$n$ 種循環移位**（而非 $n!$ 種排列），根本不是均勻隨機排列。
2. **`PERMUTE-WITH-ALL`（Exercise 5.3-3，PDF p.200）**：把正確版的 `RANDOM(i, n)` 錯寫成 `RANDOM(1, n)`（每輪都從全陣列抽樣交換）。這會產生 $n^n$ 條等機率執行路徑；當 $n \ge 3$ 時 $n!$ 無法整除 $n^n$（例如 $n=3$ 時 $3^3 = 27$ 無法被 $3! = 6$ 整除），因此必然有些排列出現機率偏高、有些偏低。
3. **`PERMUTE-WITHOUT-IDENTITY`（Exercise 5.3-2，PDF p.200）**：寫成 `for i = 1 to n-1: swap A[i] with A[RANDOM(i+1, n)]`，企圖「避開恆等排列並均勻產生其餘 $n! - 1$ 種排列」。實際上總共只有 $(n-1)!$ 條執行路徑，它只會產生單一循環（single cycle）排列，遠遠涵蓋不了所有非恆等排列。

**要記住的觀點**：均勻隨機排列要求的是「整體 $n!$ 種排列各自機率都是 $1/n!$」，而不是弱得多的「單一元素落到各格機率是 $1/n$」；寫洗牌務必記得是 `RANDOM(i, n)` 而非 `RANDOM(1, n)`。

---

## 重點 7：生日悖論（The Birthday Paradox）——精確機率法 vs. 指示變數法

進入 ★5.4 進階機率分析。第一個案例探討：一年 $n = 365$ 天（假設生日獨立且均勻分布），房間至少要幾人，才會有 $\ge 50\%$ 機率出現「至少兩人同月同日生」？（PDF p.202–206）

> **原文引用（PDF p.202）**
> "How many people must there be in a room before there is a 50% chance that two of them were born on the same day of the year? The answer is surprisingly few. The paradox is that it is in fact far fewer than the number of days in a year, or even half the number of days in a year, as we shall see."

CLRS 刻意並排展示**兩種分析法**，讓你看見精確與簡便的取捨：

1. **方法一：互補事件 + 條件機率（求「至少一對撞期機率 $\ge 1/2$」）**（PDF p.203–204）：
   - 令 $B_k$ 表示 $k$ 人生日**全都不重複**的事件，由條件機率遞迴展開：
     $$\Pr\{B_k\} = 1 \cdot \left(1 - \frac{1}{n}\right)\left(1 - \frac{2}{n}\right)\cdots\left(1 - \frac{k-1}{n}\right)$$
   - 利用關鍵不等式 **$1 + x \le e^x$**（Ch.3 Inequality 3.14）把連乘變連加：
     $$\Pr\{B_k\} \le \prod_{i=1}^{k-1} e^{-i/n} = e^{-k(k-1)/(2n)}$$
   - 令上界 $\le 1/2$，即 $k(k-1) \ge 2n \ln 2$，解得 $k \ge \frac{1 + \sqrt{1 + (8 \ln 2)n}}{2}$。
   - 代入 $n = 365$ 得 **$k \ge 23$**（火星一年 $n = 669$ 天則需 **31 位火星人**）。

2. **方法二：指示隨機變數（求「撞期對數的期望值 $\ge 1$」）**（PDF p.204–206）：
   - 對每一對人 $(i, j)$（$1 \le i < j \le k$）定義 $X_{ij} = I\{b_i = b_j\}$，每對撞期機率為 $1/n$。
   - 由線性性（儘管各對之間並不互相獨立！）：
     $$E[X] = \sum_{i=1}^{k-1}\sum_{j=i+1}^k E[X_{ij}] = \binom{k}{2}\frac{1}{n} = \frac{k(k-1)}{2n}$$
   - 令 $E[X] \ge 1$，得 $k(k-1) \ge 2n$，代入 $n = 365$ 得 **$k \ge 28$**（火星需 **38 人**）。

兩種問法得到的精確門檻略差（23 vs. 28），但漸近階數完全相同，都是 **$\Theta(\sqrt{n})$**——直覺來自「$k$ 人之間存在 $\binom{k}{2} = \Theta(k^2)$ 個配對機會」。

**要記住的觀點**：只要人數達 $\Theta(\sqrt{n})$，配對數就達到 $\Theta(n)$ 而必然開始碰撞；這也是雜湊碰撞分析與密碼學生日攻擊的數學根源。

---

## 重點 8：球與箱子（Balls and Bins）與集券商問題（Coupon Collector's Problem）

將相同球獨立且等機率投入 $b$ 個箱子（每球落入指定箱子機率為 $1/b$），這正是第 11 章分析 **Hashing（雜湊）** 的核心抽象模型（PDF p.206–207）。CLRS 一次回答三個經典問題：

| 問題 | 對應機率分布 | 期望結果 | 關鍵直覺 |
|---|---|---|---|
| 投 $n$ 球，**指定某箱**落入幾球？ | Binomial $b(k; n, 1/b)$ | **$n / b$** | $n$ 次獨立 Bernoulli 試驗 |
| 平均投幾球，**指定某箱**才有第 1 球？ | Geometric($p = 1/b$) | **$b$** | 幾何分布期望值 $1/p$ |
| 平均投幾球，**每個箱子**都至少有 1 球？ | 分段幾何分布之和 | **$\approx b \ln b$** | **Coupon Collector's Problem** |

**第三題（集券商問題）的證明核心——依「命中空箱（hit）」切分階段（stages）**（PDF p.207）：
- 定義「球掉進空箱」為一次 **hit**，收集滿 $b$ 個箱子共需 $b$ 次 hits。
- 把所有投球切為 $b$ 個階段：第 $i$ 階段是「第 $i-1$ 次 hit 之後，直到包含第 $i$ 次 hit」所花的投球數 $n_i$。
- 在第 $i$ 階段時，已有 $i-1$ 個箱子有球、剩 $b - i + 1$ 個空箱，因此單次投球命中的機率為 $\frac{b - i + 1}{b}$，屬於幾何分布，期望值為 $E[n_i] = \frac{b}{b - i + 1}$。
- 由期望值線性性加總（令 $j = b - i + 1$）：
  $$E[n] = \sum_{i=1}^b E[n_i] = \sum_{i=1}^b \frac{b}{b - i + 1} = b \sum_{j=1}^b \frac{1}{j} = b (\ln b + O(1))$$

> **原文引用（PDF p.207）**
> "It therefore takes approximately b ln b tosses before we can expect that every bin has a ball. This problem is also known as the coupon collector's problem, which says that if you are trying to collect each of b different coupons, then you should expect to acquire approximately b ln b randomly obtained coupons in order to succeed."

**要記住的觀點**：集滿 $b$ 種東西不是花 $b$ 次而是 **$b \ln b$ 次**，因為越接近收齊、抽中最後幾個空箱的等待時間（$b/3, b/2, b$）越長，總和正好是 $b$ 倍調和級數。

---

## 重點 9：連擲正面最長連續段（Streaks）——$\Theta(\lg n)$ 的上下界夾擊

連擲公正硬幣 $n$ 次，期望看到的最長「連續正面（streak of heads）」長度是多少？CLRS 分別證明上界 $O(\lg n)$ 與下界 $\Omega(\lg n)$，最後給出指示隨機變數的快速直覺（PDF p.208–214）：

1. **上界 $O(\lg n)$——分段切開期望值總和（Union Bound + 截斷法）**（PDF p.208–211）：
   - 設 $A_{ik}$ 為「從第 $i$ 次開始連續出現至少 $k$ 個正面」，$\Pr\{A_{ik}\} = 1/2^k$。
   - 取門檻 $k = 2\lceil \lg n \rceil$，則單一起點成功機率 $\le 1/n^2$；全序列最多 $n$ 個起點，用聯集界（Boole's inequality）得「任何位置出現長度 $\ge 2\lceil \lg n \rceil$ 連續正面」的機率 $< n \cdot (1/n^2) = 1/n$。
   - 一般化而言，出現長度 $\ge r \lceil \lg n \rceil$ 的機率至多為 **$1/n^{r-1}$**（例：$n = 1000$ 時，連 20 正面機率 $\le 1/1000$，連 30 正面 $\le 1/10^6$）。
   - **計算 $E[L] = \sum_{j=0}^n j \Pr\{L_j\}$ 的關鍵一步**：把總和在 $2\lceil \lg n \rceil$ 處一刀切兩半——左半邊每個 $j$ 都不超過 $2\lceil \lg n \rceil$ 且機率總和 $\le 1$；右半邊 $j \le n$ 但機率總和 $< 1/n$，因此：
     $$E[L] < 2\lceil \lg n \rceil \cdot 1 + n \cdot \frac{1}{n} = O(\lg n)$$

> **原文引用（PDF p.209）**
> "For no individual term in the summation in equation (5.11) are both the factors j and Pr {Lj} large. Why? When j ≥ 2 ⌈lg n⌉, then Pr {Lj} is very small, and when j < 2 ⌈lg n⌉, then j is fairly small."

2. **下界 $\Omega(\lg n)$——切成互不重疊的獨立區塊**（PDF p.211–212）：
   - 取 $s = \lfloor (\lg n)/2 \rfloor$，把 $n$ 次擲幣切成至少 $\lfloor n / s \rfloor$ 個**互不重疊且獨立**的長度 $s$ 區塊。
   - 每區塊全正面的機率為 $2^{-s} \ge 1/\sqrt{n}$，因此「所有區塊全軍覆沒」的機率至多為：
     $$\left(1 - \frac{1}{\sqrt{n}}\right)^{\lfloor n / \lfloor (\lg n)/2 \rfloor \rfloor} \le e^{-\frac{\sqrt{n}}{(\lg n)/2}} = O\!\left(\frac{1}{n}\right)$$
   - 故最長連續段 $\ge \lfloor (\lg n)/2 \rfloor$ 的機率至少為 $1 - O(1/n)$，立即得 $E[L] = \Omega(\lg n)$。

3. **指示隨機變數快速估算**（PDF p.213–214）：
   - 令 $X_k = \sum_{i=1}^{n-k+1} I\{A_{ik}\}$ 數「長度至少 $k$ 的連續正面個數」，得 $E[X_k] = (n - k + 1)/2^k$。
   - 代入 $k = c \lg n$ 得 $E[X_{c \lg n}] = \Theta(1 / n^{c-1})$：$c$ 很大時趨近 $0$、$c = 1/2$ 時高達 $\Theta(\sqrt{n})$，一眼鎖定相變臨界點就在 **$\Theta(\lg n)$**。

**要記住的觀點**：處理重疊相依事件時，求上界愛用「聯集界 + 截斷切兩半」（大值乘小機率、小值乘大機率），求下界愛用「切出互不重疊的獨立區塊」來直接連乘。

---

## 重點 10：線上僱用問題（The Online Hiring Problem）與 $1/e$ 最佳門檻

最後一個變體（俗稱**秘書問題 Secretary Problem**）：你**只能僱用一次**，而且每次面試完必須**當場錄取或永久拒絕**（不可反悔回頭找前面的人）。為了在不知道後面人選的前提下最大化「錄取到全域最強者」的機率，採用兩段式策略 `ONLINE-MAXIMUM(k, n)`（PDF p.215）：

```text
ONLINE-MAXIMUM(k, n)
1  best-score = -infinity
2  for i = 1 to k
3      if score(i) > best-score
4          best-score = score(i)
5  for i = k + 1 to n
6      if score(i) > best-score
7          return i
8  return n
```

先面試並**刻意拒絕前 $k$ 人**以建立基準分數 $M(k)$，接著從第 $k+1$ 人起，錄取**第一位分數超過 $M(k)$ 的人**（若沒人超過，被迫錄取最後一位第 $n$ 人）。

![線上僱用問題 ONLINE-MAXIMUM(k, n) 的分段決策與 1/e 最佳門檻](images/ch05-online-hiring-strategy.png)

**證明核心一步（獨立事件分解 + 積分逼近求極值）**（PDF p.216–218）：
- 設 $S_i$ 為「全域最強者在位置 $i$ 且演算法成功選中他」的事件（$i \le k$ 時必失敗，$\Pr\{S_i\} = 0$）。
- 對 $i > k$，成功當且僅當同時滿足兩件事：
  - **$B_i$**：全域最強者落在位置 $i$ → $\Pr\{B_i\} = 1/n$。
  - **$O_i$**：位置 $k+1 \dots i-1$ 沒有任何人超過 $M(k)$，等價於「前 $i-1$ 人中的最高分恰好落在前 $k$ 個位置裡」→ $\Pr\{O_i\} = k / (i - 1)$。
- **關鍵洞察**：$O_i$ 只看前 $i-1$ 人之間的相對大小，$B_i$ 只看第 $i$ 人是否稱霸全場，兩者**統計獨立**！

> **原文引用（PDF p.216）**
> "Fortunately, the two events Bi and Oi are independent. The event Oi depends only on the relative ordering of the values in positions 1 through i – 1, whereas Bi depends only on whether the value in position i is greater than the values in all other positions."

- 加總並用定積分夾擊調和級數（Appendix A Inequality A.19）：
  $$\Pr\{S\} = \sum_{i=k+1}^n \frac{1}{n}\cdot\frac{k}{i-1} = \frac{k}{n}\sum_{i=k+1}^n \frac{1}{i-1} \ge \frac{k}{n}\int_k^n \frac{1}{x}\,dx = \frac{k}{n}(\ln n - \ln k)$$
- 對下界 $(k/n)(\ln n - \ln k)$ 對 $k$ 微分令為 $0$，解得 $\ln k = \ln n - 1 \implies$ **$k = n/e$**，代回得成功機率下界 **$1/e \approx 36.8\%$**。

> **原文引用（PDF p.218）**
> "Thus, if you implement our strategy with k = n/e, you succeed in hiring the best-qualified applicant with probability at least 1/e."

**要記住的觀點**：面對「不可回頭的線上擇優」，先跳過前 $37\%$（$n/e$）建立標準，再選第一個打破紀錄的人，竟能保證至少 $37\%$（$1/e$）機率命中全場第一——與總人數 $n$ 多大完全無關！

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 5 章末的 *Chapter Notes*（PDF p.221–222）給出了機率方法、隨機演算法與秘書問題的歷史源頭與經典參考書：

- **機率方法與隨機演算法經典文獻**：**Bollobás**、**Hofri**、**Spencer** 涵蓋進階機率技巧；**Karp** 與 **Rabin** 綜述了隨機演算法的優勢；**Motwani & Raghavan** 則是隨機演算法的代表專書。
- **洗牌演算法起源**：本章的 `RANDOMLY-PERMUTE` 由 **Durstenfeld** 提出，改良自 **Fisher 與 Yates** 更早的程序（俗稱 Fisher–Yates shuffle）。
- **秘書問題與現代延伸**：僱用問題的各種變體在文獻中統稱為**「秘書問題（secretary problems）」**，後續研究如 **Ajtai, Meggido, and Waarts**，以及 **Kleinberg** 將秘書問題與**線上廣告拍賣（online ad auctions）**連結起來。

> **原文引用（PDF p.222）**
> "The RANDOMLY-PERMUTE procedure is by Durstenfeld [128], based on an earlier procedure by Fisher and Yates [143, p. 34]."

> **原文引用（PDF p.222）**
> "Several variants of the hiring problem have been widely studied. These problems are more commonly referred to as “secretary problems.” Examples of work in this area are the paper by Ajtai, Meggido, and Waarts [11] and another by Kleinberg [258], which ties the secretary problem to online ad auctions."

---

## 精選習題／思考題

- **★ Exercise 5.1-3**（PDF p.188–189）：手邊只有一個機率未知的偏心硬幣 `BIASED-RANDOM`（以機率 $p$ 出 1、$1-p$ 出 0），如何設計演算法輸出完全公正的 $0/1$（各 $1/2$）？期望執行時間是 $p$ 的什麼函數？（經典 von Neumann 去偏技巧。）
- **Exercise 5.2-5 & 5.2-6**（PDF p.194）：用指示隨機變數秒殺兩大經典題——**帽客問題（hat-check problem）**（$n$ 位客人隨機拿回帽子，期望幾人拿到自己的？答：1）與隨機排列的**期望逆序對數（expected inversions）**。
- **Exercise 5.3-5**（PDF p.201–202）：當 $n \gg m$ 時，如何只呼叫 **$m$ 次 `RANDOM`** 就從 $\{1, \dots, n\}$ 均勻抽出一個大小為 $m$ 的隨機子集 `RANDOM-SAMPLE(m, n)`（Floyd 抽樣法）？
- **Problem 5-1（Probabilistic counting）**（PDF p.219–220）：分析 R. Morris 的機率計數器——只用 $b$ 個位元如何以犧牲精確度為代價計數遠超過 $2^b - 1$ 的事件，並證明 $n$ 次 `INCREMENT` 後代表的期望值精確等於 $n$。
- **Problem 5-2（Searching an unsorted array）**（PDF p.220–221）：比較在未排序陣列中搜尋目標值 $x$ 的三種策略——`RANDOM-SEARCH`（有放回亂抽）、`DETERMINISTIC-SEARCH`（線性掃描）與 `SCRAMBLE-SEARCH`（先洗牌再掃描），分析 $k=0$、$k=1$、$k \ge 1$ 下的期望／平均與最壞時間，並決策該用哪一個。

---

## 我的整理：本章帶走的 5 句話

1. **機率分析看「輸入假設（average-case）」，隨機演算法靠「演算法自己丟骰子（expected）」**：後者能消滅所有針對特定輸入的敵對攻擊。
2. **「指示隨機變數 + 期望值線性性」是全書最重要的機率計算器**：拆成 $0/1$ 事件各自算機率再相加，**完全不需要隨機變數互相獨立**。
3. **寫原地洗牌永遠是 `swap A[i] with A[RANDOM(i, n)]`**：從未定案區抽樣才能保證 $1/n!$ 均勻性，單純證明「每元素落於各位置機率 $1/n$」並不足夠。
4. **記住四個關鍵尺度直覺**：掃描更新最大值約 **$\ln n$** 次、碰撞（生日悖論）發生在 **$\Theta(\sqrt{n})$**、收齊所有箱子（集券商）要 **$b \ln b$**、連擲硬幣最長連續正面是 **$\Theta(\lg n)$**。
5. **線上擇優的黃金比例是 $1/e$**：不可反悔時，先拒絕前 $n/e$ 人建立基準再錄取第一個破紀錄者，可保證至少 $1/e \approx 36.8\%$ 機率選到全場最佳。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.2 Getting Started（Loop Invariant）](ch02-getting-started.md) + [Ch.3 Characterizing Running Times（漸近與不等式）](ch03-characterizing-running-times.md) + [Appendices（A 級數積分、B 全序、C 機率基礎）](appendices.md) → **本章 `Ch.5 Probabilistic Analysis and Randomized Algorithms`** → [Ch.7 Quicksort（Randomized Quicksort）](ch07-quicksort.md) + [Ch.9 Medians and Order Statistics（RANDOMIZED-SELECT）](ch09-medians-and-order-statistics.md) + [Ch.11 Hash Tables（Balls and Bins 與雜湊分析）](ch11-hash-tables.md) + [Ch.27 Online Algorithms](ch27-online-algorithms.md)
- **另一本書對應**：Thareja 無對應章節（Thareja 偏重 C 語言資料結構實作，未專章講述機率分析與隨機演算法理論）
- **本專案實作對應**：本專案未實作
