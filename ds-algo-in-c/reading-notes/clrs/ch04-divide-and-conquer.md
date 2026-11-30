# 第 4 章：Divide-and-Conquer（分治法與遞迴式求解）

> 對應原書 PDF p.119–183｜**完整版**

## 這章在幹嘛

這章以「方陣乘法」為案例演練**分治法（Divide-and-Conquer）**設計典範，並完整建立一套分析遞迴演算法時間複雜度的數學工具箱。第 4 版已將第 3 版的最大子陣列移出，把重心完全集中在「矩陣乘法加速」與「四大遞迴式求解法」兩大主軸。

整章的推進是一條由案例引出工具、再由直覺深入嚴格證明的五步脈絡：

1. **分治設計案例（4.1–4.2）**：從直覺 $\Theta(n^3)$ 的 8 路分治矩陣乘法，推進到 **Strassen 演算法**——把 8 次子矩陣乘法壓成 7 次，一舉打破 $\Theta(n^3)$ 門檻至 $\Theta(n^{\lg 7}) = O(n^{2.81})$
2. **替代法（4.3）**：最通用的歸納驗證法，學會「減去低階項」與避開漸近符號陷阱
3. **遞迴樹法（4.4）**：把遞迴展開成樹狀成本分布，幫自己「猜出好答案」，並處理不平衡切分
4. **主定理與其證明（4.5–★4.6）**：公式化秒殺 $T(n)=aT(n/b)+f(n)$，並用「連續主定理」拆解三情況背後的數學本質
5. **Akra-Bazzi 法與取整條件（★4.7）**：推廣到不等大小子問題，並給出何時能安全忽略 $\lfloor \cdot \rfloor / \lceil \cdot \rceil$ 的充要直覺

---

## 重點 1：分治法三步驟與「演算法遞迴式」的慣例

分治演算法遞迴地求解問題：當問題小到進入**基底情況（base case）**就直接解；否則在**遞迴情況（recursive case）**執行三步驟（PDF p.119）：

- **Divide（切分）**：把問題拆成一或多個同類、規模較小的子問題
- **Conquer（征服）**：遞迴求解各子問題
- **Combine（合併）**：將子問題的解組合成原問題的解

> **原文引用（PDF p.119）**
> "A divide-and-conquer algorithm breaks down a large problem into smaller subproblems, which themselves may be broken down into even smaller subproblems, and so forth. The recursion bottoms out when it reaches a base case and the subproblem is small enough to solve directly without further recursing."

為了用數學描述分治演算法的最壞執行時間，CLRS 第 4 版正式定義了**演算法遞迴式（algorithmic recurrence）**（PDF p.120–121）：對所有夠大的門檻常數 $n_0 > 0$，同時滿足：
1. 對所有 $n < n_0$，皆有 $T(n) = \Theta(1)$（小輸入花常數時間）。
2. 對所有 $n \ge n_0$，每一條遞迴路徑都能在**有限次**呼叫內終止於基底情況。

基於此定義，本書確立三項書寫慣例（PDF p.122）：
- **省略基底情況**：未明寫 base case 的遞迴式，一律視為演算法遞迴式（可自由挑選夠大的 $n_0$）。
- **省略上下取整（floors / ceilings）**：絕大多數分治遞迴式的漸近解不因省略 $\lfloor \cdot \rfloor / \lceil \cdot \rceil$ 而改變（嚴格條件見 4.7 節）。
- **不等式遞迴式**：$T(n) \le \cdots$ 只給上界（寫 $O$），$T(n) \ge \cdots$ 只給下界（寫 $\Omega$）。

> **原文引用（PDF p.122）**
> "Whenever a recurrence is stated without an explicit base case, we assume that the recurrence is algorithmic. That means you're free to pick any sufficiently large threshold constant n0 for the range of base cases where T (n) = Θ(1)."

**要記住的觀點**：演算法遞迴式保證了「小規模常數時間＋有限步終止」，所以分析時通常可安心省略基底條件與取整符號，專注於漸近主導項。

---

## 重點 2：方陣乘法的分治嘗試——為什麼 8 次遞迴沒有變快？（4.1）

標準三層迴圈 `MATRIX-MULTIPLY(A, B, C, n)` 計算 $C = C + A \cdot B$（將乘積累加進既有矩陣 $C$，若只需 $A \cdot B$ 則先以 $\Theta(n^2)$ 清零 $C$），總時間顯然是 $\Theta(n^3)$（PDF p.126）。

改用分治法（先假設 $n$ 為 2 的冪次）：把 $n \times n$ 矩陣 $A, B, C$ 各切成四塊 $n/2 \times n/2$ 子矩陣，展開後得到四組子矩陣方程式：
$$C_{11} = A_{11}B_{11} + A_{12}B_{21}, \quad C_{12} = A_{11}B_{12} + A_{12}B_{22}$$
$$C_{21} = A_{21}B_{11} + A_{22}B_{21}, \quad C_{22} = A_{21}B_{12} + A_{22}B_{22}$$

切分子矩陣有兩種實作方式（PDF p.127–128）：
1. **配置暫存空間並複製**：複製 $3n^2$ 個元素花 $\Theta(n^2)$。
2. **索引計算（index calculations）**：只算子矩陣在原陣列中的位移與範圍，**完全不搬動元素**，耗時 $\Theta(1)$，且寫入子矩陣就是直接就地更新原矩陣 $C$。

> **原文引用（PDF p.128）**
> "The second approach uses index calculations and is faster and more practical. A submatrix can be specified within a matrix by indicating where within the matrix the submatrix lies without touching any matrix elements. Partitioning a matrix (or recursively, a submatrix) only involves arithmetic on this location information, which has constant size independent of the size of the matrix."

善用「累加至 $C$」加上「索引計算」，`MATRIX-MULTIPLY-RECURSIVE` 甚至**不需要額外的 Combine 步驟**（PDF p.128–129）：

```text
MATRIX-MULTIPLY-RECURSIVE(A, B, C, n)
 1  if n == 1
 2      c11 = c11 + a11 * b11
 3      return
 4  partition A, B, C into n/2 x n/2 submatrices via index calculations   // Θ(1)
 5  MATRIX-MULTIPLY-RECURSIVE(A11, B11, C11, n/2)   // 前 4 次算第一項
 6  MATRIX-MULTIPLY-RECURSIVE(A11, B12, C12, n/2)
 7  MATRIX-MULTIPLY-RECURSIVE(A21, B11, C21, n/2)
 8  MATRIX-MULTIPLY-RECURSIVE(A21, B12, C22, n/2)
 9  MATRIX-MULTIPLY-RECURSIVE(A12, B21, C11, n/2)   // 後 4 次直接累加第二項
10  MATRIX-MULTIPLY-RECURSIVE(A12, B22, C12, n/2)
11  MATRIX-MULTIPLY-RECURSIVE(A22, B21, C21, n/2)
12  MATRIX-MULTIPLY-RECURSIVE(A22, B22, C22, n/2)
```

其遞迴式為 $T(n) = 8T(n/2) + \Theta(1)$，解出來仍是 $\Theta(n^3)$（即使用 $\Theta(n^2)$ 複製切分也是 $\Theta(n^3)$，見 Exercise 4.1-3）。為什麼非遞迴項只有 $\Theta(1)$，卻比 Merge Sort 的 $2T(n/2) + \Theta(n) = \Theta(n \lg n)$ 慢這麼多？關鍵在於**分支因子（branching factor）**：每個內部節點生出 **8 個子節點**而非 2 個，遞迴樹變得極度茂密（bushier），葉節點總數暴衝到 $8^{\lg n} = n^3$。

> **原文引用（PDF p.130）**
> "In comparison, for the recurrence (4.9) for MATRIX-MULTIPLY-RECURSIVE, each internal node in the recursion tree has eight children, not two, leading to a 'bushier' recursion tree with many more leaves, despite the fact that the internal nodes are each much smaller."

**要記住的觀點**：套上分治外殼不會自動加速；若子問題分支數過高（8 路），龐大的葉節點數量就會直接鎖死複雜度。

---

## 重點 3：Strassen 演算法——用加減法換掉 1 次乘法，打破 $\Theta(n^3)$（4.2）

1969 年 Volker Strassen 證明了方陣乘法可以做到 $o(n^3)$。核心思想只有一句話：**用多做常數次矩陣加減法（$\Theta(n^2)$），換取把遞迴乘法從 8 次壓成 7 次**，讓遞迴樹沒那麼茂密（less bushy）（PDF p.131–132）。

CLRS 給了一個極好的代數直覺：算 $x^2 - y^2$ 原本要 2 次乘法＋1 次減法；改寫成 $(x+y)(x-y)$ 只要 **1 次乘法＋2 次加減法**。當 $x, y$ 是大矩陣時，乘法遠比加減昂貴，這筆交易非常划算（PDF p.132）。

> **原文引用（PDF p.132）**
> "The key to Strassen's method is to use the divide-and-conquer idea from the MATRIX-MULTIPLY-RECURSIVE procedure, but make the recursion tree less bushy. We'll actually increase the work for each divide and combine step by a constant factor, but the reduction in bushiness will pay off."

Strassen 演算法四步驟（同樣計算 $C = C + A \cdot B$，$n$ 為 2 的冪次，PDF p.133–136）：
1. **切分（$\Theta(1)$）**：$n=1$ 直接算純量乘加；否則用索引計算把 $A, B, C$ 各切成 4 塊 $n/2 \times n/2$ 子矩陣。
2. **構造 10 個和差矩陣 $S_1 \dots S_{10}$（$\Theta(n^2)$）**：例如 $S_1 = B_{12} - B_{22}$、$S_2 = A_{11} + A_{12}$、…、$S_5 = A_{11} + A_{22}$、$S_6 = B_{11} + B_{22}$ 等，並配置且清零 $P_1 \dots P_7$。
3. **遞迴計算 7 個子矩陣乘積 $P_1 \dots P_7$（$7T(n/2)$）**：
   - $P_1 = A_{11} \cdot S_1$，$P_2 = S_2 \cdot B_{22}$，$P_3 = S_3 \cdot B_{11}$，$P_4 = A_{22} \cdot S_4$
   - $P_5 = S_5 \cdot S_6$，$P_6 = S_7 \cdot S_8$，$P_7 = S_9 \cdot S_{10}$
4. **加減組回 $C_{11} \dots C_{22}$（$\Theta(n^2)$）**：展開後所有不需要的交叉項恰好正負相消：
   - $C_{11} = C_{11} + P_5 + P_4 - P_2 + P_6$
   - $C_{12} = C_{12} + P_1 + P_2$
   - $C_{21} = C_{21} + P_3 + P_4$
   - $C_{22} = C_{22} + P_5 + P_1 - P_3 - P_7$

（備註：步驟 2 做 10 次加減；步驟 4 若算純乘積 $A \cdot B$ 用 8 次加減，合計 18 次；若累加到既有 $C$ 則為 12 次加減，原書 PDF p.136 兩處皆有提及。）

> **原文引用（PDF p.136）**
> "We can see that Strassen's remarkable algorithm, comprising steps 1–4, produces the correct matrix product using 7 submatrix multiplications and 18 submatrix additions."

總遞迴式為 $T(n) = 7T(n/2) + \Theta(n^2)$，套用主定理 Case 1 得到 $T(n) = \Theta(n^{\lg 7}) = O(n^{2.81})$（因 $\lg 7 \approx 2.807355$）。

**要記住的觀點**：雖然每層額外開銷從 $\Theta(1)$ 暴增到 $\Theta(n^2)$，但把每一層的分支數從 8 降為 7 產生指數級複利，徹底擊敗 $\Theta(n^3)$。

---

## 重點 4：替代法（Substitution Method）——猜測、歸納與減去低階項（4.3）

**替代法**是本章最通用也最嚴謹的求解工具，分兩步（PDF p.138）：
1. 帶著待定符號常數（如 $c, n_0$），**猜測**解的形式。
2. 用**數學歸納法**將猜測代入遞迴式右側（故名「替代」），證出該形式成立並定出常數條件。

實務建議：**別一次直接證 $\Theta$**，應該分開證一次上界 $O$ 與一次下界 $\Omega$，再合起來得 $\Theta$。

> **原文引用（PDF p.138）**
> "You can use the substitution method to establish either an upper or a lower bound on a recurrence. It's usually best not to try to do both at the same time. That is, rather than trying to prove a Θ-bound directly, first prove an O-bound, and then prove an Ω-bound."

**標準示範**（PDF p.138–139）：對 $T(n) = 2T(\lfloor n/2 \rfloor) + \Theta(n)$，假設 $T(n) \le cn \lg n$：
$$T(n) \le 2(c\lfloor n/2 \rfloor \lg \lfloor n/2 \rfloor) + \Theta(n) \le cn \lg(n/2) + \Theta(n) = cn \lg n - cn + \Theta(n) \le cn \lg n$$
只要 $c$ 夠大讓 $cn$ 壓過 $\Theta(n)$ 隱藏的常數即成立；基底情況則需蓋住整段 $[n_0, 2n_0)$（例如取 $n_0 = 2$，令 $c = \max\{T(2), T(3)\}$ 蓋住 $n=2, 3$，因 $n=1$ 時 $\lg 1 = 0$ 無法壓住正數）。

**進階神技——減去低階項（Subtracting a lower-order term）**（PDF p.141–142）：
對 $T(n) = 2T(n/2) + \Theta(1)$，正確答案確實是 $O(n)$，但若直接假設 $T(n) \le cn$ 會卡關：
$$T(n) \le 2(c(n/2)) + \Theta(1) = cn + \Theta(1) \not\le cn$$
反直覺的解法不是把猜測放寬成 $O(n^2)$，而是**強化歸納假設**——改猜 $T(n) \le cn - d$（$d \ge 0$）：
$$T(n) \le 2(c(n/2) - d) + \Theta(1) = cn - 2d + \Theta(1) = (cn - d) - (d - \Theta(1)) \le cn - d$$
為什麼有效？因為右側有**超過 1 次遞迴呼叫**，減掉的 $d$ 會被乘以係數 2，多扣出來的那個 $-d$ 剛好把討厭的 $+\Theta(1)$ 吃掉！

> **原文引用（PDF p.141）**
> "Sometimes, you might correctly guess a tight asymptotic bound on the solution of a recurrence, but somehow the math fails to work out in the induction proof. The problem frequently turns out to be that the inductive assumption is not strong enough. The trick to resolving this problem is to revise your guess by subtracting a lower-order term when you hit such a snag."

**要記住的觀點**：替代法卡在多出一個低階殘項時，別急著懷疑猜測太緊——試著在歸納假設裡**減掉一個同階常數或低階項**，利用多分支係數把它抵銷。

---

## 重點 5：替代法的兩大經典謬誤（4.3）

CLRS 特別點出初學者用替代法時最常掉進的兩個邏輯黑洞，兩者都能荒謬地「假證」$T(n) = 2T(\lfloor n/2 \rfloor) + \Theta(n)$ 的解是 $O(n)$（PDF p.142–143）：

1. **在歸納假設裡偷渡漸近符號**：若假設 $T(n) = O(n)$，寫出 $T(n) \le 2 \cdot O(\lfloor n/2 \rfloor) + \Theta(n) = O(n)$。錯在哪？每一層歸納中 $O(\cdot)$ 背後隱藏的**常數都在偷偷變大**，並非同一個固定常數 $c$。
2. **忘記證出歸納假設的精確形式**：即使假設寫對了 $T(n) \le cn$，卻推出 $T(n) \le cn + \Theta(n) = O(n)$ 就宣布得證——這同樣是錯的！歸納步必須精確證出 **$T(n) \le cn$** 本身（同一個 $c$），不能在最後一步退回 $O(n)$。

> **原文引用（PDF p.143）**
> "When using the substitution method, or more generally mathematical induction, you must be careful that the constants hidden by any asymptotic notation are the same constants throughout the proof. Consequently, it's best to avoid asymptotic notation in your inductive hypothesis and to name constants explicitly."

**要記住的觀點**：做數學歸納法時，歸納假設裡**禁止出現 $O / \Omega / \Theta$**，一定要把常數 $c$ 明確命名並從頭到尾用同一個 $c$ 證回精確不等式。

---

## 重點 6：遞迴樹法（Recursion-Tree Method）與不平衡樹處理（4.4）

當你不知道替代法該猜什麼時，就把遞迴式畫成**遞迴樹**：每個節點標註該子問題的**非遞迴開銷**，先算出**每一層的成本和**，再把所有層（含葉節點）加總起來。它最適合拿來產生直覺與好猜測，再交給替代法嚴格驗證（PDF p.144–145）。

> **原文引用（PDF p.144）**
> "A recursion tree is best used to generate intuition for a good guess, which you can then verify by the substitution method. If you are meticulous when drawing out a recursion tree and summing the costs, however, you can use a recursion tree as a direct proof of a solution to a recurrence."

書中舉了兩個極具代表性的對比範例：

![遞迴樹法雙範例對比：平衡遞減樹 vs. 不平衡切分樹](images/ch04-recursion-trees.png)

1. **平衡遞減樹 $T(n) = 3T(n/4) + \Theta(n^2)$**（Fig. 4.1，PDF p.145–148）：
   - 樹高 $\log_4 n$；第 $i$ 層有 $3^i$ 個節點，各花 $c(n/4^i)^2$，該層總成本為 $(3/16)^i cn^2$。
   - 葉節點有 $3^{\log_4 n} = n^{\log_4 3} \approx n^{0.79}$ 個，總花費 $\Theta(n^{\log_4 3})$。
   - 內部總和是公比 $3/16 < 1$ 的遞減等比級數，上界為 $\frac{16}{13} cn^2$，**根節點主導**全部時間，故猜測 $T(n) = \Theta(n^2)$（並以替代法取 $d \ge (16/13)c$ 驗證）。
2. **不平衡切分樹 $T(n) = T(n/3) + T(2n/3) + \Theta(n)$**（Fig. 4.2，PDF p.149–152）：
   - 最長路徑沿右邊界下降，每次乘 $2/3$，樹高 $h = \lfloor \log_{3/2}(n/n_0) \rfloor + 1 = \Theta(\lg n)$；每層內部成本 $\le cn$，故所有內部節點總和為 $O(n \lg n)$。
   - **千萬別粗估葉子數！** 若用高度 $h$ 的完全二元樹上界估葉子，會得到 $2^{\log_{3/2} n} = n^{\log_{3/2} 2} \approx n^{1.71}$，反而比內部節點大太多。
   - 正確做法是單獨為葉節點數列遞迴式：$L(n) = L(n/3) + L(2n/3)$（基底 $L(n)=1$），用替代法立刻證出 $L(n) = \Theta(n)$。

> **原文引用（PDF p.151）**
> "The cost of all leaves in the recursion tree is O(n)—asymptotically less than O(n lg n). In other words, the cost of the internal nodes dominates the cost of the leaves, not vice versa."

**要記住的觀點**：畫遞迴樹核心就看兩件事——**每層成本如何隨深度變化（變大、不變、變小）**，以及**葉節點總數是否會反客為主**。

---

## 重點 7：主定理（Master Theorem, Theorem 4.1）——分水嶺與驅動函數的拔河（4.5）

主定理是分析等分型分治演算法最快的「食譜法」，專門解標準**主遞迴式（master recurrence）**：
$$T(n) = aT(n/b) + f(n), \quad a > 0,\; b > 1$$
其中 $aT(n/b)$ 允許任意上下取整組合 $a'T(\lfloor n/b \rfloor) + a''T(\lceil n/b \rceil)$（$a'+a''=a$）。CLRS 第 4 版正式賦予兩個主角鮮明名字（PDF p.153–155）：
- **驅動函數（driving function）** $f(n)$：單層切分＋合併的非遞迴成本。
- **分水嶺函數（watershed function）** $n^{\log_b a}$：遞迴樹最底層的葉節點數量級。

整個定理的本質就是**比較 $f(n)$ 與 $n^{\log_b a}$ 誰成長得快**（注意：第 4 版把 $\lg^k n$ 推廣版直接納入標準 Case 2，且允許 $a > 0$）：

| Case | 條件（比較 $f(n)$ 與 $n^{\log_b a}$） | 遞迴樹直覺 | 解 $T(n)$ |
|---|---|---|---|
| **Case 1** | $f(n) = O(n^{\log_b a - \epsilon})$，存在常數 $\epsilon > 0$ | 成本由根往葉等比**遞增**，葉節點主導 | $\Theta(n^{\log_b a})$ |
| **Case 2** | $f(n) = \Theta(n^{\log_b a} \lg^k n)$，存在常數 $k \ge 0$ | 各層成本相近（$k=0$ 時相等），共 $\Theta(\lg n)$ 層 | $\Theta(n^{\log_b a} \lg^{k+1} n)$ |
| **Case 3** | $f(n) = \Omega(n^{\log_b a + \epsilon})$（$\epsilon > 0$）且滿足**正則條件** $af(n/b) \le cf(n)$（某 $c < 1$） | 成本由根往葉等比**遞減**，根節點主導 | $\Theta(f(n))$ |

![主定理三種情況：分水嶺函數與驅動函數的拔河](images/ch04-master-theorem-cases.png)

> **原文引用（PDF p.155）**
> "Intuitively, if the watershed function grows asymptotically faster than the driving function, then case 1 applies. Case 2 applies if the two functions grow at nearly the same asymptotic rate. Case 3 is the 'opposite' of case 1, where the driving function grows asymptotically faster than the watershed function. But the technical details matter."

> **原文引用（PDF p.156）**
> "It's worth looking again at the requirement that there be polynomial separation between the watershed function and the driving function for either case 1 or case 3 to apply. The separation doesn't need to be much, but it must be there, and it must grow polynomially."

書中實戰速查（PDF p.156–158）：
- **Binary Search** $T(n) = T(n/2) + \Theta(1)$：$n^{\lg 1} = 1$，Case 2 ($k=0$) → $\Theta(\lg n)$
- **Merge Sort** $T(n) = 2T(n/2) + \Theta(n)$：$n^{\lg 2} = n$，Case 2 ($k=0$) → $\Theta(n \lg n)$
- **$2T(n/2) + n \lg n$**：$n^{\lg 2} = n$，Case 2 ($k=1$) → $\Theta(n \lg^2 n)$
- **遞迴矩陣乘法** $8T(n/2) + \Theta(1)$：$n^{\lg 8} = n^3$，Case 1 → $\Theta(n^3)$
- **Strassen** $7T(n/2) + \Theta(n^2)$：$n^{\lg 7} \approx n^{2.81}$，Case 1 ($\epsilon = 0.8$) → $\Theta(n^{\lg 7})$
- **$3T(n/4) + n \lg n$**：$n^{\log_4 3} \approx n^{0.79}$，Case 3 ($c = 3/4 < 1$) → $\Theta(n \lg n)$

**要記住的觀點**：主定理不是死背公式，而是判斷「**葉子數 $n^{\log_b a}$ 贏（Case 1）、平手乘樹高（Case 2）、還是根成本 $f(n)$ 贏（Case 3）**」。

---

## 重點 8：主定理的適用邊界與「間隙（Gaps）」（4.5）

三個 Case 並未窮舉所有可能，存在幾種主定理**失效**的情境（PDF p.158–159）：

1. **無法漸近比較**：$f(n)$ 與 $n^{\log_b a}$ 在無窮多點上交替超越彼此。
2. **Case 1 與 Case 2 之間的間隙**：$f(n)$ 比 $n^{\log_b a}$ 慢，但不是「多項式級」地慢（只慢了一個對數因子）。
   - 經典反例：$T(n) = 2T(n/2) + n/\lg n$。分水嶺為 $n$，但 $1/\lg n = \omega(n^{-\epsilon})$ 找不到任何 $\epsilon > 0$（進不了 Case 1），且 $k = -1 < 0$（進不了 Case 2）。必須改用替代法或 Akra-Bazzi 法解得 $\Theta(n \lg \lg n)$（見 Exercise 4.6-3）。
3. **Case 2 與 Case 3 之間的間隙**：$f(n)$ 比分水嶺快超過多對數因子，但仍不到多項式級（例如 $n \cdot 2^{\sqrt{\lg n}}$）。
4. **違反 Case 3 正則條件**：驅動函數局部平緩但整體長得快（例如 Exercise 4.5-5 的 $f(n) = 2^{\lceil \lg n \rceil}$）。

> **原文引用（PDF p.158）**
> "The driving function is n/lg n = o(n), which means that it grows asymptotically more slowly than the watershed function n. But n/lg n grows only logarithmically slower than n, not polynomially slower."

**要記住的觀點**：套用 Case 1 或 Case 3 前，務必檢查兩者之間是否真的差了至少一個 $n^\epsilon$（多項式差距）；只差 $\lg n$ 因子（如 $n/\lg n$）就掉進間隙，不能套主定理。

---

## 重點 9：連續主定理的證明骨架（★ 4.6）

完整處理整數域 $\lfloor \cdot \rfloor / \lceil \cdot \rceil$ 的主定理證明過於繁瑣，因此 CLRS 第 4 版改證定義在正實數上的**連續主定理（Continuous Master Theorem, Theorem 4.4）**——這裡的「continuous」指 $n \in \mathbb{R}^+$（非連續函數，見 PDF p.183 註腳 1），卻已包含全部核心數學思想（PDF p.160–169）。

> **原文引用（PDF p.161）**
> "It is common in the world of mathematics to be extraordinarily careful proving theorems that justify acting more casually in practice."

整個證明分極為工整的三步：
1. **Lemma 4.2（遞迴樹化約為級數和，Fig. 4.3）**：先固定基底門檻 $n_0 = 1$（$0 < n < 1$ 時 $T(n)=\Theta(1)$）。樹高為 $\lfloor \log_b n \rfloor + 1$，葉子數 $a^{\lfloor \log_b n \rfloor + 1} = \Theta(n^{\log_b a})$，於是把整棵樹拆成「葉成本＋內部節點級數」：
   $$T(n) = \Theta(n^{\log_b a}) + \sum_{j=0}^{\lfloor \log_b n \rfloor} a^j f(n / b^j)$$
2. **Lemma 4.3（分三情況估計內部級數 $g(n)$）**：
   - Case 1：$a^j f(n/b^j) = O\!\left(n^{\log_b a - \epsilon} (b^\epsilon)^j\right)$，公比 $b^\epsilon > 1$ 等比遞增，總和被最後幾層壓在 $O(n^{\log_b a})$。
   - Case 2：提出 $n^{\log_b a}$，剩下的 $\sum_{j=0}^{\lfloor \log_b n \rfloor} \lg^k(n/b^j) = \Theta(\lg^{k+1} n)$（上下界夾擊得 $\Theta$）。
   - Case 3：反覆迭代正則條件得 $a^j f(n/b^j) \le c^j f(n)$，公比 $c < 1$ 等比收斂於 $\frac{1}{1-c}f(n)$，故 $g(n) = \Theta(f(n))$。（註：Exercise 4.6-2 指出正則條件其實已自動隱含多項式下界條件！）
3. **Theorem 4.4（變數縮放推廣至任意 $n_0 > 0$）**：令 $T'(n) = T(n_0 n)$、$f'(n) = f(n_0 n)$，瞬間把門檻 $n_0$ 歸一化回 $1$，直接套用 Lemma 4.2 與 4.3 再代回 $T(n) = T'(n/n_0)$ 即證畢！

> **原文引用（PDF p.163）**
> "As we'll see, the three cases of the master theorem depend on the distribution of the total cost across levels of the recursion tree: Case 1: The costs increase geometrically from the root to the leaves, growing by a constant factor with each level. ... Case 3: The costs decrease geometrically from the root to the leaves, shrinking by a constant factor with each level."

**要記住的觀點**：主定理證明最關鍵的一步是 Lemma 4.2 把遞迴樹攤平為「葉子 $\Theta(n^{\log_b a})$ + 等比／多項式級數 $g(n)$」，三種情況只是公比大於 1、等於 1、小於 1 的直接後果。

---

## 重點 10：Akra-Bazzi 方法與忽略取整的充要直覺（★ 4.7）

當演算法把問題切成**不同大小**的子問題（例如 $T(n/3) + T(2n/3) + n$ 或第 9 章線性選擇 $T(n/5) + T(7n/10) + n$），主定理無能為力，這時就要出動 **Akra-Bazzi 遞迴式**（PDF p.170–174）：
$$T(n) = f(n) + \sum_{i=1}^{k} a_i T(n/b_i), \quad a_i > 0,\; b_i > 1$$

> **原文引用（PDF p.171）**
> "Akra-Bazzi recurrences generalize the class of recurrences addressed by the master theorem. Whereas master recurrences characterize the running times of divide-and-conquer algorithms that break a problem into equal-sized subproblems (modulo floors and ceilings), Akra-Bazzi recurrences can describe the running time of divide-and-conquer algorithms that break a problem into different-sized subproblems."

**何時可以安全忽略 floor / ceiling？——多項式成長條件（Polynomial-growth condition）**（PDF p.171–173）：
- 定義：存在 $n_0$，對任意常數 $\phi \ge 1$ 皆存在 $d > 1$，使所有 $1 \le \psi \le \phi$ 滿足 $f(n)/d \le f(\psi n) \le d f(n)$（白話直覺：略強於 $f(\Theta(n)) = \Theta(f(n))$，代表 $f(n)$ 不會因輸入乘上常數倍就暴衝；所有 $n^\alpha \lg^\beta n (\lg \lg n)^\gamma$ 皆滿足，但指數 $2^n$ 不滿足）。
- **Theorem 4.5**：只要 $f(n)$ 滿足多項式成長條件，不僅 $\lfloor n/b_i \rfloor$ / $\lceil n/b_i \rceil$ 不影響漸近解，連幅度高達 $|h_i(n)| = O(n/\lg^{1+\epsilon} n)$ 的切分誤差都完全不影響最終解！

**Akra-Bazzi 求解公式**（兩步，需微積分）：
1. 找到**唯一實數 $p$**，使 $\sum_{i=1}^{k} \frac{a_i}{b_i^p} = 1$（當 $p$ 從 $-\infty \to \infty$，左式嚴格遞減從 $\infty \to 0$，必有唯一解）。
2. 代入積分公式：
   $$T(n) = \Theta\!\left(n^p \left(1 + \int_1^n \frac{f(x)}{x^{p+1}}\,dx\right)\right)$$

**神來一筆的實戰範例**（PDF p.173–174）：解 $T(n) = T(n/5) + T(7n/10) + n$。我們需要找 $(1/5)^p + (7/10)^p = 1$，根本不必算出精確的 $p \approx 0.83978$！只需觀察 $p=0$ 時和為 $2 > 1$、$p=1$ 時和為 $9/10 < 1$，立即可知 **$0 < p < 1$**。代入積分 $\int_1^n x^{-p}\,dx = \frac{n^{1-p}-1}{1-p}$，外乘 $n^p$ 直接抵銷掉 $p$，秒得 $T(n) = \Theta(n)$！

> **原文引用（PDF p.174）**
> "Although the Akra-Bazzi method is more general than the master theorem, it requires calculus and sometimes a bit more reasoning. You also must ensure that your driving function satisfies the polynomial-growth condition if you want to ignore floors and ceilings, although that's rarely a problem. When it applies, the master method is much simpler to use, but only when subproblem sizes are more or less equal."

**要記住的觀點**：Akra-Bazzi 用「指數 $p$（廣義分水嶺）」與「積分（連續版逐層求和）」統一了所有不等分子問題與主定理間隙（如 $n/\lg n$），往往只需夾出 $p$ 的範圍就不必解超越方程式。

---

## 重點 11：四大遞迴式求解工具選型對照

整合本章四種方法（PDF p.124–125、152、174），解題時的決策順序如下：

| 方法 | 適用遞迴式 | 優點 | 限制與搭配建議 |
|---|---|---|---|
| **主定理法（4.5）** | $aT(n/b) + f(n)$（等大子問題） | 最快、直接背三種 Case 即可 | 有 Case 1–2 / 2–3 間隙；Case 3 需驗正則條件 |
| **遞迴樹法（4.4）** | 幾乎任意分治遞迴式 | 視覺化直覺最強，一眼看懂哪層主導 | 簡化假設易不嚴謹；常用來**產生猜測**再交替代法驗證 |
| **替代法（4.3）** | 任意遞迴式（含 $T(n-1)$、非標準式） | 最通用、證明最嚴格 | 必須先猜對形式；必要時用「減低階項」與變數代換 |
| **Akra-Bazzi 法（4.7）** | $\sum a_i T(n/b_i) + f(n)$（不等大子問題與間隙） | 涵蓋主定理與不等分樹，含間隙解 | 需會微積分；忽略取整須確認 $f(n)$ 滿足多項式成長條件 |

> **原文引用（PDF p.125）**
> "The master method (Sections 4.5 and 4.6) is the easiest method, when it applies. It provides bounds for recurrences of the form T (n) = aT (n/b) + f (n), where a > 0 and b > 1 are constants and f (n) is a given 'driving' function."

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 4 章末的 *Chapter Notes*（PDF p.181–183）串起分治法、快速矩陣乘法與遞迴理論的百年歷史與工程現實：

- **分治法源流**：文獻可溯至 1962 年 Karatsuba & Ofman，而 Gauss 早在 1805 年就以分治思想發明了最早的快速傅立葉轉換（FFT）。
- **矩陣乘法指數競賽**：1969 年 Strassen 震驚學界（$O(n^{2.81})$）；Winograd 隨即將 18 次加減降至 15 次（Probert 證實 7 次乘法下 15 次為下限）。之後 Coppersmith & Winograd（1987，$O(n^{2.376})$）、Vassilevska Williams（2012，$O(n^{2.37287})$）、Le Gall（2014，$O(n^{2.37286})$）持續壓低理論指數，但皆極度不實用；至今已知最佳下界仍只有顯然的 $\Omega(n^2)$。
- **工程實務取捨**：實作分治矩陣乘法時會**粗化遞迴葉節點（coarsening leaves）**（小矩陣改用迴圈）；遞迴版快取局部性（cache behavior）天然優於三層迴圈（三層迴圈則可用 tiling 改善）。大型矩陣實務上多為稀疏矩陣，且 Strassen 在有限精度浮點數下的數值誤差較大（Higham 證明對部分應用仍足夠精確）。
- **遞迴式求解發展**：Fibonacci（1202）與 De Moivre 的生成函數開啟研究；Aho-Hopcroft-Ullman 提出早期通用法；主定理改編自 Bentley, Haken & Saxe；Akra-Bazzi 與 Leighton / Campbell / Kuszmaul-Leiserson 補齊了不等分與取整擾動的理論基石。

> **原文引用（PDF p.182）**
> "Strassen's algorithm [424] caused much excitement when it appeared in 1969. Before then, few imagined the possibility of an algorithm asymptotically faster than the basic MATRIX-MULTIPLY procedure. Shortly thereafter, S. Winograd reduced the number of submatrix additions from 18 to 15 while still using seven submatrix multiplications."

> **原文引用（PDF p.182）**
> "The performance of MATRIX-MULTIPLY-RECURSIVE can be improved in practice by coarsening the leaves of the recursion. It also exhibits better cache behavior than MATRIX-MULTIPLY, although MATRIX-MULTIPLY can be improved by 'tiling.'"

---

## 精選習題／思考題

- **Exercise 4.2-3 & 4.2-5**（PDF p.137）：若 $3 \times 3$ 矩陣乘法能用 $k$ 次乘法完成，$k$ 最大多少才能打敗 Strassen？以及如何用 **3 次實數乘法**計算複數 $(a+bi)(c+di)$（體驗 Strassen 的縮小版核心巧思）。
- **Exercise 4.3-2**（PDF p.144）：對 $T(n) = 4T(n/2) + n$，驗證直接猜 $cn^2$ 為何失敗，並練習用「減去低階項」讓歸納過關。
- **Exercise 4.5-5 & ★ 4.6-3**（PDF p.160、170）：檢驗 $f(n) = 2^{\lceil \lg n \rceil}$ 如何違反 Case 3 正則條件；以及解出主定理間隙經典題 $T(n) = 2T(n/2) + n/\lg n = \Theta(n \lg \lg n)$。
- **Problem 4-2（Parameter-passing costs）**（PDF p.176–177）：分析「傳指標 $\Theta(1)$ / 複製整條陣列 $\Theta(N)$ / 複製子陣列 $\Theta(n)$」三種參數傳遞策略如何劇烈改變 Binary Search、Merge Sort 與遞迴矩陣乘法的複雜度（C 工程師極佳檢核題）。
- **Problem 4-3（Change of variables）& Problem 4-6（Chip testing）**（PDF p.177、179–180）：用變數代換 $m = \lg n$ 解 $T(n) = 2T(\sqrt{n}) + \lg n$；以及著名的「好壞晶片互測」分治題（$\Theta(n)$ 次測試找出全部好晶片）。

---

## 我的整理：本章帶走的 5 句話

1. **分治能不能加速，關鍵在「降分支數」而非「有遞迴」**：矩陣乘法 8 路分治仍是 $\Theta(n^3)$，Strassen 硬是用 18 次加減把分支壓成 7 路，才換到指數級躍升 $\Theta(n^{\lg 7})$。
2. **主定理的直覺就是「葉子 vs. 根的拔河」**：比較分水嶺 $n^{\log_b a}$ 與驅動函數 $f(n)$；葉贏取 $n^{\log_b a}$、平手乘 $\lg n$、根贏取 $f(n)$，但 Case 1/3 必須差至少一個多項式因子 $n^\epsilon$。
3. **替代法是最後的裁判，兩條鐵律不能破**：歸納假設裡嚴禁出現 $O/\Omega/\Theta$（常數要顯式且固定），遇到多出低階殘項卡關時試著「減去低階項」。
4. **遞迴樹不只畫平衡樹，遇到不平衡樹別亂估葉子**：每層成本加總看樹高（最長路徑），葉節點總數另列純遞迴式 $L(n)$ 才不會估太鬆。
5. **超出主定理就交給 Akra-Bazzi**：子問題不等大或掉進間隙（如 $n/\lg n$）時，求 $\sum a_i/b_i^p = 1$ 的唯一 $p$ 並積分；只要 $f(n)$ 滿足多項式成長條件，floor/ceiling 都能安全忽略。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.2 Getting Started（Merge Sort 分治初探）](ch02-getting-started.md) + [Ch.3 Characterizing Running Times（漸近記號）](ch03-characterizing-running-times.md) → **本章 `Ch.4 Divide-and-Conquer`** → [Ch.6 Heapsort](ch06-heapsort.md)（`MAX-HEAPIFY` 主定理）+ [Ch.7 Quicksort](ch07-quicksort.md)（不平衡切分分析）+ [Ch.9 Medians and Order Statistics](ch09-medians-and-order-statistics.md)（$T(n/5)+T(7n/10)+n$ 線性選擇）+ [Ch.14 Dynamic Programming](ch14-dynamic-programming.md)（子問題重疊時的演進）+ [Ch.30 Polynomials and FFT](ch30-polynomials-and-fft.md)（FFT 分治）
- **另一本書對應**：[Thareja 第 7 章 Stacks（7.7.4 遞迴）](../thareja/ch07-stacks.md)
  - **關鍵差異**：Thareja 第 7 章從**系統呼叫堆疊（call stack）與 C 函式實作**切入遞迴（直接／間接、尾遞迴、費氏數列與河內塔）；CLRS 第 4 章則完全跳過呼叫堆疊實作細節，專攻**分治演算法設計（Strassen 矩陣乘法）**與**四大遞迴式漸近求解理論**。
- **本專案實作對應**：
  - [02-recursion/README.md](../../02-recursion/README.md)（遞迴基礎、呼叫堆疊與主定理速查表）
  - [27-divide-and-conquer/README.md](../../27-divide-and-conquer/README.md)（含三層迴圈、`matmul_recursive` 8 路索引切分、`strassen` 7 路並於 $n \le 32$ 粗化葉節點的完整 C 實作與測試）
