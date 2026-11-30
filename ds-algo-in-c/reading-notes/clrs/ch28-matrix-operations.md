# 第 28 章：Matrix Operations（矩陣運算）

> 對應原書 PDF p.1060–1097｜**精簡版**

## 這章在幹嘛

矩陣運算是科學計算的核心。本章聚焦兩大主軸：**求解聯立線性方程組**與**矩陣求逆／乘法的理論等價性**，並於章末延伸至實務常見的超定系統近似解（PDF p.1060）：

1. **LUP 分解與線性系統求解（28.1）**：以高斯消去法與舒爾補（Schur complement）將非奇異矩陣分解為 $PA = LU$（$\Theta(n^3)$），再以兩步三角代入（$\Theta(n^2)$）穩定求得 $Ax = b$。
2. **矩陣求逆與乘法等價（28.2）**：展示 LUP 可在 $\Theta(n^3)$ 求反矩陣，更進一步證明在正則條件下「**矩陣乘法與矩陣求逆漸近等難**」（$M(n) \equiv I(n)$），使 Strassen 乘法可直接加速求逆。
3. **對稱正定矩陣與最小平方法（28.3）**：證明對稱正定（SPD）矩陣對領先子矩陣與舒爾補皆封閉、做 LU 分解絕不除以 0，並透過正規方程 $A^T A c = A^T y$ 與偽逆矩陣 $A^+$ 解決含雜訊數據的曲線擬合問題。

---

## 重點 1：線性方程組與 LUP 分解的兩步求解（28.1）

考慮 $n$ 個未知數與 $n$ 條方程式的線性系統 $Ax = b$（PDF p.1061–1062）：若 $A$ **非奇異（nonsingular）**（即秩為 $n$），存在唯一解 $x = A^{-1} b$；若秩 $< n$ 則稱**欠定（underdetermined）**（通常無窮多解或無解）；若方程式多於未知數則稱**超定（overdetermined）**（通常無精確解，由 28.3 節求近似解）。實務上**不應直接計算 $A^{-1} b$**：

> **原文引用（PDF p.1062）**
> "One option is to compute A−1 and then, using equation (28.3), multiply b by A−1, yielding x = A−1b. This approach suffers in practice from numerical instability. Fortunately, another approach—LUP decomposition—is numerically stable and has the further advantage of being faster in practice."

**LUP 分解**尋找三個 $n \times n$ 矩陣使 $PA = LU$（Eq. 28.4，PDF p.1062–1063）：$L$ 為**單位下三角矩陣（unit lower-triangular，對角線全為 1）**、$U$ 為**上三角矩陣（upper-triangular）**、$P$ 為**置換矩陣（permutation matrix）**（以一維陣列 $\pi[1:n]$ 緊湊儲存，$\pi[i]$ 表示第 $i$ 列唯一為 1 的行號）。將 $Ax = b$ 左乘 $P$ 得 $LUx = Pb$，令 $y = Ux$ 即可拆成兩個 $\Theta(n^2)$ 三角系統依序求解（PDF p.1064–1066）：

```text
LUP-SOLVE(L, U, pi, b, n)
1  let x and y be new vectors of length n
2  for i = 1 to n                                          // 前向代入 (Forward substitution): Ly = Pb
3      y[i] = b[pi[i]] - sum_{j=1 to i-1} (l[i,j] * y[j])
4  for i = n downto 1                                      // 後向代入 (Back substitution): Ux = y
5      x[i] = (y[i] - sum_{j=i+1 to n} (u[i,j] * x[j])) / u[i,i]
6  return x
```

**要記住的觀點**：LUP 分解將 $Ax = b$ 拆成一次 $\Theta(n^3)$ 分解與 $\Theta(n^2)$ 兩步三角代入，比直接算 $A^{-1}b$ 兼具**數值穩定性**與實務速度；且更換右側向量 $b$ 時無須重算分解。

---

## 重點 2：LU 分解、舒爾補（Schur Complement）與就地計算（28.1）

先看無須置換（$P = I_n$）的 **LU 分解**（$A = LU$），本質即**高斯消去法（Gaussian elimination）**：反覆將第一列的倍數減去其餘各列，最終剩下的上三角系統是 $U$，消去所用的列乘數組成 $L$（PDF p.1067）。寫成分塊遞迴式（Eq. 28.8–28.10，PDF p.1068）：

$$A = \begin{pmatrix} a_{11} & w^T \\ v & A' \end{pmatrix} = \begin{pmatrix} 1 & 0 \\ v/a_{11} & I_{n-1} \end{pmatrix} \begin{pmatrix} a_{11} & w^T \\ 0 & A' - vw^T/a_{11} \end{pmatrix}$$

右下角的 $(n-1)\times(n-1)$ 矩陣 $A' - vw^T/a_{11}$ 稱為 $A$ 關於 $a_{11}$ 的**舒爾補（Schur complement）**。若 $A$ 非奇異，舒爾補必非奇異（反證法：若舒爾補列秩 $< n-1$，右矩陣第一行下方全為 0 故整體列秩 $< n$，導致 $A$ 奇異，PDF p.1068），於是可遞迴分解 $A' - vw^T/a_{11} = L'U'$ 並拼回 $L$ 與 $U$。

`LU-DECOMPOSITION` 將此尾遞迴改寫為三重 `for` 迴圈，耗時 **$\Theta(n^3)$**；更進一步可採**就地（in-place）優化**直接覆寫原矩陣 $A$（因 $L$ 對角線恆為 1 不必另存，PDF p.1070–1071）：

> **原文引用（PDF p.1071）**
> "Each element aij corresponds to either lij (if i > j) or uij (if i ≤ j), so that the matrix A holds both L and U when the procedure terminates."

---

## 重點 3：選主元（Pivoting）與 `LUP-DECOMPOSITION`（28.1）

若對角線出現 0，LU 分解將除以 0 而崩潰；即使非零但絕對值極小，浮點數除法也會劇烈放大捨入誤差（PDF p.1069, 1071–1072）：

> **原文引用（PDF p.1069）**
> "The denominators in each step of LU decomposition are called pivots, and they occupy the diagonal elements of the matrix U. The permutation matrix P included in LUP decomposition provides a way to avoid dividing by 0, as we’ll see below. Using permutations to avoid division by 0 (or by small numbers, which can contribute to numerical instability), is called pivoting."

**`LUP-DECOMPOSITION`** 每輪先在目前子矩陣的第一行（第 $k$ 行，列 $k \dots n$）挑選絕對值最大的元素 $a_{k'k}$ 作為**主元（pivot）**（若全為 0 則報錯「奇異矩陣」），將列 $k$ 與列 $k'$ 交換並更新 $\pi$，再計算 $v/a_{kk}$ 與舒爾補（PDF p.1073–1076）：

```text
LUP-DECOMPOSITION(A, n)
 1  let pi[1 : n] be a new array; initialize pi[i] = i for i = 1 to n
 2  for k = 1 to n
 3      p = 0
 4      for i = k to n                       // 找第 k 行絕對值最大者作主元
 5          if |a[i,k]| > p
 6              p = |a[i,k]|;  k' = i
 7      if p == 0
 8          error "singular matrix"
 9      exchange pi[k] with pi[k']
10      for i = 1 to n                       // 交換整列（含左側已算好的 L 欄位！）
11          exchange a[k,i] with a[k',i]
12      for i = k + 1 to n
13          a[i,k] = a[i,k] / a[k,k]         // 寫入 L 乘數
14          for j = k + 1 to n
15              a[i,j] = a[i,j] - a[i,k] * a[k,j]   // 就地更新 Schur 補
```

![LUP 就地分解的矩陣分區與「乘法 ≡ 求逆」歸約](images/ch28-lup-and-schur-flow.png)

**一個極易寫錯的細節（PDF p.1073, 1075）**：第 10–11 行必須交換**整列（`i = 1 to n`）**而非只換 `k..n`，因為遞迴式 $PA = \begin{pmatrix} 1 & 0 \\ P'v/a_{k1} & L' \end{pmatrix}\begin{pmatrix} a_{k1} & w^T \\ 0 & U' \end{pmatrix}$ 中，後續置換 $P'$ 同時作用於先前已算出的乘數 $v/a_{k1}$ 與舒爾補。總時間仍為 **$\Theta(n^3)$**，選主元只增加常數因子。

---

## 重點 4：矩陣求逆與「乘法 $\equiv$ 求逆」等價定理（28.2）

取得 $A$ 的 LUP 分解（$\Theta(n^3)$）後，對 $k$ 個不同右側向量解 $Ax = b$ 只需 $\Theta(kn^2)$。將求逆 $AX = I_n$ 視為解 $n$ 條獨立方程 $A X_i = e_i$（$e_i$ 為第 $i$ 個單位向量），每行 $\Theta(n^2)$，故可用 LUP 在 **$\Theta(n^3)$** 求得 $A^{-1}$（PDF p.1077–1078）。

更驚人的是理論層面的雙向歸約（設 $M(n)$ 為 $n\times n$ 乘法時間、$I(n)$ 為求逆時間，PDF p.1078–1083）：

> **原文引用（PDF p.1078）**
> "In fact, we’ll prove something stronger: matrix inversion is equivalent to matrix multiplication, in the following sense. If M(n) denotes the time to multiply two n × n matrices, then a nonsingular n × n matrix can be inverted in O(M(n)) time. Moreover, if I(n) denotes the time to invert a nonsingular n × n matrix, then two n × n matrices can be multiplied in O(I(n)) time."

- **Theorem 28.1（乘法不難於求逆，$M(n) = O(I(n))$）**：在正則條件 $I(n) = \Omega(n^2)$ 且 $I(3n) = O(I(n))$ 下，構造 $3n \times 3n$ 上三角分塊矩陣 $D = \begin{pmatrix} I_n & A & 0 \\ 0 & I_n & B \\ 0 & 0 & I_n \end{pmatrix}$，其反矩陣 $D^{-1}$ 的右上角 $n\times n$ 子塊恰好為 $AB$，一次求逆即完成乘法。
- **Theorem 28.2（求逆不難於乘法，$I(n) = O(M(n))$）**：在 $M(n) = \Omega(n^2)$、$M(n+k) = O(M(n))$（$0 \le k < n$）與 $M(n/2) \le c M(n)$（$c < 1/2$）條件下分三步歸約：
  1. **一般非奇異矩陣 $\to$ SPD**：對任意非奇異 $A$，$A^T A$ 必為對稱正定，利用 $A^{-1} = (A^T A)^{-1} A^T$，僅需兩次乘法加一次 SPD 求逆。
  2. **SPD 分塊遞迴**（先假設 $n = 2^\ell$）：切為四個 $n/2\times n/2$ 子塊 $A = \begin{pmatrix} B & C^T \\ C & D \end{pmatrix}$，定義舒爾補 $S = D - C B^{-1} C^T$（由 28.3 節保證 $B, S$ 皆 SPD 可逆）。整塊反矩陣僅需 **2 次 $n/2$ 求逆（$B^{-1}, S^{-1}$）+ 4 次 $n/2$ 乘法 + $O(n^2)$ 加減轉置**，得 $I(n) \le 2 I(n/2) + 4 M(n/2) + O(n^2) = 2 I(n/2) + O(M(n))$，由 Master Theorem Case 3 解得 $I(n) = O(M(n))$。
  3. **非 2 的冪處理**：在右下角補上 $I_k$ 湊成 $n+k = 2^\ell$，求逆後取左上 $n\times n$ 子塊。
- **實務提醒（PDF p.1083）**：雖可借 $(A^T A)x = A^T b$ 做無主元 LU 求解，但實務上直接用 `LUP-DECOMPOSITION` 算術操作更少且數值性質更佳。

---

## 重點 5：對稱正定（SPD）矩陣與舒爾補引理（28.3）

> **原文引用（PDF p.1084）**
> "An n × n matrix A is symmetric positive-definite if A = AT (A is symmetric) and xTAx > 0 for all n-vectors x ≠ 0 (A is positive-definite). Symmetric positive-definite matrices are nonsingular, and an LU decomposition on them will not divide by 0."

本章用四個環環相扣的引理建立 SPD 矩陣的優良封閉性，同時支撐 Theorem 28.2 與無主元 LU 分解（PDF p.1084–1087）：

1. **Lemma 28.3（必非奇異）**：若 $A$ 奇異，必存在 $x \neq 0$ 使 $Ax = 0$，導致 $x^T A x = 0$ 矛盾。
2. **Lemma 28.4（領先子矩陣皆 SPD）**：取前 $k$ 列與前 $k$ 行交集 $A_k$；若存在 $x_k \neq 0$ 使 $x_k^T A_k x_k \le 0$，在尾端補 $n-k$ 個 0 形成 $x$ 即與 $x^T A x > 0$ 矛盾。
3. **Lemma 28.5（Schur Complement Lemma，證明最關鍵一步）**：將 SPD 矩陣分塊為 $A = \begin{pmatrix} A_k & B^T \\ B & C \end{pmatrix}$，廣義舒爾補 $S = C - B A_k^{-1} B^T$ 必仍為 SPD。對稱性直接成立；正定性靠將二次型 $x^T A x$（$x = (y^T, z^T)^T$）**配方法（completing the square）**：
   $$x^T A x = (y + A_k^{-1} B^T z)^T A_k (y + A_k^{-1} B^T z) + z^T S z$$
   對任意 $z \neq 0$，刻意選定 $y = -A_k^{-1} B^T z$ 讓第一項完全消去，立得 $z^T S z = x^T A x > 0$！
4. **Corollary 28.6（LU 分解永不除以 0）**：首個主元 $a_{11} = e_1^T A e_1 > 0$；由 Lemma 28.5 歸納知每步舒爾補皆 SPD，故**每個主元都嚴格為正**。

---

## 重點 6：最小平方法（Least-Squares）與偽逆矩陣（28.3）

給定 $m$ 筆含測量雜訊的資料點 $(x_1, y_1), \dots, (x_m, y_m)$，欲以 $n$ 個基底函數的線性組合 $F(x) = \sum_{j=1}^n c_j f_j(x)$（例如 $n-1$ 次多項式 $f_j(x) = x^{j-1}$）擬合資料。為何要刻意選 $n \ll m$ 而成為超定系統？

> **原文引用（PDF p.1088）**
> "By choosing n = m, you can calculate each yi exactly in equation (28.19). Such a high-degree polynomial F “fits the noise” as well as the data, however, and generally gives poor results when used to predict y for previously unseen values of x."

令 $m \times n$ 矩陣 $A$ 滿足 $a_{ij} = f_j(x_i)$，誤差向量 $\eta = Ac - y$。最小化平方誤差和 $\|\eta\|^2 = \sum \eta_i^2$ 時，對每個係數 $c_k$ 偏微並令為 0，整理得 $A^T(Ac - y) = 0$，即統計學的**正規方程（normal equation，Eq. 28.21，PDF p.1089–1090）**：

$$A^T A c = A^T y$$

只要 $A$ 具滿行秩（full column rank），由 Theorem D.6 知 $A^T A$ 為**對稱正定**故可逆，解為 $c = (A^T A)^{-1} A^T y = A^+ y$，其中 **$A^+ = (A^T A)^{-1} A^T$** 稱為**偽逆矩陣（pseudoinverse）**，自然將反矩陣推廣到非方陣。實務上無須顯式求逆，而是先算 $A^T y$ 再對 SPD 矩陣 $A^T A$ 做無主元 LU 分解即可（PDF p.1091）。原書以 5 點二次多項式擬合（Fig. 28.3）與夏威夷 Mauna Loa 二氧化碳濃度「**基林曲線（Keeling curve）**」非多項式擬合（加入 $\sin(2\pi x), \cos(2\pi x)$ 捕捉季節變動，Fig. 28.4）展現其威力。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 28 章 *Chapter Notes*（PDF p.1096–1097）補充了數值線性代數的歷史與延伸工具：

- **歷史脈絡**：高斯消去法是最早的數值演算法之一，通常歸功於 **C. F. Gauss**；**Strassen**（1969）證明 $n\times n$ 矩陣可在 $O(n^{\lg 7})$ 時間求逆；**Winograd** 率先證明乘法不難於求逆，反向由 **Aho、Hopcroft 與 Ullman** 完成。
- **條件數與穩定性**：Golub 與 Van Loan 指出行列式 $\det(A)$ 未必能反映矩陣的數值穩定性，建議改用條件數 $\|A\|_\infty \|A^{-1}\|_\infty$（並討論如何在不算出 $A^{-1}$ 下估計它）。
- **奇異值分解（SVD）**：將 $m\times n$ 矩陣分解為 $A = Q_1 \Sigma Q_2^T$，其中 $\Sigma$ 僅對角線非零，$Q_1$（$m\times m$）與 $Q_2$（$n\times n$）各自擁有單範正交行向量（orthonormal columns）。

> **原文引用（PDF p.1096）**
> "In his famous paper [424], Strassen showed that an n × n matrix can be inverted in O(nlg 7) time. Winograd [460] originally proved that matrix multiplication is no harder than matrix inversion, and the converse is due to Aho, Hopcroft, and Ullman [5]."

---

## 精選習題／思考題

- **Exercise 28.1-6 & 28.1-7**（PDF p.1076–1077）：證明對所有 $n \ge 1$ 皆存在擁有 LU 分解的奇異矩陣；並檢查 `LU-DECOMPOSITION` 與 `LUP-DECOMPOSITION` 的外層迴圈在 $k = n$ 時是否必要。
- **Exercise 28.2-2**（PDF p.1083）：證明若矩陣乘法需 $M(n)$ 時間，即可在 $O(M(n))$ 時間內算出 LUP 分解。
- **Exercise 28.3-5 & 28.3-7**（PDF p.1093–1094）：證明 SPD 矩陣 LU 分解的第 $k$ 個主元等於 $\det(A_k)/\det(A_{k-1})$；並驗證偽逆矩陣 $A^+$ 滿足 Moore–Penrose 四條恆等式。
- **Problem 28-1（Tridiagonal systems of linear equations）**（PDF p.1094）：證明對三對角線性系統，LU／LUP 分解僅需 **$O(n)$** 時間，而顯式構造 $A^{-1}$ 在最壞情況漸近更昂貴。
- **Problem 28-2（Splines）**（PDF p.1094–1096）：將自然三次樣條（natural cubic spline）的二階導數連續條件化為三對角線性系統，進而在 $O(n)$ 時間內完成 $n+1$ 點的平滑曲線插值。

---

## 我的整理：本章帶走的 4 句話

1. **解 $Ax=b$ 用 LUP 而非 $A^{-1}b$**：LUP 分解（$\Theta(n^3)$）加前向／後向代入（$\Theta(n^2)$）既更穩也更快；選主元必須交換**整列**以維持 $P'$ 對 $L$ 乘數的一致性。
2. **舒爾補是貫穿全章的結構不變量**：無論是高斯消去法、快速分塊求逆或 SPD 無主元保證，核心都是「每消去一塊後，剩下的舒爾補仍保有非奇異或 SPD 性質」。
3. **矩陣乘法與求逆漸近等價**：靠 $3n\times 3n$ 上三角構造（Theorem 28.1）與 SPD 分塊遞迴（Theorem 28.2），任何次立方乘法演算法（如 Strassen）都能直接換來同階求逆演算法。
4. **最小平方法把超定問題轉成 SPD 方程**：透過正規方程 $A^T A c = A^T y$，滿行秩矩陣自動產出對稱正定的 $A^T A$，可直接以無主元 LU 分解求出抗雜訊的最佳擬合係數。

---

## 知識樹定位與對應

- **知識樹位置**：[Appendix D（矩陣基礎）](appendices.md) + [Ch.4 Divide-and-Conquer](ch04-divide-and-conquer.md)（4.2 Strassen 乘法、Master Theorem）+ [Ch.7 Quicksort](ch07-quicksort.md)（Problem 7-5 尾遞迴消除）→ **本章 `Ch.28 Matrix Operations`** → [Ch.29 Linear Programming](ch29-linear-programming.md)（線性規劃與樞紐消去）+ [Ch.30 Polynomials and the FFT](ch30-polynomials-and-fft.md)（Vandermonde 矩陣與多項式插值）+ [Ch.33 Machine Learning Algorithms](ch33-machine-learning-algorithms.md)（線性模型擬合）；Exercise 28.2-3 亦呼應 [Ch.23 All-Pairs Shortest Paths](ch23-all-pairs-shortest-paths.md)（遞移閉包與布林矩陣乘法）。
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
