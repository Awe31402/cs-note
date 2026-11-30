# 第 31 章：Number-Theoretic Algorithms（數論演算法）

> 對應原書 PDF p.1164–1233｜**精簡版**

## 這章在幹嘛

數論曾被視為優美卻無用的純數學，如今因**公開金鑰密碼學（public-key cryptography）**而成為現代系統基石：核心仰賴「**找大質數很快、分解大質數乘積極難**」的計算不對稱性（PDF p.1164）。本章以八節構成完整工具鏈：先確立**位元長度複雜度模型**與整除／質因數分解基礎（31.1）→ 用**歐幾里得與擴展歐幾里得演算法**求最大公因數與線性組合（31.2）→ 建立**有限群與模算術**（31.3）→ 解**模線性方程**（31.4）與**中國剩餘定理**（31.5）→ 以**反覆平方法**加速模冪並建立「1 的非平凡平方根」判準（31.6）→ 最後組裝 **RSA 密碼系統**（31.7）與 **Miller-Rabin 隨機質數測試**（31.8）。

---

## 重點 1：位元長度模型與初等數論基石（開場 & 31.1）

密碼學面對的是大整數，輸入規模必須以**二進位位元數 $\beta = \lceil \lg(n+1) \rceil$** 衡量，而非整數個數：唯有在 $\lg a_1, \dots, \lg a_k$ 的多項式時間內完成才算多項式時間演算法（因此試除法 $O(\sqrt{n}) = O(2^{\beta/2})$ 實為**指數時間**，PDF p.1165、1216）。本章同時區分**算術運算次數**與**位元運算次數**，並以一般直式演算法乘、除、取餘各需 $\Theta(\beta^2)$ 位元運算為分析基準（書中另提分治乘法 $\Theta(\beta^{\lg 3})$ 與 $O(\beta \lg \beta \lg \lg \beta)$，PDF p.1165）。

> **原文引用（PDF p.1165）**
> "In this chapter, a “large input” typically means an input containing “large integers” rather than an input containing “many integers” (as for sorting). Thus, the size of an input depends on the number of bits required to represent that input, not just the number of integers in the input."

31.1 節的四個數論基石（PDF p.1166–1172）：(1) **除法定理（Theorem 31.1）**：任意 $a \in \mathbb{Z}, n > 0$ 有唯一商 $q = \lfloor a/n \rfloor$ 與餘數 $0 \le r < n$ 使 $a = qn + r$，將整數劃分為 $n$ 個等價類 $[a]_n$（記作 $\mathbb{Z}_n = \{0, \dots, n-1\}$）；(2) **$\gcd$ 的線性組合刻畫（Theorem 31.2）**：$\gcd(a, b)$ 是 $\{ax + by : x, y \in \mathbb{Z}\}$ 中**最小的正整數**（證明關鍵：設最小正線性組合 $s = ax + by$，則 $a \bmod s = a - qs$ 亦為線性組合且 $< s$，故必為 $0$，得 $s \mid a$ 且 $s \mid b$）；(3) **互質乘積（Theorem 31.6）**：$\gcd(ab, p) = 1 \iff \gcd(a, p) = \gcd(b, p) = 1$；(4) **唯一質因數分解（Theorem 31.7–31.8）**：質數滿足 $p \mid ab \implies p \mid a$ 或 $p \mid b$，故任意合數皆可唯一分解為 $p_1^{e_1} \cdots p_r^{e_r}$。

**要記住的觀點**：大數複雜度一律看位元數 $\beta$；Theorem 31.2 將 $\gcd$ 轉化為線性組合，是後面模反元素與群論推導的源頭。

---

## 重點 2：歐幾里得演算法、Lamé 定理與擴展歐幾里得（31.2）

因大數分解無多項式時間解法，算 $\gcd$ 必須繞過質因數分解，改用 **Theorem 31.9（GCD recursion theorem）**：$\gcd(a, b) = \gcd(b, a \bmod b)$（由 $a \bmod b = a - qb$ 可證兩邊互相整除，PDF p.1174–1175）。

> **原文引用（PDF p.1174）**
> "In this section, we describe Euclid’s algorithm for efficiently computing the greatest common divisor of two integers. When we analyze the running time, we’ll see a surprising connection with the Fibonacci numbers, which yield a worst-case input for Euclid’s algorithm."

**最壞情況分析**：因每步 $a \ge b + (a \bmod b)$，**Lemma 31.10** 以歸納法證出若 `EUCLID(a, b)`（$a > b \ge 1$）遞迴 $k$ 次，必有 $a \ge F_{k+2}$ 且 $b \ge F_{k+1}$。由此立即得 **Theorem 31.11（Lamé's theorem）**：$b < F_{k+1} \implies$ 遞迴少於 $k$ 次，且相鄰費氏數 $(F_{k+1}, F_k)$ 恰好打到上界 $k-1$ 次。由 $F_k \approx \phi^k / \sqrt{5}$ 得遞迴次數為 $O(\lg b) = O(\beta)$ 次算術運算、粗估 $O(\beta^3)$ 位元運算（Problem 31-2 可收緊至 $O(\beta^2)$，PDF p.1176–1178）。

**擴展歐幾里得演算法**在遞迴回傳時同步算出滿足 $d = \gcd(a, b) = ax + by$ 的係數（關鍵替換：$d = b x' + (a - \lfloor a/b \rfloor b) y' = a y' + b(x' - \lfloor a/b \rfloor y')$，如 `EXTENDED-EUCLID(99, 78) = (3, -11, 14)`，PDF p.1178–1179）：

```text
EXTENDED-EUCLID(a, b)
1  if b == 0
2      return (a, 1, 0)
3  else (d', x', y') = EXTENDED-EUCLID(b, a mod b)
4      (d, x, y) = (d', y', x' - floor(a/b) * y')
5      return (d, x, y)
```

**要記住的觀點**：相鄰費氏數鎖定 `EUCLID` 為 $O(\lg b)$ 次呼叫；`EXTENDED-EUCLID` 以同等時間求得 $(x, y)$，直接解鎖模除法與 RSA 私鑰計算。

---

## 重點 3：有限群架構、模算術與子群階數（31.3）

為嚴格定義**模除法**，本章引入滿足封閉性、單位元、結合律與唯一反元素的**群（group）** $(S, \oplus)$，並建立兩個核心**有限交換群（finite abelian groups）**（PDF p.1181–1186）：

| 群 | 元素集合 | 運算與單位元 | 群大小 | 反元素求法 |
|---|---|---|---|---|
| 加法群 $(\mathbb{Z}_n, +_n)$（Thm 31.12） | $\{0, 1, \dots, n-1\}$ | $+_n$，單位元 $0$ | $n$ | $(-a) \bmod n$ |
| 乘法群 $(\mathbb{Z}_n^*, \cdot_n)$（Thm 31.13） | $\{[a]_n \in \mathbb{Z}_n : \gcd(a, n) = 1\}$ | $\cdot_n$，單位元 $1$ | $\phi(n) = n \prod_{p \mid n}(1 - \frac{1}{p})$ | `EXTENDED-EUCLID(a, n)` 之 $x$ |

其中 $\phi(n)$ 為 **Euler's phi function**（質數 $p$ 時 $\phi(p) = p-1$；$n = pq$ 時 $\phi(pq) = (p-1)(q-1)$）。後續所有證明皆建立在四條子群結論上（PDF p.1187–1189）：**Theorem 31.14**（有限群的非空封閉子集即為子群）、**Theorem 31.15（Lagrange's theorem）**與 **Corollary 31.16**（真子群大小必 $\le |S|/2$，為 Miller-Rabin 錯誤率關鍵）、**Theorem 31.17 & Corollary 31.18**（生成子群 $\langle a \rangle$ 大小等於元素週期 $\text{ord}(a)$），以及 **Corollary 31.19**（有限群任意元素皆滿足 $a^{(|S|)} = e$）。

> **原文引用（PDF p.1187）**
> "If (S, ⊕) is a finite group and (S′, ⊕) is a subgroup of (S, ⊕), then |S′| is a divisor of |S|."

**要記住的觀點**：Lagrange 定理一手推出「真子群 $\le$ 母群一半」（封鎖 Miller-Rabin 誤判率），另一手推出 $a^{(|S|)} = e$（直出歐拉與費馬小定理）。

---

## 重點 4：解模線性方程與中國剩餘定理（31.4 & 31.5）

**模線性方程 $ax \equiv b \pmod n$（31.4，PDF p.1190–1195）**：**Theorem 31.20** 證明在加法群 $\mathbb{Z}_n$ 中 $\langle a \rangle = \langle d \rangle$（$d = \gcd(a, n)$，大小 $n/d$）。故方程有解若且唯若 $d \mid b$（Corollary 31.21），且有解時恰有 **$d$ 個相異解**（Corollary 31.22）：透過 `(d, x', y') = EXTENDED-EUCLID(a, n)` 得特解 $x_0 = x'(b/d) \bmod n$，再加間距 $n/d$ 輸出全部 $d$ 個解 $x_i = (x_0 + i(n/d)) \bmod n$（Theorem 31.23–31.24，`MODULAR-LINEAR-EQUATION-SOLVER` 耗時 $O(\lg n + \gcd(a, n))$ 次算術運算）。特別地，當 $\gcd(a, n) = 1$ 時有唯一解（Corollary 31.25），且 $ax \equiv 1 \pmod n$ 存在唯一**模乘法反元素** $a^{-1} \bmod n$（Corollary 31.26）。

**中國剩餘定理（Chinese Remainder Theorem, CRT，Theorem 31.27，31.5，PDF p.1196–1200）**：若 $n = n_1 \cdots n_k$ 且各 $n_i$ 兩兩互質，映射 $a \leftrightarrow (a \bmod n_1, \dots, a \bmod n_k)$ 是 $\mathbb{Z}_n$ 與 $\mathbb{Z}_{n_1} \times \cdots \times \mathbb{Z}_{n_k}$ 間的**雙射（bijection）**，加、減、乘皆可於各分量獨立計算。

> **原文引用（PDF p.1196）**
> "The “Chinese remainder theorem” provides a correspondence between a system of equations modulo a set of pairwise relatively prime moduli (for example, 3, 5, and 7) and an equation modulo their product (for example, 105)."

反向還原的構造直覺：令 $m_i = n/n_i$（與 $n_i$ 互質），建基底 $c_i = m_i (m_i^{-1} \bmod n_i)$ 使 $c_i \leftrightarrow (0, \dots, 1, \dots, 0)$ 只在第 $i$ 維為 $1$，於是 $a = (\sum_{i=1}^k a_i c_i) \bmod n$ 同時滿足所有同餘式（例：模 $5, 13$ 得 $c_1 = 26, c_2 = 40$）。兩項核心推論為 **Corollary 31.28**（聯立同餘方程組模 $n$ 有唯一解）與 **Corollary 31.29**（$x \equiv a \pmod{n_i}$ 對所有 $i$ 成立 $\iff x \equiv a \pmod n$）。

**要記住的觀點**：CRT 既是將大模運算拆解成互質小模的結構定理，也是 RSA 正確性與 Miller-Rabin 處理 Carmichael 數的證明橋樑。

---

## 重點 5：元素的冪次、1 的非平凡平方根與反覆平方法（31.6）

將 Corollary 31.19 套進 $\mathbb{Z}_n^*$ 立即得 **Theorem 31.30（Euler's theorem）**：$\forall a \in \mathbb{Z}_n^*,\ a^{\phi(n)} \equiv 1 \pmod n$；特化至質數 $p$ 得 **Theorem 31.31（Fermat's theorem）**：$\forall a \in \mathbb{Z}_p^*,\ a^{p-1} \equiv 1 \pmod p$。若 $\mathbb{Z}_n^*$ 存在生成元 $g$ 則稱循環群（Theorem 31.32：僅 $n = 2, 4, p^e, 2p^e$），其指數遵循離散對數定理 $g^x \equiv g^y \pmod n \iff x \equiv y \pmod{\phi(n)}$（Theorem 31.33，PDF p.1201–1203）。

**1 的非平凡平方根（Theorem 31.34 & Corollary 31.35，PDF p.1203–1204）**：對奇質數冪次 $p^e$，$x^2 \equiv 1 \pmod{p^e} \iff p^e \mid (x-1)(x+1)$；因奇質數不能同時整除差為 $2$ 的兩數，故僅有平凡解 $x \equiv \pm 1$。取逆否命題即得合數證據：**若存在 $x \not\equiv \pm 1 \pmod n$ 滿足 $x^2 \equiv 1 \pmod n$（如 $6^2 \equiv 1 \pmod{35}$），則 $n$ 必為合數**。

**反覆平方法（Repeated Squaring）**在多項式時間內計算模冪 $a^b \bmod n$（對 $\beta$-bit 輸入遞迴 $\beta$ 至 $2\beta-1$ 次，需 **$O(\beta)$ 次算術運算、$O(\beta^3)$ 次位元運算**，PDF p.1204–1205）：

```text
MODULAR-EXPONENTIATION(a, b, n)
1  if b == 0
2      return 1
3  elseif b mod 2 == 0
4      d = MODULAR-EXPONENTIATION(a, b/2, n)   // b is even
5      return (d * d) mod n
6  else d = MODULAR-EXPONENTIATION(a, b - 1, n) // b is odd
7      return (a * d) mod n
```

> **原文引用（PDF p.1204）**
> "Modular exponentiation is an essential operation in many primality-testing routines and in the RSA public-key cryptosystem. The method of repeated squaring solves this problem efficiently."

**要記住的觀點**：反覆平方法讓大指數模冪落入 $O(\beta^3)$ 位元時間；「抓到 1 的非平凡平方根 $\implies$ 必為合數」則是破解 Carmichael 數的利刃。

---

## 重點 6：RSA 公開金鑰密碼系統與數位簽章（31.7）

公開金鑰系統為每位參與者配對一組互為反函數的雙射 $P_A, S_A$，滿足 $S_A(P_A(M)) = P_A(S_A(M)) = M$：公開金鑰 $P_A$ 公開散布、私密金鑰 $S_A$ 嚴格保密，調換套用順序即可分別實現**保密加密**與**數位簽章**（PDF p.1206–1210）：

![CLRS 第 31 章數論工具鏈與 RSA 公開金鑰雙流程](images/ch31-rsa-and-toolchain.png)

> **原文引用（PDF p.1207）**
> "The RSA public-key cryptosystem relies on the dramatic difference between the ease of finding large prime numbers and the difficulty of factoring the product of two large prime numbers."

**RSA 建鑰與正確性（PDF p.1210–1212）**：隨機選兩大質數 $p \neq q$（2021 年實務常用 2048–4096 位元模數）→ 算 $n = pq$ 與 $\phi(n) = (p-1)(q-1)$ → 選小奇數 $e$ 與 $\phi(n)$ 互質 → 用 `EXTENDED-EUCLID` 求 $d = e^{-1} \bmod \phi(n)$ → 公鑰 $P=(e,n)$、私鑰 $S=(d,n)$，轉換為 $P(M) = M^e \bmod n$（$\lg e = O(1)$ 時只需 $O(\beta^2)$ 位元運算）與 $S(C) = C^d \bmod n$（$O(\beta^3)$）。**Theorem 31.36 正確性關鍵**：由 $ed = 1 + k(p-1)(q-1)$ 與費馬小定理，對**所有** $M \in \mathbb{Z}_n$（含 $p \mid M$）皆有 $M^{ed} \equiv M \pmod p$ 與 $\pmod q$，再以 **CRT Corollary 31.29** 合併得 $M^{ed} \equiv M \pmod n$。

**安全與實務部署（PDF p.1213–1214）**：會分解 $n$ 就能破解 RSA，但逆命題「分解難 $\implies$ RSA 難」仍未獲證。實務採**混合模式**提速：長訊息以隨機短金鑰 $K$ 做對稱加密、只用 RSA 加密 $K$；簽章則先過**抗碰撞雜湊（collision-resistant hash）**產生短指紋 $h(M)$ 再簽章，並以受信任機構 $T$ 簽發的**憑證（certificates）**驗證公鑰歸屬。

**要記住的觀點**：RSA 是整章的集大成——Miller-Rabin 找 $p, q$、Extended Euclid 算 $d$、反覆平方執行轉換、費馬與 CRT 擔保正確性。

---

## 重點 7：質數密度與 Miller-Rabin 隨機質數測試（★ 31.8）

產生大質數仰賴**質數定理（Theorem 31.37）**：$\lim_{n \to \infty} \frac{\pi(n)}{n / \ln n} = 1$，隨機數為質數的機率約 $1/\ln n$，期望只需抽測 $\ln n$ 次即可找到大質數（1024-bit 約 710 次，僅試奇數可減半，PDF p.1215–1216）。單純費馬測試 `PSEUDOPRIME(n)` 僅驗 $2^{n-1} \bmod n \neq 1$，雖有單側錯誤（`COMPOSITE` 必真），卻會被對**所有** $a \in \mathbb{Z}_n^*$ 皆滿足 $a^{n-1} \equiv 1 \pmod n$ 的 **Carmichael numbers**（如 $561, 1105, 1729$）徹底欺騙（PDF p.1217–1219）。

**Miller-Rabin 演算法**透過兩項升級消除漏洞（PDF p.1219–1223）：隨機抽 $s$ 個底數 $a \in [2, n-2]$；將奇數 $n-1$ 寫成 $2^t u$（$u$ 為奇數），由 $x_0 = a^u \bmod n$ 反覆平方 $t$ 次得序列 $X = \langle x_0, \dots, x_t \rangle$。過程中一旦出現 **$x_i = 1$ 但 $x_{i-1} \notin \{1, n-1\}$**（抓到 1 的非平凡平方根，Corollary 31.35）或最終 $x_t \neq 1$（違反費馬定理），`WITNESS(a, n)` 立即回傳 `TRUE` 證明 $n$ 為合數（例如 $n = 561, a = 7$ 產生 $\langle 241, 298, 166, 67, 1 \rangle$，直接攔截 $67$）。

> **原文引用（PDF p.1223）**
> "If MILLER-RABIN returns PRIME, then there is a very slim chance that it has made an error. Unlike PSEUDOPRIME, however, the chance of error does not depend on n: there are no bad inputs for this procedure. Rather, it depends on the size of s and the “luck of the draw” in choosing base values a."

**錯誤率證明核心（Theorem 31.39 & 31.40，PDF p.1223–1228）**：對任意奇合數 $n$，所有抓不到破綻的非證人必被困在 $\mathbb{Z}_n^*$ 的某個**真子群 $B$** 中——非 Carmichael 數直接取 $B = \{x \in \mathbb{Z}_n^* : x^{n-1} \equiv 1\}$；Carmichael 數則先反證非質數冪次並拆成互質合數 $n = n_1 n_2$，取滿足 $v^{2^j u} \equiv -1 \pmod n$ 的最大 $j$ 定義 $B = \{x \in \mathbb{Z}_n^* : x^{2^j u} \equiv \pm 1\}$，再靠 **CRT** 造出 $w \equiv v \pmod{n_1},\ w \equiv 1 \pmod{n_2}$ 落於 $B$ 外。依 **Corollary 31.16**，$|B| \le |\mathbb{Z}_n^*|/2 \le (n-1)/2$，故至少一半底數是證人，跑 $s$ 輪誤判率 $\le 2^{-s}$（進階界線可更緊至 $(n-1)/4$；貝氏分析指出 1024-bit 隨機數約需 9 輪克服先驗偏差，實務取 $s = 50$ 已足夠），總耗時 **$O(s\beta)$ 次算術運算、$O(s\beta^3)$ 次位元運算**。

**要記住的觀點**：Miller-Rabin 靠平方鏈上攔截「1 的非平凡平方根」擊破 Carmichael 數，且錯誤率 $\le 2^{-s}$ 對所有輸入一視同仁。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 31 章 *Chapter Notes*（PDF p.1231–1233）梳理了橫跨兩千年的數論演算法史：歐幾里得演算法見於公元前約 300 年《幾何原本》第 7 卷（可能源自前 375 年的 Eudoxus），堪稱最古老的非平凡演算法；CRT 歷經孫子、Nicomachus、秦九韶（1247）至 Euler（1734）完整證明。質數測試由 Miller 與 Rabin（及 Bach、Monier 的分析）推向實用，2002 年 **Agrawal、Kayal 與 Saxena（AKS）**更首度提出**確定性多項式時間**演算法（惟實務上隨機測試仍較快）。公鑰概念由 Diffie 與 Hellman 提出，RSA 由 Rivest、Shamir 與 Adleman（1977）發明，後續 Goldwasser、Micali 等人深化安全證明；大數分解則以**一般數體篩法**（時間約 $L(1/3, n)^{1.902+o(1)}$）與 Lenstra 的**橢圓曲線法**（擅找小質因數）最具代表。

> **原文引用（PDF p.1232）**
> "For many years primality-testing was the classic example of a problem where randomization appeared to be necessary to obtain an efficient (polynomial-time) algorithm. In 2002, however, Agrawal, Kayal, and Saxena [4] surprised everyone with their deterministic polynomial-time primality-testing algorithm."

---

## 精選習題／思考題

- **Exercise 31.1-8**（PDF p.1173）：設計對位元數 $\beta$ 的多項式時間演算法，判斷 $\beta$-bit 整數 $n$ 是否為非平凡冪次 $a^k$（$k > 1$）。
- **Exercise 31.2-5 & 31.2-6**（PDF p.1180）：將 `EUCLID(a, b)` 遞迴次數收緊至 $1 + \log_\phi(b / \gcd(a, b))$，並推導 `EXTENDED-EUCLID(F_{k+1}, F_k)` 的回傳值。
- **★ Exercise 31.7-3**（PDF p.1215）：證明 RSA 具乘法性 $P_A(M_1) P_A(M_2) \equiv P_A(M_1 M_2) \pmod n$，並推論能解密 1% 密文就能以高機率解密所有密文。
- **★ Exercise 31.8-2 & 31.8-3**（PDF p.1228–1229）：證明 Carmichael 數必無平方因數且至少為三個質數乘積；並證拿到 1 的非平凡平方根 $x$ 即可用 $\gcd(x \pm 1, n)$ 直接分解 $n$。
- **Problem 31-1 & 31-2**（PDF p.1229–1230）：設計無除法的二進位 GCD 演算法；並以勢能 $\mu(a, b) = (1+\lg a)(1+\lg b)$ 證出 `EUCLID` 僅需 $O(\beta^2)$ 位元運算。

---

## 我的整理：本章帶走的 5 句話

1. **大數演算法看位元數 $\beta$，不看數值 $n$**：$O(\sqrt{n}) = O(2^{\beta/2})$ 是指數時間，GCD、模反元素、模冪與質數測試皆須落在 $\beta$ 的多項式時間內。
2. **`EXTENDED-EUCLID` 是模除法的萬能鑰匙**：費氏數列鎖定 $O(\lg b)$ 次遞迴，一次算出 $\gcd(a, b)$ 與線性組合係數，解模線性方程與求 $a^{-1} \bmod n$ 全靠它。
3. **群論將同餘結構收斂成兩把利器**：Lagrange 定理同時生出「真子群 $\le$ 母群一半」與歐拉／費馬小定理；CRT 則在互質模數間建立無損雙射。
4. **RSA 勝在「雙向同式、難易懸殊」**：公私鑰互為反函數兼顧加密與簽章，正確性由費馬加 CRT 撐起，安全性立基於質數易找、分解極難。
5. **Miller-Rabin 靠「1 的非平凡平方根」擊穿 Carmichael 數**：任意奇合數的非證人必落入 $\mathbb{Z}_n^*$ 真子群，單次誤判 $\le 1/2$，$s$ 輪即可壓低至 $2^{-s}$。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.3 Characterizing Running Times](ch03-characterizing-running-times.md)（模記號與費氏數列）+ [Ch.5 Probabilistic Analysis](ch05-probabilistic-analysis.md) & [Appendices](appendices.md)（附錄 C 幾何分布與貝氏定理）→ **本章 `Ch.31 Number-Theoretic Algorithms`** → [Ch.32 String Matching](ch32-string-matching.md)（Rabin-Karp 模算術雜湊）+ [Ch.34 NP-Completeness](ch34-np-completeness.md)（位元編碼多項式時間與分解難度）；大數乘法亦呼應 [Ch.30 Polynomials and the FFT](ch30-polynomials-and-fft.md)，模除運算與 [Ch.11 Hash Tables](ch11-hash-tables.md) 互為應用。
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
