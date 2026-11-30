# 第 30 章：Polynomials and the FFT（多項式與快速傅立葉轉換）

> 對應原書 PDF p.1132–1163｜**精簡版**

## 這章在幹嘛

兩個 $n$ 次多項式直接相加只要 $\Theta(n)$，直接相乘（即向量**卷積 convolution**）卻要 $\Theta(n^2)$。本章展示如何利用**快速傅立葉轉換（fast Fourier transform, FFT）**把多項式乘法加速到 **$\Theta(n \lg n)$**——這也是數位訊號處理中在「時域（time domain）」與「頻域（frequency domain）」間轉換（如 MP3 音訊／視訊壓縮）的核心演算法（PDF p.1132）。整章依三節推進（本章符號 $i$ 專指 $\sqrt{-1}$）：

1. **多項式表示法（30.1）**：對比「係數表示」與「點值表示」的操作複雜度，建立「補零 $\to$ 求值 $\to$ 逐點相乘 $\to$ 插值」的四步加速藍圖。
2. **DFT 與 FFT（30.2）**：引入**複數單位根（complex roots of unity）**的三條關鍵引理，以分治法在 $\Theta(n \lg n)$ 內完成離散傅立葉轉換（DFT）與逆 DFT，證出卷積定理。
3. **平行 FFT 電路（30.3）**：提煉**蝶形運算（butterfly operation）**並以**位元反轉置換（bit-reversal permutation）**將遞迴攤平為由下而上、深度僅 $\Theta(\lg n)$ 的硬體平行電路。

---

## 重點 1：多項式的兩種表示法與卷積（30.1）

代數體 $F$（通常為複數體 $\mathbb{C}$）上的多項式 $A(x) = \sum_{j=0}^{n-1} a_j x^j$ 若最高非零係數為 $a_k$，稱其**次數（degree）**為 $k$；任何嚴格大於次數的整數 $n$ 皆稱為**次數界（degree-bound）**（PDF p.1132–1133）。

| 操作（次數界 $n$） | 係數表示（Coefficient form） | 點值表示（Point-value form） |
|---|---|---|
| 單點求值 $A(x_0)$ | $\Theta(n)$（Horner 法則） | 先轉係數表示再求值 |
| 多項式加法 $A+B$ | $\Theta(n)$（逐項相加） | $\Theta(n)$（同點 $y$ 相加） |
| 多項式乘法 $A \cdot B$ | $\Theta(n^2)$（卷積 $c = a \otimes b$） | **$\Theta(n)$**（需 $2n$ 擴充點值逐點相乘） |
| 雙向轉換（一般點） | 求值 $\Theta(n^2)$（$n$ 次 Horner） | 插值 $O(n^3)$（線性方程）或 $\Theta(n^2)$（Lagrange） |

> **原文引用（PDF p.1135）**
> "The resulting coefficient vector c, given by equation (30.2), is also called the convolution of the input vectors a and b, denoted c = a ⊗ b. Since multiplying polynomials and computing convolutions are fundamental computational problems of considerable practical importance, this chapter concentrates on efficient algorithms for them."

- **係數乘法即卷積**：$C(x) = A(x)B(x)$ 的次數界為 $2n - 1$（簡稱 $2n$），係數滿足 $c_j = \sum_{k=0}^{j} a_k b_{j-k}$。
- **Theorem 30.1（插值多項式唯一性，PDF p.1136–1137）**：給定 $n$ 個 $x_k$ 互異的點值對 $\{(x_k, y_k)\}$，存在**唯一**次數界 $n$ 的多項式滿足 $A(x_k) = y_k$。**證明關鍵**：將求值寫成矩陣方程 $V(x_0, \dots, x_{n-1}) a = y$，其中 **Vandermonde 矩陣**行列式為 $\prod_{0 \le j < k \le n-1}(x_k - x_j)$；因 $x_k$ 互異故行列式非零、矩陣必可逆，唯一解為 $a = V^{-1} y$。
- **乘法需要擴充點值表示（PDF p.1138）**：因 $\text{degree}(C) = \text{degree}(A) + \text{degree}(B)$，僅有 $n$ 對點值不足以唯一插值出次數界 $2n$ 的 $C(x)$，必須先各自補 $n$ 個高位零係數、在 $2n$ 個相同點上求值後再逐點相乘（原書註腳 1 亦提醒：一般插值在數值穩定性上極敏感，微小捨入誤差可能大幅影響結果，PDF p.1162）。

> **原文引用（PDF p.1136）**
> "For any set {(x0, y0), (x1, y1), … , (xn−1, yn−1)} of n point-value pairs such that all the xk values are distinct, there is a unique polynomial A(x) of degree-bound n such that yk = A(xk) for k = 0, 1, … , n − 1."

---

## 重點 2：四步快速乘法藍圖與複數單位根三引理（30.1–30.2）

一般點上求值與插值要 $\Theta(n^2)$，會抵銷點值乘法的 $\Theta(n)$ 優勢；但若**刻意挑選複數單位根作為求值點**，雙向轉換可壓到 $\Theta(n \lg n)$，使係數形式的多項式乘法整套降為 **$\Theta(n \lg n)$（Theorem 30.2，PDF p.1140）**（假設 $n$ 為 2 的冪，否則補零）：

1. **補零加倍次數界**：$A, B$ 各補 $n$ 個高位 $0$ 成次數界 $2n$（$\Theta(n)$）。
2. **求值（FFT）**：以 $2n$ 階 FFT 算出兩者在 $2n$ 次單位根的點值表示（$\Theta(n \lg n)$）。
3. **逐點相乘**：算出 $C$ 在 $2n$ 個單位根的點值（$\Theta(n)$）。
4. **插值（逆 FFT）**：以逆 DFT 還原 $C$ 的係數向量（$\Theta(n \lg n)$）。

**複數 $n$ 次單位根（complex $n$th roots of unity，PDF p.1142–1145）** 是滿足 $\omega^n = 1$ 的複數，共 $n$ 個：$e^{2\pi i k / n} = \cos(2\pi k/n) + i \sin(2\pi k/n)$（$k = 0, \dots, n-1$），均勻分布在複數平面單位圓上。其中 **$\omega_n = e^{2\pi i/n}$** 稱為**主 $n$ 次單位根（principal $n$th root of unity）**（註腳 2 指出訊號處理界常採 $\omega_n = e^{-2\pi i/n}$，數學本質相同），其冪次在乘法下構成與 $(\mathbb{Z}_n, +)$ 同構的群。FFT 與逆 FFT 全靠以下三條引理支撐：

- **Lemma 30.3（消去引理 Cancellation lemma）**：$\omega_{dn}^{dk} = \omega_n^k$（直接對指數約分 $d$）。特例 **Corollary 30.4**：偶數 $n > 0$ 時 $\omega_n^{n/2} = \omega_2 = -1$。
- **Lemma 30.5（折半引理 Halving lemma）**：偶數 $n > 0$ 時，$n$ 個 $n$ 次單位根平方後恰好兩兩重合（$(\omega_n^{k+n/2})^2 = (\omega_n^k)^2 = \omega_{n/2}^k$），只剩 **$n/2$ 個 $(n/2)$ 次單位根**（各出現兩次）。
- **Lemma 30.6（求和引理 Summation lemma）**：對任意 $n \ge 1$ 及不被 $n$ 整除的非零整數 $k$，等比級數 $\sum_{j=0}^{n-1} (\omega_n^k)^j = \frac{(\omega_n^k)^n - 1}{\omega_n^k - 1} = 0$（分母非零因 $n \nmid k$）。

> **原文引用（PDF p.1144）**
> "As we’ll see, the halving lemma is essential to the divide-and-conquer approach for converting between coefficient and point-value representations of polynomials, since it guarantees that the recursive subproblems are only half as large."

**要記住的觀點**：單位根不是隨便挑的漂亮複數——**折半引理**讓正轉換得以分治減半，**消去引理**讓合併能成對正負複用，**求和引理**讓反矩陣正交消去從而能直接用同一套 FFT 做逆轉換。

---

## 重點 3：DFT 與遞迴版 FFT 分治演算法（30.2）

對係數向量 $a = (a_0, \dots, a_{n-1})$，在 $n$ 個複數 $n$ 次單位根上求值得到的向量 $y = \text{DFT}_n(a)$ 稱為**離散傅立葉轉換（discrete Fourier transform, DFT）**，其中 $y_k = A(\omega_n^k) = \sum_{j=0}^{n-1} a_j \omega_n^{kj}$（$k = 0, \dots, n-1$，PDF p.1145）。

假設 $n$ 為 2 的冪，**FFT** 將係數依索引奇偶（二進位末位為 0 或 1）拆為兩個次數界 $n/2$ 的子多項式 $A^{\text{even}}(x) = a_0 + a_2 x + \dots + a_{n-2}x^{n/2-1}$ 與 $A^{\text{odd}}(x) = a_1 + a_3 x + \dots + a_{n-1}x^{n/2-1}$，滿足：

$$A(x) = A^{\text{even}}(x^2) + x A^{\text{odd}}(x^2)$$

由 **Halving lemma**，所有 $x^2 = (\omega_n^k)^2$ 退化為 $n/2$ 個 $(n/2)$ 次單位根，因此遞迴只需計算兩個規模減半的 $\text{DFT}_{n/2}$！合併時利用 $\omega_n^{k+n/2} = -\omega_n^k$，同一個**旋轉因子（twiddle factor）** $\omega_n^k$ 一正一負同時求出 $y_k$ 與 $y_{k+n/2}$（PDF p.1146–1148）：

```text
FFT(a, n)
 1  if n == 1
 2      return a                           // 單元素 DFT 即其自身
 3  w_n = e^(2*pi*i / n)
 4  w = 1
 5  a_even = (a_0, a_2, ..., a_{n-2})
 6  a_odd  = (a_1, a_3, ..., a_{n-1})
 7  y_even = FFT(a_even, n/2)
 8  y_odd  = FFT(a_odd,  n/2)
 9  for k = 0 to n/2 - 1                   // 此時 w == w_n^k
10      y_k       = y_even[k] + w * y_odd[k]
11      y_{k+n/2} = y_even[k] - w * y_odd[k]
12      w = w * w_n
13  return y
```

> **原文引用（PDF p.1146）**
> "Therefore, the FFT recursively evaluates the polynomials Aeven and Aodd of degree-bound n/2 at the n/2 complex (n/2)th roots of unity. These subproblems have exactly the same form as the original problem, but are half the size, dividing an n-element DFTn computation into two n/2-element DFTn/2 computations."

**時間複雜度**：每層除遞迴外耗時 $\Theta(n)$，遞迴式 $T(n) = 2T(n/2) + \Theta(n)$，由 Master Theorem Case 2（Theorem 4.1）解得 **$\Theta(n \lg n)$**。（註腳 4 提醒：第 12 行迭代累乘 $\omega = \omega \omega_n$ 雖較省時，但大 $n$ 時可能累積捨入誤差；若需多次計算同規模 FFT，可預先建表儲存 $n/2$ 個 $\omega_n^k$，PDF p.1163。）

---

## 重點 4：逆 DFT 插值與卷積定理（30.2）

把 DFT 寫成矩陣乘法 $y = V_n a$，其 Vandermonde 矩陣元素為 $(V_n)_{k,j} = \omega_n^{kj}$。插值即計算 $a = \text{DFT}_n^{-1}(y) = V_n^{-1} y$（PDF p.1149–1150）：

- **Theorem 30.7（$V_n^{-1}$ 的顯式公式）**：$(V_n^{-1})_{j,k} = \frac{1}{n}\omega_n^{-kj}$。
  - **證明最關鍵一步**：直接驗證 $(V_n^{-1} V_n)_{k,k'} = \frac{1}{n}\sum_{j=0}^{n-1} \omega_n^{j(k'-k)}$。當 $k'=k$ 時加總為 $n/n = 1$；當 $k' \neq k$ 時因 $-(n-1) \le k'-k \le n-1$ 不被 $n$ 整除，套用 **Summation lemma（Lemma 30.6）** 立得 0，故 $V_n^{-1} V_n = I_n$！
- **逆 FFT 幾乎零修改復用**：由 $a_j = \frac{1}{n}\sum_{k=0}^{n-1} y_k \omega_n^{-kj}$，只需將 `FFT` 的輸入輸出角色互換、$\omega_n$ 換成 $\omega_n^{-1}$、最後逐項除以 $n$，即在 **$\Theta(n \lg n)$** 完成插值。
- **Theorem 30.8（卷積定理 Convolution theorem）**：對長度為 2 的冪 $n$ 之向量 $a, b$（補零至長度 $2n$），其卷積滿足：
  $$a \otimes b = \text{DFT}_{2n}^{-1}\!\left(\text{DFT}_{2n}(a) \cdot \text{DFT}_{2n}(b)\right)$$

> **原文引用（PDF p.1150）**
> "Thus, the FFT and the inverse FFT provide a way to transform a polynomial of degree-bound n back and forth between its coefficient representation and a point-value representation in only Θ(n lg n) time."

---

## 重點 5：蝶形運算、位元反轉置換與平行 FFT 電路（30.3）

訊號處理常將 FFT 直接做成硬體電路以追求極致速度（PDF p.1152–1157）：

1. **蝶形運算（Butterfly operation，Fig. 30.3）**：`FFT` 迴圈第 10–11 行重複計算了 $\omega y_k^{\text{odd}}$；改用暫存變數 $t = \omega y_k^{\text{odd}}$，再輸出 $u + t$ 與 $u - t$，把每次合併的複數乘法減半，電路交叉形似蝴蝶。
2. **位元反轉置換（Bit-reversal permutation，Fig. 30.5）**：觀察遞迴呼叫樹，每層依索引最低有效位元（LSB）為 0 往左、1 往右分流，一路剝除 LSB 至葉節點後，輸入排列恰好是把每個索引的 $\lg n$ 位元二進位反轉 `rev(k)`！例如 $n=8$ 葉節點順序為 `0, 4, 2, 6, 1, 5, 3, 7`（二進位 `000, 100, 010, 110, 001, 101, 011, 111`；*勘誤註記*：PDF p.1155 原文十進位列表 `0, 1, 2, 3, 4, 6, 7` 漏印了 `5`，但緊接的二進位列表正確列出 `101`）。只要預先對輸入做一次位元反轉置換，就能**由下而上（bottom-up）**逐層合併而免去遞迴呼叫。
3. **完整平行電路（Fig. 30.6）**：位元反轉後串接 $\lg n$ 個 stage；第 $s$ 層（$s = 1 \dots \lg n$，令 $m = 2^s$）包含 $n/2^s$ 組、每組 $2^{s-1}$ 個蝶形（旋轉因子 $\omega_m^0, \dots, \omega_m^{m/2-1}$），每層共 $n/2$ 個完全獨立可並行的蝶形。電路總深度僅 **$\Theta(\lg n)$**，總蝶形數 **$\Theta(n \lg n)$**。

![FFT 多項式快速乘法流程與平行蝶形電路](images/ch30-fft-pipeline-and-circuit.png)

> **原文引用（PDF p.1156）**
> "The circuit begins with a bit-reversal permutation of the inputs, followed by lg n stages, each stage consisting of n/2 butterflies executed in parallel. Assuming that each butterfly circuit has constant depth, the full circuit has depth Θ(lg n). The butterfly operations at each level of recursion in the FFT procedure are independent, and so the circuit performs them in parallel."

**要記住的觀點**：遞迴的奇偶切分在實體記憶體與硬體電路上等價於「先做一次位元反轉置換，再跑 $\lg n$ 層就地（in-place）平行蝶形」。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 30 章 *Chapter Notes*（PDF p.1161–1162）回顧了 FFT 的歷史淵源與現代工程實作：

- **歷史起源**：大眾多將 FFT 歸功於 1960 年代的 **Cooley 與 Tukey**，但它其實早被多次獨立發現——Runge 與 König（1924）曾提出類似方法，Heideman、Johnson 與 Burrus 更將其溯源至 **1805 年的 C. F. Gauss**；只是直到現代數位電腦出現後，其革命性價值才被充分認識。
- **延伸領域**：一維訊號處理（Oppenheim & Schafer 亦涵蓋非 2 的冪之長度處理）、影像處理中的多維度 FFT（Gonzalez & Woods、Pratt），以及針對非等距取樣點（nonequispaced data）的近似 FFT（Ware）。
- **FFTW（"fastest Fourier transform in the West"）**：Frigo 與 Johnson 開發的高效函式庫——針對固定規模的重複 DFT，先由 planner 實測找出最適合目標硬體快取的分解策略，小規模子問題改以最佳化直線程式碼（straight-line code）執行，且對**任意大小 $n$（包含大質數）**皆保證 $\Theta(n \lg n)$。

> **原文引用（PDF p.1162）**
> "Cooley and Tukey [101] are widely credited with devising the FFT in the 1960s. The FFT had in fact been discovered many times previously, but its importance was not fully realized before the advent of modern digital computers. Although Press, Teukolsky, Vetterling, and Flannery attribute the origins of the method to Runge and König in 1924, an article by Heideman, Johnson, and Burrus [211] traces the history of the FFT as far back as C. F. Gauss in 1805."

---

## 精選習題／思考題

- **Exercise 30.1-7**（PDF p.1142）：給定兩個含 $n$ 個 $[0, 10n]$ 整數的集合 $A, B$，如何藉多項式編碼與 FFT 在 $O(n \lg n)$ 時間求出笛卡兒和 $C = \{x + y : x \in A, y \in B\}$ 及每個和出現的次數？
- **★ Exercise 30.2-6 & Problem 30-5（FFT using modular arithmetic）**（PDF p.1151, 1160–1161）：如何改在模算術環 $\mathbb{Z}_m$ 或質數模 $p = kn + 1$（以生成元冪次 $w = g^k \bmod p$ 當主 $n$ 次單位根）上執行無浮點捨入誤差的精確 FFT？
- **Exercise 30.3-4**（PDF p.1157）：假設已有 `BIT-REVERSE-OF(k, b)`，設計**就地（in-place）**執行位元反轉置換的 `BIT-REVERSE-PERMUTATION(a, n)` 偽代碼。
- **Problem 30-1（Divide-and-conquer multiplication）**（PDF p.1158）：僅用 3 次乘法計算 $(ax+b)(cx+d)$，由此推導高低半切分與奇偶切分兩種 $\Theta(n^{\lg 3})$ 多項式乘法，並推廣至 $n$-bit 大整數乘法。
- **Problem 30-2（Multidimensional FFT）**（PDF p.1158–1159）：證明 $d$ 維 DFT 可按任意維度順序逐維執行 1 維 FFT 完成，且總時間與維度 $d$ 無關，恆為 $O(n \lg n)$。

---

## 我的整理：本章帶走的 4 句話

1. **換個表示法，乘法從 $\Theta(n^2)$ 變 $\Theta(n)$**：係數相乘是麻煩的卷積，但點值相乘只是逐項相乘；只要先補零至 $2n$ 並把雙向轉換壓到 $\Theta(n \lg n)$，整體乘法就突破平方瓶頸。
2. **複數單位根是 FFT 成立的唯一魔法**：折半引理讓奇偶分治後的求值點數減半，消去引理讓蝶形成對正負複用，求和引理讓反矩陣只需把 $\omega_n$ 換成 $\omega_n^{-1}$ 再除以 $n$。
3. **逆 FFT 就是換個方向的 FFT**：Vandermonde 矩陣的逆矩陣具有完全對稱的結構，插值無須另寫演算法，直接複用同一個 $\Theta(n \lg n)$ 引擎。
4. **遞迴拆偶奇 $=$ 先位元反轉再逐層蝶形**：這個對應把頂層遞迴完全攤平成由下而上的就地迴圈或深度僅 $\Theta(\lg n)$ 的平行硬體電路。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.2 Getting Started](ch02-getting-started.md)（分治法、Problem 2-3 Horner 法則）+ [Ch.4 Divide-and-Conquer](ch04-divide-and-conquer.md)（Master Theorem）+ [Ch.28 Matrix Operations](ch28-matrix-operations.md)（線性方程組求解）+ [Appendix A & D](appendices.md)（等比級數與 Vandermonde 行列式）→ **本章 `Ch.30 Polynomials and the FFT`** → [Ch.31 Number-Theoretic Algorithms](ch31-number-theoretic-algorithms.md)（乘法群結構與模算術 FFT，對應 Problem 30-5）+ [Ch.26 Parallel Algorithms](ch26-parallel-algorithms.md)（對數深度平行電路結構）
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
