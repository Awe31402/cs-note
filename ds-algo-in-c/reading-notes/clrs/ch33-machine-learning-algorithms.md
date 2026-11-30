# 第 33 章：Machine-Learning Algorithms（機器學習演算法）

> 對應原書 PDF p.1293–1342｜**精簡版**

## 這章在幹嘛

機器學習是 AI 的子領域，跟統計與最佳化關係密切：從手上的資料提出「假設（hypothesis）」，再用它預測新資料（PDF p.1293）。本章不談深度學習，只挑三個**演算法味道最濃**的代表：**k-means 分群**（33.1，非監督式學習，Lloyd 迭代法）→ **乘法權重法**（33.2，線上學習，跟著一群「專家」預測，錯誤數接近最好的專家）→ **梯度下降**（33.3，對凸函數「往下坡走」，用勢能函數做收斂分析）。三者的共同骨架是：**定義參數空間 → 定義「假設有多差」的目標函數 → 用最佳化程序把它壓到（局部）最小**。

---

## 重點 1：三種學習型態與本章的統一框架

書中先劃出三種學習型態（PDF p.1294）：
- **監督式學習（supervised learning）**：訓練資料都有標籤（label），例如垃圾郵件分類；先**訓練（training）**再**預測（prediction）**。
- **非監督式學習（unsupervised learning）**：資料沒有標籤，例如 33.1 的分群。
- **強化學習（reinforcement learning）**：在環境中行動、拿回饋、更新模型；**書中提到但本章不涵蓋**。
- **線上學習（online learning）**：訓練與預測交錯進行（呼應第 27 章）。

接著用 Lloyd 演算法歸納出許多機器學習演算法共用的三步驟（PDF p.1305）：(1) 用參數 $\theta$ 定義**假設空間**，每個 $\theta$ 對應一個假設 $h_\theta$；(2) 定義 $f(E, \theta)$ 衡量假設對訓練資料 $E$ 有多差；(3) 用最佳化程序找使 $f$（局部）最小的 $\theta^*$。

> **原文引用（PDF p.1305）**
> "In this framework, we see that optimization becomes a powerful tool for machine learning."

**要記住的觀點**：本章三個演算法都可以看成「挑一個目標函數，然後最小化它」；差別在目標函數的形狀與資料怎麼到來。

---

## 重點 2：k-means 問題與 Lloyd 演算法（33.1）

**問題**：給 $n$ 個 $d$ 維點 $S$ 與整數 $k$，找 $k$ 個中心 $C = \langle c^{(1)}, \dots, c^{(k)} \rangle$，使每個點到**最近中心**的距離平方和 $f(S, C)$ 最小（PDF p.1300–1301）。這是 **NP-hard**，所以只求**局部最小**。

兩個「各自最佳」的定理，正好交替使用：
- **Theorem 33.1**（中心給定叢集）：叢集的最佳中心是它的**質心（centroid，平均值）**。證明關鍵：每一維都是凸二次函數，對中心微分令其為 0，就得到平均值（PDF p.1302）。
- **Theorem 33.2**（叢集給定中心）：把每個點分到**最近的中心**（nearest-center rule），就是最佳分法（PDF p.1303）。

**Lloyd 演算法**（PDF p.1303–1304）：

```text
1. 隨機從 S 挑 k 個點當初始中心
2. 用最近中心規則分群（平手時不換，除非新中心「嚴格」更近）
3. 若沒有任何點換群 → 停止並回傳
4. 每群中心改成該群質心（空群設為零向量）→ 回到 2
```

- **一定會停**：重算質心不會讓 $f$ 變大（Thm 33.1），換群只在 $f$ **嚴格變小**時發生，而分群方式最多 $k^n$ 種。
- **每輪成本** $O(dkn)$，總時間 $O(Tdkn)$（$T$ 為迭代次數）。實務上常在 $f$ 降幅低於門檻時提早停，並用不同隨機初值多跑幾次取最好（PDF p.1304–1305）。
- 書中例子：美國本土 48 州首府加 DC 分成 $k=4$ 群，第 11 輪與第 10 輪 $f$ 相同而停止；另一個應用是**向量量化（vector quantization）**，把照片顏色壓到 $k$ 種，每像素只需 $\lceil \lg k \rceil$ 位元（PDF p.1306–1308）。

> **原文引用（PDF p.1304）**
> "Lloyd’s procedure ensures that a point is reassigned to a different cluster only when such an operation strictly decreases f(S, C). Thus each iteration of Lloyd’s procedure, except the last iteration, must strictly decrease f(S, C)."

**要記住的觀點**：Lloyd 就是「固定中心最佳化分群、固定分群最佳化中心」兩步交替；每步都不變差，所以會停在局部最小，但不保證全域最佳（Problem 33-3 連一維都有反例）。

---

## 重點 3：專家預測問題與「後悔值」（33.2）

**情境**：$T$ 個事件，每個結果是 0 或 1。事件發生前，$n$ 位**專家（experts）** 各給一個預測；你只能根據專家的預測與他們過去的表現，給出自己的預測，事後才知道結果（PDF p.1309）。專家可能彼此相關、甚至聯手騙你。

衡量標準是**後悔值（regret）** $m - m^*$：你的錯誤數 $m$ 減掉**事後看來最好的專家**的錯誤數 $m^*$（PDF p.1310）。

**暖身——Lemma 33.3**：若有一位專家**永遠正確**，就能做到最多 $\lceil \lg n \rceil$ 次錯誤。做法是保留「還沒錯過」的專家集合 $S$，每次跟 $S$ 的**多數決**。每當你錯一次，$S$ 裡至少一半的專家也錯了、被踢掉，所以 $|S|$ 最多減半 $\lceil \lg n \rceil$ 次就只剩那位完美專家（PDF p.1310–1311）。這其實就是對專家做二分搜尋。

> **原文引用（PDF p.1310）**
> "The goal of the algorithm is to limit the number of mistakes you make to be close to the number of mistakes that the best of the experts makes."

**要記住的觀點**：即使事先不知道誰最好，只要「錯一次就砍掉一半的信任」，錯誤數就只跟 $\lg n$ 有關。

---

## 重點 4：WEIGHTED-MAJORITY 與勢能分析（33.2）

沒有完美專家時，改成**不踢人、只降權**：每位專家權重初始為 1，每次加權多數決（`upweight ≥ downweight` 就猜 1）；結果揭曉後，**猜錯的專家權重乘上 $1-\gamma$**（$0 < \gamma \le 1/2$），猜對的不動（PDF p.1311–1312）。

**Theorem 33.4 的證明骨架**（PDF p.1313–1315）：
1. 取勢能函數 $W^{(t)}$ = 所有權重總和，初始 $W = n$。
2. **演算法每錯一次**，猜錯的那一邊至少佔總權重一半，而且全部乘上 $1-\gamma$，所以 $W$ 至少縮成原來的 $(1 - \gamma/2)$ 倍。
3. 另一方面，專家 $E_i$ 錯 $m_i$ 次後權重是 $(1-\gamma)^{m_i}$，而總和 $W$ 一定大於任何單一權重。
4. 兩邊夾住 $W$，取自然對數，再用 $-x - x^2 \le \ln(1-x) \le -x$（$0 < x \le 1/2$）整理，得到對**每一位專家**：

$$m \le 2(1+\gamma)\, m_i + \frac{2 \ln n}{\gamma}$$

所以後悔值上界是 $(1+2\gamma)m^* + (2\ln n)/\gamma$：錯誤數大約是最好專家的兩倍，再加一個通常比 $m^*$ 長得慢的項。書中數值例子：$T = 1000$、$n = 20$、最好專家錯 50 次，取 $\gamma = 1/4$ 時最多錯 149 次（PDF p.1316）。

> **原文引用（PDF p.1312）**
> "The WEIGHTED-MAJORITY procedure doesn’t do much worse than any expert. In particular, it doesn’t do much worse than the best expert."

**隨機化版本**（Exercise 33.2-4）：把權重當機率分布、抽一位專家照抄，期望錯誤數可降到 $(1+\epsilon)m^* + (\ln n)/\epsilon$，把「兩倍」那個因子拿掉（PDF p.1316–1317）。

**要記住的觀點**：權重總和是勢能——你每犯一次錯，勢能就掉一個固定比例；但最好的專家權重撐住了勢能的下限，兩者一夾就得到後悔值上界。

---

## 重點 5：梯度下降——凸函數上的勢能收斂分析（33.3）

**想法**：在丘陵地形想最快走到低處，就朝「最陡的下坡方向」走一小段、重新評估、再走一小段。**梯度（gradient）** $\nabla f$ 指向函數增加最快的方向，所以每步往**反方向**走（PDF p.1318–1319）：

```text
GRADIENT-DESCENT(f, x(0), γ, T)
1  sum = 0                                  // n-dimensional vector
2  for t = 0 to T - 1
3      sum = sum + x(t)
4      x(t+1) = x(t) - γ · (∇f)(x(t))
5  x-avg = sum / T
6  return x-avg
```

- 一般函數只會收斂到**局部最小**，步長太大還會衝過頭（PDF p.1320–1321）。
- **凸函數（convex function）**：任何局部最小都是全域最小（反證：若 $y$ 更低，$x$ 與 $y$ 連線上靠近 $x$ 的點就比 $x$ 低，PDF p.1323）。

**Theorem 33.8**（PDF p.1324–1328）：設 $R = \lVert x^{(0)} - x^* \rVert$（起點離最佳解多遠）、$L$ 為梯度大小上界，取步長 $\gamma = R/(L\sqrt{T})$，則 $f(\text{x-avg}) - f(x^*) \le RL/\sqrt{T}$。

證明核心是**攤還分析**（借用第 16 章）：取勢能 $\Phi^{(t)} = \lVert x^{(t)} - x^* \rVert^2 / (2\gamma)$（離最佳解距離平方），證明每步的「攤還進度」$f(x^{(t)}) - f(x^*) + \Phi^{(t+1)} - \Phi^{(t)} \le \gamma L^2/2$（Lemma 33.9，靠 Lemma 33.6「凸函數在切平面之上」）。全部加起來望遠鏡相消，再用 Lemma 33.7（凸函數的平均點不比平均值差）得到 $\epsilon = \gamma L^2/2 + R^2/(2\gamma T)$，平衡兩項即得定理。

> **原文引用（PDF p.1328–1329）**
> "The number of iterations thus depends on the square of R and L and, most importantly, on 1/ϵ2. (The definition of L from inequality (33.21) depends on T, but we may know an upper bound on L that doesn’t depend on the particular value of T.) Thus, if you want to halve your error bound, you need to run four times as many iterations."

（引文中的 `1/ϵ2` 即 $1/\epsilon^2$，所需迭代數 $T = R^2L^2/\epsilon^2$。）

**實務補充**（PDF p.1329）：通常不知道 $R$（要先知道 $x^*$）與 $L$，可改用**線搜尋（line search）**：步長先倍增到不再改善，再在 $[s, 2s]$ 二分搜尋。

**要記住的觀點**：梯度下降的收斂證明跟 WEIGHTED-MAJORITY 一樣是勢能法——勢能是「離終點還有多遠」，每步的真實進度加上勢能變化有上界，加總後就得到誤差上界。

---

## 重點 6：有限制的梯度下降與兩個應用

**有限制版本**（PDF p.1329–1332）：要在**閉凸集（closed convex body）** $K$ 內最小化時，每步走完後**投影（projection）** 回 $K$ 中最近的點 $\Pi_K(x)$。**Lemma 33.10**：投影不會讓你離 $K$ 裡的任何點（包括 $x^*$）更遠——因為凸性使 $\angle abb'$ 為鈍角，再用畢氏定理比較。所以勢能分析原封不動，**Theorem 33.11** 給出與無限制版相同的界。

**應用一：解線性系統**（PDF p.1332–1334）：解 $Ax = b$ 等價於最小化 $f(x) = \tfrac{1}{2}x^{\mathsf T}Ax - b^{\mathsf T}x$，因為 $\nabla f = Ax - b$；當 $A$ 半正定（Hessian 半正定 ⇒ 凸）就能用梯度下降近似求解。若 $R$、$L$ 不大，比 $\Theta(n^3)$ 的高斯消去法快。

**應用二：線性回歸**（PDF p.1334–1337）：用 $m$ 位病患的 $n$ 個屬性預測心臟病嚴重度，假設 $f(x) = w_0 + \sum_j w_j x_j$，**損失函數（loss function）** 取誤差平方和（最小平方法）。損失是線性函數的平方和，所以是凸的；每次算梯度只要 $O(nm)$，通常比第 28 章需要反矩陣的精確解快很多。**正則化（regularization）** 可用限制 $\lVert w \rVert \le B$ 實現，此時投影就是把 $w'$ 縮放成 $w' B / \lVert w' \rVert$，而且 $R = O(B)$、$L = O(B)$。

> **原文引用（PDF p.1329）**
> "Somewhat surprisingly, restricting to the constrained problem does not significantly increase the number of iterations of gradient descent."

**要記住的觀點**：投影到凸集只會讓你更靠近目標，所以「加限制」在分析上幾乎免費；正則化就是把「模型不要太複雜」寫成一個凸限制。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 33 章 *Chapter Notes*（PDF p.1340–1342）：
- **入門書**：AI 推薦 Russell 與 Norvig，機器學習推薦 Murphy。
- **k-means**：Lloyd 最先提出、Forgy 後來也提出，故又稱 Lloyd-Forgy 演算法。Mahajan 等人證明最佳分群**連平面上都是 NP-hard**；Kanungo 等人給出近似比 $9 + \epsilon$ 的近似演算法。
- **乘法權重**：Arora、Hazan 與 Kale 有綜述。這個想法被重新發現過很多次：賽局論中 Brown 的 Fictitious Play（Robinson 證明收斂）；機器學習中 Littlestone 的 Winnow，再由 Littlestone 與 Warmuth 擴展成 33.2 的 weighted-majority；與 Freund、Schapire 的 boosting、感知器（perceptron）及 packing 線性規劃演算法都密切相關。
- **梯度下降**：本章寫法大量參考 Bansal 與 Gupta 未出版的手稿，強調用勢能函數與攤還分析來解釋；其他論述見 Bubeck、Boyd 與 Vandenberghe、Nesterov。函數若 **$\alpha$-強凸（strongly convex）**，用變動步長可讓迭代數對 $\epsilon$ 只需線性而非平方，且與起點無關；**$\beta$-平滑（smooth）** 時也有更好的界。

> **原文引用（PDF p.1341）**
> "The treatment of gradient descent in this chapter draws heavily on the unpublished manuscript of Bansal and Gupta [35]. They emphasize the idea of using a potential function and using ideas from amortized analysis to explain gradient descent."

---

## 精選習題／思考題

- **Exercise 33.1-4**（PDF p.1307）：只有一個屬性（$d = 1$）時，如何在多項式時間找到**最佳** k-分群？（對照 Problem 33-3：Lloyd 連一維都可能停在非最佳解。）
- **Exercise 33.2-1**（PDF p.1316）：拿掉「有完美專家」的假設，集合 $S$ 空了就重設成全部專家，證明錯誤數最多 $m^* \lceil \lg n \rceil$。
- **Exercise 33.2-4**（PDF p.1317）：隨機化 WEIGHTED-MAJORITY，證明期望錯誤數最多 $(1+\epsilon)m^* + (\ln n)/\epsilon$。
- **Exercise 33.3-7**（PDF p.1337）：說明如何用梯度下降解 k-means 問題。
- **Problem 33-1 & 33-4**（PDF p.1338–1340）：牛頓法的二次收斂與梯度下降比較（以 $f(x) = (x-3)^2$、起點 3.5 為例）；以及一次只看一筆隨機資料的**隨機梯度下降（stochastic gradient descent）**。

---

## 我的整理：本章帶走的 4 句話

1. **機器學習演算法＝目標函數＋最佳化**：定義假設空間、定義「有多差」、再把它壓到最小，k-means、乘法權重與梯度下降都是這個模子。
2. **Lloyd 是兩個「局部最佳」交替**：質心是給定叢集的最佳中心，最近中心是給定中心的最佳分群；每步不變差所以必停，但只到局部最小。
3. **乘法權重靠勢能夾擊**：猜錯就讓總權重掉固定比例，最好專家的權重撐住下限，錯誤數約為最好專家的兩倍加 $O(\ln n / \gamma)$。
4. **梯度下降的收斂也是攤還分析**：勢能取「離最佳解的距離平方」，凸函數保證每步攤還進度有上界，誤差 $RL/\sqrt{T}$；投影到凸集不會讓分析變差。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.16 Amortized Analysis](ch16-amortized-analysis.md)（勢能法，用於乘法權重與梯度下降）+ [Ch.27 Online Algorithms](ch27-online-algorithms.md)（線上模型與對抗輸入）+ [Ch.28 Matrix Operations](ch28-matrix-operations.md)（線性系統與最小平方）+ [Ch.29 Linear Programming](ch29-linear-programming.md)（線性目標的特例）+ [Appendices](appendices.md)（附錄 C 凸函數、附錄 D 內積與半正定矩陣）→ **本章 `Ch.33 Machine-Learning Algorithms`** → [Ch.34 NP-Completeness](ch34-np-completeness.md)（k-means 是 NP-hard）+ [Ch.35 Approximation Algorithms](ch35-approximation-algorithms.md)（k-means 的 $9+\epsilon$ 近似）
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
