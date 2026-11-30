# 第 3 章：Characterizing Running Times（刻畫執行時間與漸近記號）

> 對應原書 PDF p.85–118｜**完整版**

## 這章在幹嘛

第 2 章我們曾逐行把 Insertion Sort 的執行時間展開成冗長的多項式再丟掉低次項，但實務上幾乎不值得這樣硬算——只要輸入規模 $n$ 足夠大，決定勝負的永遠是**成長階數（order of growth）**。本章正式建立全書分析演算法效率的數學語言：**漸近記號（asymptotic notation）**，並備齊後續推導必用的標準函數與不等式工具箱。

整章分成三個層次循序推進：

1. **直覺入門與實戰（3.1）**：先以白話介紹 $O$、$\Omega$、$\Theta$ 三大記號，再示範如何「**不必算級數**」就用三分陣列法證出 Insertion Sort 的最壞時間為 $\Theta(n^2)$
2. **形式定義與運算規則（3.2）**：用集合嚴格定義 $O$、$\Omega$、$\Theta$ 與非緊界 $o$、$\omega$，證明 Theorem 3.1，釐清等式中的**匿名函數**語意、「合宜的符號濫用」，以及函數不滿足**三分律**的反例
3. **標準函數工具箱（3.3）**：總整理單調性、地板／天花板、模運算、多項式、指數、對數、階乘與 Stirling 逼近、迭代對數 $\lg^* n$ 與費氏數列的核心公式與成長階層

---

## 重點 1：漸近效率（Asymptotic Efficiency）與為何丟掉常數和低次項

當輸入規模 $n$ 夠大時，精確執行時間裡的**乘法常數**與**低次項**都會被 $n$ 本身的成長主導。只關注 $n \to \infty$ 時的成長階數，就是研究演算法的**漸近效率（asymptotic efficiency）**。

> **原文引用（PDF p.85）**
> "When we look at input sizes large enough to make relevant only the order of growth of the running time, we are studying the asymptotic efficiency of algorithms. That is, we are concerned with how the running time of an algorithm increases with the size of the input in the limit, as the size of the input increases without bound."

作者也先提醒一個重要觀念：漸近記號描述的是**一般數學函數**的成長行為，並不綁定於「執行時間」——它同樣可用來描述演算法的**空間使用量**，甚至任何與演算法無關的函數。

> **原文引用（PDF p.86）**
> "Before we get into specifics, bear in mind that the asymptotic notations we’ll see are designed so that they characterize functions in general. It so happens that the functions we are most interested in denote the running times of algorithms. But asymptotic notation can apply to functions that characterize some other aspect of algorithms (the amount of space they use, for example), or even to functions that have nothing whatsoever to do with algorithms."

**要記住的觀點**：漸近分析放棄極小輸入下的精確常數，換取在大規模輸入下直接比較演算法優劣的能力；它適用於任何函數（時間、空間皆可）。

---

## 重點 2：三大漸近記號的直覺——$O$、$\Omega$ 與 $\Theta$（3.1）

第 3.1 節先不拋出量詞公式，而是以多項式 $7n^3 + 100n^2 - 20n + 6$（主導項 $7n^3$）建立直覺（PDF p.87）：

- **$O$-notation（漸近上界）**：函數成長**不快於**某個速率。上述函數是 $O(n^3)$，同時也合法地屬於 $O(n^4), O(n^5), \dots$，亦即對任意常數 $c \ge 3$ 皆為 $O(n^c)$。
- **$\Omega$-notation（漸近下界）**：函數成長**至少快於**某個速率。上述函數是 $\Omega(n^3)$，同時也屬於 $\Omega(n^2), \Omega(n)$，即對任意常數 $c \le 3$ 皆為 $\Omega(n^c)$。
- **$\Theta$-notation（漸近緊界）**：函數在**上、下各差一個常數倍**（兩個常數不必相等）的夾擠內，精確以該速率成長。因為上述函數同時是 $O(n^3)$ 與 $\Omega(n^3)$，故為 $\Theta(n^3)$。

> **原文引用（PDF p.87）**
> "Θ-notation characterizes a tight bound on the asymptotic behavior of a function. It says that a function grows precisely at a certain rate, based—once again—on the highest-order term. Put another way, Θ-notation characterizes the rate of growth of the function to within a constant factor from above and to within a constant factor from below. These two constant factors need not be equal."

**要記住的觀點**：$O$ 像「天花板（可鬆）」、$\Omega$ 像「地板（可鬆）」、$\Theta$ 則是「上下同時夾緊」——三者都在表達函數與目標階數的相對成長關係。

---

## 重點 3：免算級數證 Insertion Sort 最壞 $\Theta(n^2)$——三分陣列法（3.1）

這是 CLRS 第 4 版新增的精彩示範：不展開第 2 章的 $\sum_{i=2}^{n} t_i$ 級數，只看偽代碼結構就直接夾出最壞時間 $\Theta(n^2)$（PDF p.88–90）。

```text
INSERTION-SORT(A, n)
1  for i = 2 to n
2      key = A[i]
3      // Insert A[i] into the sorted subarray A[1 : i - 1].
4      j = i - 1
5      while j > 0 and A[j] > key
6          A[j + 1] = A[j]
7          j = j - 1
8      A[j + 1] = key
```

- **上界 $O(n^2)$（對所有輸入皆成立）**：外層迴圈固定跑 $n - 1$ 次；內層 `while` 每次迭代花常數時間，最多跑 $i - 1 \le n - 1$ 次。因此內層總迭代次數最多 $(n - 1)(n - 1) < n^2$，所有情況的執行時間都是 $O(n^2)$。
- **最壞情況下界 $\Omega(n^2)$（三分陣列構造法，Fig. 3.1）**：要證明「最壞情況是 $\Omega(n^2)$」，只需**構造至少一種輸入**使其花至少 $c n^2$ 時間。假設 $n$ 是 $3$ 的倍數，把最大的 $n/3$ 個元素全放在前段 `A[1 : n/3]`；排序完成後它們必然落在後段 `A[2n/3 + 1 : n]`。因為第 6 行每次只能把元素往右搬一格，這 $n/3$ 個大元素**每一個都必須逐格穿越中間 $n/3$ 格** `A[n/3 + 1 : 2n/3]`，故第 6 行至少執行 $(n/3)(n/3) = n^2/9 = \Omega(n^2)$ 次！

![免算級數證 Insertion Sort 最壞下界 Ω(n²)：三分陣列法](images/ch03-insertion-sort-lower-bound.png)

> **原文引用（PDF p.89）**
> "By saying that the worst-case running time of an algorithm is Ω(n²), we mean that for every input size n above a certain threshold, there is at least one input of size n for which the algorithm takes at least cn² time, for some positive constant c. It does not necessarily mean that the algorithm takes at least cn² time for all inputs."

結合「全體上界 $O(n^2)$」與「最壞輸入下界 $\Omega(n^2)$」，不必在意常數分別是 $1$ 和 $1/9$，立刻得出 Insertion Sort 的**最壞執行時間**是 $\Theta(n^2)$（但並不是所有輸入皆 $\Theta(n^2)$，最佳情況仍是 $\Theta(n)$）。

**要記住的觀點**：證上界用「粗放放大」（如 $i - 1 < n$），證最壞下界用「構造瓶頸輸入」（如三分陣列），兩邊常數根本不用對齊就能靠夾擠拿到緊界 $\Theta$。

---

## 重點 4：$O$、$\Omega$、$\Theta$ 的正式集合定義與 Theorem 3.1（3.2）

3.2 節正式將三種記號定義為**函數集合**（PDF p.91–94）：

- $O(g(n)) = \{\, f(n) : \text{存在正常數 } c, n_0 \text{ 使對所有 } n \ge n_0 \text{ 皆有 } 0 \le f(n) \le c g(n) \,\}$
- $\Omega(g(n)) = \{\, f(n) : \text{存在正常數 } c, n_0 \text{ 使對所有 } n \ge n_0 \text{ 皆有 } 0 \le c g(n) \le f(n) \,\}$
- $\Theta(g(n)) = \{\, f(n) : \text{存在正常數 } c_1, c_2, n_0 \text{ 使對所有 } n \ge n_0 \text{ 皆有 } 0 \le c_1 g(n) \le f(n) \le c_2 g(n) \,\}$

![漸近記號的幾何直覺：O（上界）、Ω（下界）與 Θ（緊界）](images/ch03-asymptotic-bounds.png)

**隱藏前提——漸近非負（asymptotically nonnegative）**：定義裡的 $0 \le \dots$ 要求所有參與漸近記號的函數在 $n$ 夠大時必須 $\ge 0$，否則集合為空。

> **原文引用（PDF p.92）**
> "The definition of O(g(n)) requires that every function f(n) in the set O(g(n)) be asymptotically nonnegative: f(n) must be nonnegative whenever n is sufficiently large. (An asymptotically positive function is one that is positive for all sufficiently large n.) Consequently, the function g(n) itself must be asymptotically nonnegative, or else the set O(g(n)) is empty."

**三個經典代數驗算（$n_0$ 與 $c$ 的取捨直覺）**（PDF p.92–94）：
1. **$4n^2 + 100n + 500 = O(n^2)$**：兩邊除以 $n^2$ 得 $4 + 100/n + 500/n^2 \le c$。門檻取越小、常數越寬鬆（$n_0 = 1 \Rightarrow c = 604$；$n_0 = 10 \Rightarrow c = 19$；$n_0 = 100 \Rightarrow c = 5.05$）。
2. **$n^3 - 100n^2 \notin O(n^2)$**：假設成立並除以 $n^2$ 得 $n - 100 \le c$，但無論 $c$ 選多大，只要 $n > c + 100$ 就不成立，矛盾！
3. **$n^2/100 - 100n - 500 = \Omega(n^2)$**：除以 $n^2$ 得 $1/100 - 100/n - 500/n^2 \ge c$。只要 $n_0 \ge 10{,}005$ 就存在正 $c$（如 $n_0 = 10{,}005$ 時 $c = 2.49 \times 10^{-9}$；$n_0 = 100{,}000$ 時 $c = 0.0089$），$n_0$ 越大 $c$ 越逼近 $1/100$。

由三者定義直接導出全書最常用的夾擠橋樑——**Theorem 3.1**（PDF p.94，證明留作 Exercise 3.2-4）：

> **原文引用（PDF p.94）**
> "For any two functions f(n) and g(n), we have f(n) = Θ(g(n)) if and only if f(n) = O(g(n)) and f(n) = Ω(g(n))."

（證明關鍵一步：正向取 $c_1, c_2$ 各自滿足 $\Omega$ 與 $O$；反向設兩邊門檻為 $n_1, n_2$，取 $n_0 = \max\{n_1, n_2\}$ 即可讓兩邊不等式同時成立。）

---

## 重點 5：用漸近記號描述執行時間的精確用語與常見誤區（3.2）

寫複雜度敘述時有兩條鐵律：**盡可能精確，且絕不誇大適用範圍**（PDF p.94–96）。書中以 Insertion Sort 與 Merge Sort 做正反對照：

| 敘述 | 正確性 | 原因解析 |
|---|---|---|
| Insertion Sort **最壞情況**是 $O(n^2)$、$\Omega(n^2)$、$\Theta(n^2)$ | 正確（**最推薦 $\Theta(n^2)$**） | 三者皆真，但 $\Theta(n^2)$ 最精確 |
| Insertion Sort **最佳情況**是 $\Theta(n)$ | 正確（最推薦） | 已排序輸入確實為線性時間 |
| Insertion Sort **執行時間（未指明情況）**是 $\Theta(n^2)$ | **錯誤（誇大）** | 省略情況代表「全體輸入」，但最佳情況是 $\Theta(n)$ |
| Insertion Sort **執行時間（未指明情況）**是 $O(n^2)$ / $\Omega(n)$ | 正確 | 對所有輸入都至多 $n^2$、至少 $n$ |
| Merge Sort **執行時間（未指明情況）**是 $\Theta(n \lg n)$ | 正確 | 因為所有情況皆為 $\Theta(n \lg n)$，無須分情況 |

另一個工程師極常犯的錯誤，是把 $O$ 錯當成 $\Theta$ 來比較演算法快慢：

> **原文引用（PDF p.95）**
> "People occasionally conflate O-notation with Θ-notation by mistakenly using O-notation to indicate an asymptotically tight bound. They say things like “an O(n lg n)-time algorithm runs faster than an O(n²)-time algorithm.” Maybe it does, maybe it doesn’t. Since O-notation denotes only an asymptotic upper bound, that so-called O(n²)-time algorithm might actually run in Θ(n) time. You should be careful to choose the appropriate asymptotic notation. If you want to indicate an asymptotically tight bound, use Θ-notation."

此外，寫法也要追求「**最簡潔且最精確**」：若某演算法全體執行時間為 $3n^2 + 20n$，雖然 $O(n^3)$ 與 $\Theta(3n^2 + 20n)$ 在數學上都對，但前者太鬆、後者把成長階數埋進雜訊裡，遠不如直接寫 $\Theta(n^2)$。

**要記住的觀點**：$O/\Omega/\Theta$ 描述「上／下／緊界」，最好／最壞描述「哪種輸入」，兩者正交獨立；比較兩演算法誰漸近更快，需要緊界 $\Theta$（或上界對下界），光憑兩個 $O$ 無法斷言。

---

## 重點 6：等式中的匿名函數語意與「合宜的符號濫用」（3.2）

明明 $O(g(n))$ 是集合，為什麼全書都寫 $f(n) = O(g(n))$ 而不是 $f(n) \in O(g(n))$？因為把漸近記號放進算式裡可以大幅化簡推導（PDF p.96–98）：

1. **獨立出現在等號右側**（如 $4n^2 + 100n + 500 = O(n^2)$）：`=` 就表示集合從屬 `∈`。
2. **出現在算式內部**（如 $2n^2 + 3n + 1 = 2n^2 + \Theta(n)$ 或遞迴式 $T(n) = 2T(n/2) + \Theta(n)$）：漸近記號代表一個**匿名函數（anonymous function）** $f(n) \in \Theta(n)$。
   - 算式中出現幾次漸近記號，就代表幾個匿名函數。特別注意 $\sum_{i=1}^{n} O(i)$ 裡**只有一個**關於 $i$ 的匿名函數，跟寫成 $O(1) + O(2) + \dots + O(n)$（沒有乾淨語意）截然不同！
3. **出現在等號左側**（如 $2n^2 + \Theta(n) = \Theta(n^2)$）：規則是「**無論左側匿名函數怎麼選，右側都存在對應選法使等式成立**」，也就是右側提供比左側**更粗略**的資訊，因此可以合法串接等式（$2n^2 + 3n + 1 = 2n^2 + \Theta(n) = \Theta(n^2)$）。

> **原文引用（PDF p.97）**
> "No matter how the anonymous functions are chosen on the left of the equal sign, there is a way to choose the anonymous functions on the right of the equal sign to make the equation valid. ... In other words, the right-hand side of an equation provides a coarser level of detail than the left-hand side."

除了 `=` 濫用之外，書中還明確列出三種全書常見的**合宜濫用（proper abuses）**（PDF p.98–99）：
- **從上下文推斷趨近 $\infty$ 的變數**：寫 $f(n) = O(1)$ 時，常數 $1$ 裡看不到變數，需由上下文得知是 $n \to \infty$。
- **小輸入基底條件寫成 $T(n) = O(1)$ for $n < 3$**：按嚴格定義（只管 $n \ge n_0$）這句其實無意義，但慣例代表「存在匿名正常數 $c$，使得當 $n < 3$ 時 $T(n) \le c$」。
- **部分定義域函數**：例如只對 $n$ 為 $2$ 的冪次定義的演算法，不等式預設只在定義域內對所有 $n \ge n_0$ 成立。

> **原文引用（PDF p.99）**
> "In mathematics, it’s okay — and often desirable — to abuse a notation, as long as we don’t misuse it. If we understand precisely what is meant by the abuse and don’t draw incorrect conclusions, it can simplify our mathematical language, contribute to our higher-level understanding, and help us focus on what really matters."

**要記住的觀點**：漸近等式不是對稱的等號，而是「從細到粗」的單向涵蓋（左側任意選法都能被右側接住）；寫遞迴基底 $T(n) = \Theta(1)$ 時心裡要知道它只是省去幫常數命名。

---

## 重點 7：非緊的嚴格界——$o$（little-oh）與 $\omega$（little-omega）（3.2）

$O$-notation 的上界可能是緊的（$2n^2 = O(n^2)$），也可能不緊（$2n = O(n^2)$）。若要明確表達「**嚴格不緊**」的上界或下界，就用小寫 $o$ 與 $\omega$（PDF p.99–101）：

- **$o(g(n))$（little-oh）**：$\{\, f(n) : \text{\textbf{對任意}正常數 } c > 0\text{，皆存在 } n_0 > 0 \text{ 使 } \forall n \ge n_0,\; 0 \le f(n) < c g(n) \,\}$
  - 等價極限直覺：$\displaystyle\lim_{n \to \infty} \frac{f(n)}{g(n)} = 0$（$f(n)$ 相對於 $g(n)$ 變得微不足道）。例：$2n = o(n^2)$，但 $2n^2 \neq o(n^2)$。
- **$\omega(g(n))$（little-omega）**：$\{\, f(n) : \text{\textbf{對任意}正常數 } c > 0\text{，皆存在 } n_0 > 0 \text{ 使 } \forall n \ge n_0,\; 0 \le c g(n) < f(n) \,\}$
  - 等價關係：$f(n) \in \omega(g(n)) \iff g(n) \in o(f(n))$；若極限存在則 $\displaystyle\lim_{n \to \infty} \frac{f(n)}{g(n)} = \infty$。例：$n^2/2 = \omega(n)$，但 $n^2/2 \neq \omega(n^2)$。

> **原文引用（PDF p.100）**
> "The definitions of O-notation and o-notation are similar. The main difference is that in f(n) = O(g(n)), the bound 0 ≤ f(n) ≤ cg(n) holds for some constant c > 0, but in f(n) = o(g(n)), the bound 0 ≤ f(n) < cg(n) holds for all constants c > 0."

**要記住的觀點**：大寫 $O/\Omega$ 只要「**存在某個**」常數 $c$ 罩住就行；小寫 $o/\omega$ 要求「**無論 $c$ 多小／多大**」終究會被甩開——量詞從 $\exists c$ 變成 $\forall c$，把等階函數徹底排除。

---

## 重點 8：函數比較的代數性質與「三分律失效」（3.2）

對漸近正函數 $f(n), g(n), h(n)$，五種記號幾乎完整繼承了實數大小的關係性質（PDF p.101–102）：

- **遞移性（Transitivity）**：$O, \Omega, \Theta, o, \omega$ 五者全部成立。
- **反身性（Reflexivity）**：$f = \Theta(f)$、$f = O(f)$、$f = \Omega(f)$（$o, \omega$ 不具反身性）。
- **對稱性（Symmetry）**：$f = \Theta(g) \iff g = \Theta(f)$。
- **轉置對稱性（Transpose symmetry）**：$f = O(g) \iff g = \Omega(f)$；$f = o(g) \iff g = \omega(f)$。

因此直覺上可把五個記號對應成實數比較：$O \leftrightarrow \le$、$\Omega \leftrightarrow \ge$、$\Theta \leftrightarrow =$、$o \leftrightarrow <$、$\omega \leftrightarrow >$。

**但有一個實數性質徹底失效——三分律（Trichotomy）**：任意兩實數必滿足 $a < b$、$a = b$ 或 $a > b$ 之一，但**並非任意兩函數都能漸近比較**！原書的經典反例是 $n$ 與 $n^{1 + \sin n}$：因為指數 $1 + \sin n$ 在 $0$ 與 $2$ 之間無限震盪，$n^{1 + \sin n}$ 時而降到 $1$、時而飆到 $n^2$，所以既不是 $O(n)$ 也不是 $\Omega(n)$。

> **原文引用（PDF p.102）**
> "Although any two real numbers can be compared, not all functions are asymptotically comparable. That is, for two functions f(n) and g(n), it may be the case that neither f(n) = O(g(n)) nor f(n) = Ω(g(n)) holds. For example, we cannot compare the functions n and n^(1 + sin n) using asymptotic notation, since the value of the exponent in n^(1 + sin n) oscillates between 0 and 2, taking on all values in between."

**要記住的觀點**：實數比較是全序，但函數的漸近比較只是**偏序**——當函數劇烈震盪時，$O$ 與 $\Omega$ 可能兩者都不成立。

---

## 重點 9：標準函數工具箱（上）——單調性、地板／天花板、模運算與多項式（3.3）

第 3.3 節（PDF p.103–105）列出後續分析遞迴式與資料結構時反覆用到的基礎性質：

- **單調性（Monotonicity）**：$m \le n \Rightarrow f(m) \le f(n)$ 為單調遞增（monotonically increasing），將兩側改嚴格不等號 `<` 則為嚴格遞增（strictly increasing）；遞減同理。
- **地板與天花板（Floors & Ceilings）**：$\lfloor x \rfloor$ 與 $\lceil x \rceil$ 皆單調遞增，核心恆等式（3.1–3.8）：
  - 夾擠：$x - 1 < \lfloor x \rfloor \le x \le \lceil x \rceil < x + 1$（eq 3.2）；負號互換：$-\lfloor x \rfloor = \lceil -x \rceil$（eq 3.3）
  - 嵌套除法（分析分治遞迴樹超常用）：對實數 $x \ge 0$ 與正整數 $a, b$，有 $\lceil \lceil x/a \rceil / b \rceil = \lceil x / (ab) \rceil$ 與 $\lfloor \lfloor x/a \rfloor / b \rfloor = \lfloor x / (ab) \rfloor$（eq 3.5–3.6）
  - 整數除法界線：$\lceil a/b \rceil \le (a + b - 1)/b$、$\lfloor a/b \rfloor \ge (a - b + 1)/b$（eq 3.7–3.8）
- **模運算（Modular Arithmetic）**：$a \bmod n = a - n \lfloor a/n \rfloor$，即使 $a$ 為負數也保證 $0 \le a \bmod n < n$（注意：與 C 語言 `%` 對負數取向零餘數不同）；餘數相同時書中寫 $a = b \pmod n$（等價於 $n \mid (b - a)$）。
- **多項式（Polynomials）**：$d$ 次多項式 $p(n) = \sum_{i=0}^{d} a_i n^i$（$a_d \ne 0$）漸近正的充要條件是 $a_d > 0$，此時直接有 $p(n) = \Theta(n^d)$。若存在常數 $k$ 使 $f(n) = O(n^k)$，稱 $f(n)$ 為**多項式有界（polynomially bounded）**。

> **原文引用（PDF p.105）**
> "A polynomial is asymptotically positive if and only if ad > 0. For an asymptotically positive polynomial p(n) of degree d, we have p(n) = Θ(n^d). ... We say that a function f(n) is polynomially bounded if f(n) = O(n^k) for some constant k."

---

## 重點 10：標準函數工具箱（中）——指數、對數與核心成長階層（3.3）

指數與對數的相對成長速度，幾乎貫穿全書每一個複雜度比較（PDF p.106–108）：

- **指數壓倒一切多項式（eq 3.13）**：對任意常數 $a > 1$ 與 $b$，$\displaystyle\lim_{n\to\infty} \frac{n^b}{a^n} = 0$，即 **$n^b = o(a^n)$**。
- **$e^x$ 逼近不等式（機率與攤還分析必備）**：
  - 對所有實數 $x$：$1 + x \le e^x$（eq 3.14，僅 $x = 0$ 取等號）
  - 當 $|x| \le 1$：$1 + x \le e^x \le 1 + x + x^2$（eq 3.15），故 $x \to 0$ 時 $e^x = 1 + x + \Theta(x^2)$（注意這裡是 $x \to 0$ 的漸近記號！）
  - 極限定義：$\lim_{n\to\infty} (1 + x/n)^n = e^x$（eq 3.16）
- **CLRS 對數記號約定**：$\lg n = \log_2 n$、$\ln n = \log_e n$、$\lg^k n = (\lg n)^k$、$\lg \lg n = \lg(\lg n)$；**沒有括號時，對數只作用於緊鄰的下一項**（$\lg n + 1$ 意思是 $(\lg n) + 1$，而非 $\lg(n + 1)$）。
- **對數關鍵恆等式**：
  - 換底公式 $\log_b a = \frac{\log_c a}{\log_c b}$（eq 3.19）：說明切換常數底數只差常數倍，所以在 $O/\Theta$ 裡通常統一寫 $\lg n$。
  - 底數交換 $a^{\log_b c} = c^{\log_b a}$（eq 3.21）：推導 Master Theorem 與樹高換算的利器。
  - 夾擠不等式（$x > -1$）：$\frac{x}{1 + x} \le \ln(1 + x) \le x$（eq 3.23）。
- **多項式壓倒一切多對數（eq 3.24）**：若 $f(n) = O(\lg^k n)$ 稱為**多對數有界（polylogarithmically bounded）**。把 eq (3.13) 的 $n$ 換成 $\lg n$、$a$ 換成 $2^a$，立刻證得對任意 $a > 0$ 與 $b$：**$\lg^b n = o(n^a)$**（例如 $\lg^{100} n$ 終究輸給 $n^{0.01}$）。

> **原文引用（PDF p.106）**
> "Thus, any exponential function with a base strictly greater than 1 grows faster than any polynomial function."

> **原文引用（PDF p.108）**
> "By equation (3.19), changing the base of a logarithm from one constant to another changes the value of the logarithm by only a constant factor. Consequently, we often use the notation “lg n” when we don’t care about constant factors, such as in O-notation. ... Thus, any positive polynomial function grows faster than any polylogarithmic function."

**要記住的觀點**：記牢兩條黃金壓制律——**多對數 $\prec$ 任意正次方多項式 $\prec$ 任意底數 $>1$ 的指數**（$\lg^b n = o(n^a)$、$n^b = o(c^n)$）；以及在漸近分析裡對數底數可忽略，但指數底數絕對不能忽略（$2^n \ne \Theta(3^n)$）。

---

## 重點 11：標準函數工具箱（下）——階乘與 Stirling 逼近、$\lg^* n$ 與費氏數列（3.3）

本章最後三個「進階函數」都在後面章節扮演關鍵角色（PDF p.109–112）：

1. **階乘（Factorials）與 Stirling 逼近**：
   - 粗上界 $n! \le n^n$，而 **Stirling's approximation**（eq 3.25）給出緊逼近，Robbins 界（eq 3.29）更給出精確誤差夾擠：
     $$n! = \sqrt{2\pi n}\left(\frac{n}{e}\right)^n \left(1 + \Theta\!\left(\frac{1}{n}\right)\right) = \sqrt{2\pi n}\left(\frac{n}{e}\right)^n e^{\alpha_n}, \quad \frac{1}{12n+1} < \alpha_n < \frac{1}{12n}$$
   - 由 Stirling 逼近導出三條必背結論（eq 3.26–3.28）：$n! = o(n^n)$、$n! = \omega(2^n)$，以及第 8 章證明比較排序下界的核心工具 **$\lg(n!) = \Theta(n \lg n)$**。
2. **函數迭代 $f^{(i)}(n)$ 與迭代對數 $\lg^* n$（Iterated Logarithm）**：
   - $f^{(i)}(n)$ 表示對 $n$ 連續套用函數 $f$ 共 $i$ 次（$f^{(0)}(n) = n$）。定義 $\lg^* n = \min \{i \ge 0 : \lg^{(i)} n \le 1\}$，即「對 $n$ 連取幾次 $\lg$ 才會降到 $\le 1$」。
   - 它成長得慢到超乎想像：$\lg^* 2 = 1$、$\lg^* 4 = 2$、$\lg^* 16 = 3$、$\lg^* 65536 = 4$、$\lg^*(2^{65536}) = 5$。

> **原文引用（PDF p.110）**
> "Be sure to distinguish lg^(i) n (the logarithm function applied i times in succession, starting with argument n) from lg^i n (the logarithm of n raised to the ith power). ... Since the number of atoms in the observable universe is estimated to be about 10^80, which is much less than 2^65536 = 10^(65536/lg 10) ≈ 10^19,728, we rarely encounter an input size n for which lg* n > 5."

3. **費氏數列（Fibonacci Numbers）**：
   - 遞迴定義 $F_0 = 0, F_1 = 1, F_i = F_{i-1} + F_{i-2}$；與特徵方程 $x^2 = x + 1$ 的兩根——黃金比例 $\phi = \frac{1+\sqrt{5}}{2} \approx 1.61803$ 與共軛 $\hat{\phi} = \frac{1-\sqrt{5}}{2} \approx -0.61803$ 綁定（eq 3.32–3.33）：
     $$F_i = \frac{\phi^i - \hat{\phi}^i}{\sqrt{5}} = \left\lfloor \frac{\phi^i}{\sqrt{5}} + \frac{1}{2} \right\rfloor$$
   - 因為 $|\hat{\phi}| < 1$ 使得 $|\hat{\phi}^i| / \sqrt{5} < 1/2$，直接把 $\phi^i / \sqrt{5}$ 四捨五入就能精確得到 $F_i$，也證實費氏數列是以 $\Theta(\phi^i)$ **指數成長**。

**要記住的觀點**：$\lg(n!) = \Theta(n \lg n)$ 是比較排序下界的基石；$\lg^* n$ 實務上幾乎是 $\le 5$ 的常數；費氏數列是指數成長 $\Theta(\phi^i)$。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 3 章末的 *Chapter Notes*（PDF p.117–118）梳理了漸近記號跨越百年的歷史演進與學界變體：

- **符號起源**：**P. Bachmann**（1892）在數論著作中最早引入 $O$-notation；**E. Landau**（1909）在質數分布研究中發明 $o$-notation；**Donald Knuth**（1976）大力推廣 $\Omega$ 與 $\Theta$，以矯正文獻裡把 $O$ 同時拿來當上界與下界（或緊界）的草率習慣。
- **Soft-oh $\tilde{O}$ 記號**：由 Babai、Luks 與 Seress 引入（原寫作 $O\sim$），用來忽略多對數因子（見 Problem 3-6）。部分現代作者改定義 $\tilde{O}(g(n))$ 為忽略 $\lg g(n)$ 的多對數因子而非 $\lg n$（在此定義下 $n 2^n = \tilde{O}(2^n)$ 成立，但在 Problem 3-6 定義下不成立）。
- **其他文獻差異**：部分作者允許函數不需漸近非負，改對絕對值 $|f(n)|$ 加界；精確階乘界 eq (3.29) 歸功於 Robbins。

> **原文引用（PDF p.117–118）**
> "Knuth [259] traces the origin of the O-notation to a number-theory text by P. Bachmann in 1892. The o-notation was invented by E. Landau in 1909 for his discussion of the distribution of prime numbers. The Ω and Θ notations were advocated by Knuth [265] to correct the popular, but technically sloppy, practice in the literature of using O-notation for both upper and lower bounds."

---

## 精選習題／思考題

- **Exercise 3.2-2 & 3.2-5**（PDF p.102–103）：解釋為什麼「演算法 $A$ 的執行時間至少為 $O(n^2)$」毫無意義；並證明演算法執行時間為 $\Theta(g(n))$ 的充要條件是「最壞時間為 $O(g(n))$ 且最佳時間為 $\Omega(g(n))$」。
- **Exercise 3.2-7**（PDF p.103）：將單參數的 $O, \Omega, \Theta$ 推廣到雙獨立參數 $g(n, m)$（例如圖論演算法的 $V$ 與 $E$）。
- **Exercise 3.3-4 & ★ 3.3-5**（PDF p.112）：證明 $a^{\log_b c} = c^{\log_b a}$、$\lg(n!) = \Theta(n \lg n)$、$\lg(\Theta(n)) = \Theta(\lg n)$；判斷 $\lceil \lg n \rceil!$ 與 $\lceil \lg \lg n \rceil!$ 是否為多項式有界。
- **Problem 3-3（Ordering by asymptotic growth rates）**（PDF p.114）：將 $30$ 個經典函數（含 $n^{1/\lg n}$、$(\lg n)^{\lg n}$、$2^{\lg^* n}$、$\lg(n!)$ 等）按成長階數由大到小排序並劃分 $\Theta$ 等價類，再構造一個與這 $30$ 個函數全部不可比較的非負函數。
- **Problem 3-6（Variations on $O$ and $\Omega$）**（PDF p.116–117）：探討文獻中三種替代定義——「無限多點成立的 $\overset{\infty}{\Omega}$」、「取絕對值的 $O'$」與「忽略對數因子的軟大 O（$\tilde{O}$）」，並檢驗它們是否仍滿足 Theorem 3.1。

---

## 我的整理：本章帶走的 5 句話

1. **界線與情況是兩回事**：$O/\Omega/\Theta$ 決定上／下／緊界，最佳／最壞決定哪一種輸入；要宣稱「演算法 $A$ 漸近快於 $B$」，必須使用緊界 $\Theta$（不可光靠兩個 $O$）。
2. **緊界靠分開夾擠，不必算精確總和**：用粗放上界證 $O$、構造瓶頸輸入證 $\Omega$（如三分陣列法），再靠 Theorem 3.1 合併成 $\Theta$，兩側常數不必相等。
3. **等式中的漸近記號是「從細到粗」的匿名函數**：右側可以吸收左側低次項，但不可倒過來寫；$o/\omega$ 把量詞從 $\exists c$ 升級成 $\forall c$，嚴格排除同階函數。
4. **背熟四大成長壓制階層**：$\lg^* n \prec \lg^b n \prec n^a \prec c^n \prec n! \prec n^n$（對 $a > 0, c > 1$）；對數換底只差常數倍，但指數換底會直接跨階。
5. **兩個必記的特別事實**：函數漸近比較不滿足三分律（$n$ 與 $n^{1+\sin n}$ 不可比）；Stirling 逼近給出的 $\lg(n!) = \Theta(n \lg n)$ 是日後比較排序下界的核心。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.2 Getting Started](ch02-getting-started.md)（Insertion Sort 與 Merge Sort 執行時間分析）→ **本章 `Ch.3 Characterizing Running Times`** → [Ch.4 Divide-and-Conquer](ch04-divide-and-conquer.md)（遞迴式與 Master Theorem）+ [Ch.5 Probabilistic Analysis](ch05-probabilistic-analysis.md) + [Ch.8 Sorting in Linear Time](ch08-sorting-in-linear-time.md)（以 $\lg(n!) = \Theta(n \lg n)$ 證比較排序下界）+ [Ch.19 Disjoint Sets](ch19-disjoint-sets.md)（$\lg^* n$ 與反阿克曼函數）+ [Appendices](appendices.md)（級數與數學工具）
- **另一本書對應**：[Thareja 第 2 章 Introduction to Data Structures and Algorithms](../thareja/ch02-intro-ds-algo.md)（2.5 時間空間複雜度與 Big-O / $\Omega$ / $\Theta$）
  - **關鍵差異**：CLRS 第 3 章把漸近記號與最佳／最壞情況嚴格解耦，給出集合形式定義、三分陣列下界法、匿名函數運算規則、三分律反例與完整 3.3 函數工具箱（Stirling、$\lg^* n$、費氏閉式解）；Thareja 第 2 章偏重直覺速查與演算法時間／空間入門，且容易把 $O/\Omega$ 與最壞／最佳情況混為一談（實務概念與精確用語應以 CLRS 本章為準）。
- **本專案實作對應**：[01-complexity/README.md](../../01-complexity/README.md)（含 `complexity.c` 實測 $O(1), O(\lg n), O(\sqrt{n}), O(n), O(n \lg n), O(n^2)$ 迴圈計數與動態陣列攤銷模擬、`test_complexity.c` 驗證成長比例，以及 4 題 LeetCode 複雜度優化題解）
