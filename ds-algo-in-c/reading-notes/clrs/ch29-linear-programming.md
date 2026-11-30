# 第 29 章：Linear Programming（線性規劃）

> 對應原書 PDF p.1098–1131｜**精簡版**

## 這章在幹嘛

許多最佳化問題都在「有限資源與相互衝突的限制」下求極大或極小值；只要目標函數與所有限制式皆為變數的線性函數，就是一個**線性規劃（Linear Programming, LP）**問題。不同於前幾版深入推導 Simplex 演算法細節，CLRS 第 4 版聚焦在**數學建模、幾何直覺與對偶理論**三大主軸（PDF p.1098–1101）：

1. **標準型、幾何與求解全景（29.1）**：從選舉廣告預算實例出發，定義線性規劃標準型，以二維圖解建立「凸可行域＋頂點最佳性」直覺，並比較 Simplex、橢球法、內點法與整數線性規劃（ILP）的複雜度分界。
2. **將問題建模為線性規劃（29.2）**：示範如何把最短路徑、最大流、最小費用流與多商品流轉成多項式大小的 LP，展現 LP 作為通用求解框架的威力。
3. **對偶性與基本定理（29.3）**：引入原問題（Primal）與對偶問題（Dual），證明弱對偶、以 Farkas 引理證明強對偶，並以線性規劃基本定理總結所有 LP 的三種可能結局。

---

## 重點 1：數學建模三步驟與線性規劃標準型（開場 & 29.1）

原書以「候選人分配 4 個議題的廣告預算、以最低花費贏得都市／郊區／鄉村最低票數門檻」開場（Fig. 29.1，PDF p.1098–1101），示範把現實問題轉成數學模型的三步標準流程：

1. **界定決策變數（decision variables）**：$x_1, \dots, x_n$（本例為 4 個議題各投入幾千元廣告費）。
2. **列出線性限制式（linear constraints）**：允許線性等式（$=$）與非嚴格不等式（$\le, \ge$），但**禁止嚴格不等式**（$<, >$）（否則可行域為開集，可能無最佳解）。
3. **寫出線性目標函數（objective function）**：欲極大化或極小化的線性函數（如最小化 $x_1 + x_2 + x_3 + x_4$，且 $x_j \ge 0$）。

> **原文引用（PDF p.1102）**
> "Linear programming does not allow strict inequalities. Formally, a linear-programming problem is the problem of either minimizing or maximizing a linear function subject to a finite set of linear constraints."

為統一討論，原書定義**標準型（standard form）**（Eqs. 29.11–29.16，PDF p.1103），其中 $A \in \mathbb{R}^{m\times n}$、$b \in \mathbb{R}^m$、$c, x \in \mathbb{R}^n$：$\max c^T x$ subject to $Ax \le b,\; x \ge 0$（最小化、等式或無符號變數皆可等價轉換，見 Ex. 29.1-6、29.1-7）。核心術語（PDF p.1103–1104）：滿足所有限制的賦值 $\bar{x}$ 稱為**可行解（feasible solution）**，其集合為**可行域（feasible region）**；無可行解稱**不可行（infeasible）**；目標值無上界則稱**無界（unbounded）**（注意：可行域無界仍可能有有限最佳值，見 Ex. 29.1-5）。

**要記住的觀點**：線性規劃建模只需三要素——決策變數、非嚴格線性限制、線性目標；標準型（$\max c^T x,\; Ax \le b,\; x \ge 0$）是一切理論分析與對偶轉換的統一介面。

---

## 重點 2：幾何直覺——凸可行域與「最佳解必在頂點」（29.1）

可行域內通常有無窮多個點，為什麼我們不用窮舉就能找到最佳解？原書以二維 LP（Eqs. 29.17–29.21，Fig. 29.2，PDF p.1104–1107）給出最關鍵的幾何直覺：

- 在 $(x_1, x_2)$ 平面上，每條線性不等式切出一個半平面，交集形成**凸（convex）**可行域（域內任意兩點連線皆完全落於域內，Footnote 1，PDF p.1131）。
- 目標函數 $x_1 + x_2 = z$ 是一族斜率為 $-1$ 的平行線；隨 $z$ 增大，這條線沿著目標梯度方向平移。
- 讓平行線仍與可行域有交集的最大 $z$，必切在可行域邊界上——交集不是**單一頂點**（如 Fig. 29.2 的 $(2, 6)$，目標值 $8$），就是**一條邊界線段**（線段上每點同為最佳，包含其兩個**頂點**端點）。

> **原文引用（PDF p.1106）**
> "It is no accident that an optimal solution to the linear program occurs at a vertex of the feasible region. The maximum value of z for which the line x1 + x2 = z intersects the feasible region must be on the boundary of the feasible region, and thus the intersection of this line with the boundary of the feasible region is either a single vertex or a line segment."

推廣至 $n$ 維空間完全同理：每條限制式是一個**半空間（half-space）**，其交集構成高維凸多胞體（原書此處稱 **simplex**），目標函數是一個**超平面（hyperplane）**；只要存在有限最佳解，**必至少有一個最佳解落在頂點上**。

![線性規劃核心直覺：凸可行域與頂點最佳性 vs. 原問題—對偶問題](images/ch29-lp-geometry-duality.png)

**要記住的觀點**：凸性＋線性目標保證「極值必在頂點取得」，把無窮連續空間的搜尋壓縮成離散頂點結構上的最佳化。

---

## 重點 3：三大 LP 求解家族 vs. 整數線性規劃（ILP）的複雜度懸崖（29.1）

CLRS 4e 不展開實作細節，而是精準對照三類主流 LP 演算法，並點出加上「整數限制」後的劇變（PDF p.1107–1108）：

| 演算法家族 | 移動軌跡 | 最壞時間複雜度 | 實務表現與定位 |
|---|---|---|---|
| **Simplex algorithm（單純形法）** | 沿可行域外圍邊界，從頂點跳到目標不降的相鄰頂點 | 指數時間（刻意構造反例） | 實務極快，目前部署最廣 |
| **Ellipsoid algorithm（橢球法）** | 持續縮小包覆可行域的橢球（書中僅提名稱與歷史地位） | **多項式時間**（史上首個） | 實務速度慢，理論意義大 |
| **Interior-point methods（內點法）** | 穿越可行域**內部**逼近，終點仍收斂至最佳頂點 | **多項式時間** | 大規模輸入可匹敵甚至超越 Simplex |

為什麼 Simplex 停在「所有相鄰頂點目標值都較小」的局部極大值時，就能斷定它是全域最佳？正是因為**可行域凸、目標函數線性，故局部最佳必為全域最佳**（PDF p.1107）。

> **原文引用（PDF p.1107）**
> "A second class of polynomial-time algorithms are known as interior-point methods. In contrast to the simplex algorithm, which moves along the exterior of the feasible region and maintains a feasible solution that is a vertex of the simplex at each iteration, these algorithms move through the interior of the feasible region. The intermediate solutions, while feasible, are not necessarily vertices of the simplex, but the final solution is a vertex."

若對一般 LP 額外要求所有變數必須取整數值，便成為**整數線性規劃（Integer Linear Program, ILP）**——難度瞬間從 P 躍升至 NP-hard：

> **原文引用（PDF p.1108）**
> "If you add to a linear program the additional requirement that all variables take on integer values, you have an integer linear program. Exercise 34.5-3 on page 1098 asks you to show that just finding a feasible solution to this problem is NP-hard. Since no polynomial-time algorithms are known for any NP-hard problems, there is no known polynomial-time algorithm for integer linear programming. In contrast, a general linear-programming problem can be solved in polynomial time."

**要記住的觀點**：一般實數 LP 屬於多項式可解（P），但只要要求變數為整數（ILP），連判斷「有無可行解」都變成 NP-hard。

---

## 重點 4：將圖論與網路流問題建模為線性規劃（29.2）

> **原文引用（PDF p.1111）**
> "Perhaps the most important aspect of linear programming is to be able to recognize when you can formulate a problem as a linear program. Once you cast a problem as a polynomial-sized linear program, you can solve it in polynomial time by the ellipsoid algorithm or interior-point methods."

對已有專屬演算法的問題（如 Dijkstra），專用演算法往往比套 LP 更快；LP 真正的殺手鐧在於**快速求解全新問題或既有問題的複雜變形**（PDF p.1114）。原書用四個遞進範例展示圖論建模技巧（變數以足標 $d_v, f_{uv}$ 表示，PDF p.1111–1117）：

| 問題 | 目標函數 | 核心限制式 | 規模與建模關鍵 |
|---|---|---|---|
| **單對最短路徑**（Eqs. 29.22–29.24） | **$\max d_t$**（注意是最大化！） | $d_v \le d_u + w(u,v)\;\forall (u,v)\in E$；$d_s = 0$ | $\|V\|$ 變數、$\|E\|+1$ 限制；若誤寫 $\min$，非負權重時全設 $d_v=0$ 會作弊，必須最大化把 $d_v$ 頂到緊界 $\min\{d_u + w(u,v)\}$ |
| **最大流**（Eqs. 29.25–29.28） | $\max \sum_v f_{sv} - \sum_v f_{vs}$ | 容量 $f_{uv} \le c(u,v)$、流守恆、$f_{uv} \ge 0$ | 書中為記法簡潔寫成 $\|V\|^2$ 變數、$2\|V\|^2+\|V\|-2$ 限制；實務應改寫為 $O(V+E)$ 限制（Ex. 29.2-4） |
| **最小費用流**（Eqs. 29.29–29.30, Fig. 29.3） | $\min \sum_{(u,v)\in E} a(u,v) f_{uv}$ | 最大流限制＋強制淨流量 $= d$ | 在最大流上加一條「固定需求 $d$」與邊單位成本 $a(u,v)$ 即可建模，無須重造演算法 |
| **多商品流**（PDF p.1116–1117） | $\min 0$（空目標，只問可行性） | 各商品流守恆與需求 $d_i$；**總流共享容量** $\sum_{i=1}^k f_{iuv} \le c(u,v)$ | $k$ 種商品 $K_i=(s_i,t_i,d_i)$ 競爭同一網路容量 |

關於多商品流（Multicommodity flow），原書特別強調 LP 的不可替代性：

> **原文引用（PDF p.1117）**
> "The only known polynomial-time algorithm for this problem expresses it as a linear program and then solves it with a polynomial-time linear-programming algorithm."

**要記住的觀點**：最短路徑要「最大化 $d_t$ 受三角不等式約束」是經典反直覺建模；而多商品流證明了 LP 不只是統一視角，更是目前某些問題**唯一的多項式時間解法**。

---

## 重點 5：線性規劃對偶性（Duality）與弱對偶（29.3）

拿到一個可行解 $\bar{x}$，要如何向別人**證明它已經是最佳解**？第 24 章 Max-Flow Min-Cut 定理已經給過一次示範：找到一個容量等於流量的割，就能立刻證明該流最大（PDF p.1118–1119）。**對偶性（Duality）**把這個思想推廣到所有線性規劃：

對標準型**原問題（Primal）**（Eqs. 29.31–29.33），其**對偶問題（Dual）**（Eqs. 29.34–29.36，PDF p.1119）為：

- **Primal**：$\max \sum_{j=1}^n c_j x_j$，s.t. $\sum_{j=1}^n a_{ij} x_j \le b_i$（$i=1\dots m$），$x_j \ge 0$
- **Dual**：$\min \sum_{i=1}^m b_i y_i$，s.t. $\sum_{i=1}^m a_{ij} y_i \ge c_j$（$j=1\dots n$），$y_i \ge 0$

機械轉換規則非常對稱：`max ↔ min`、`≤ ↔ ≥`、目標係數 $c$ 與右側常數 $b$ 互換、矩陣轉置 $A \leftrightarrow A^T$，且原問題的 $m$ 條限制對應對偶的 $m$ 個變數（對偶的對偶即回到原問題，Ex. 29.3-5）。

**白話直覺（為什麼這樣定義 Dual？PDF p.1120–1121）**：給 Primal 第 $i$ 條限制式乘上一個**非負乘數 $y_i \ge 0$** 再全部相加，會得到一條新的合法不等式 $\sum_j (\sum_i a_{ij} y_i) x_j \le \sum_i b_i y_i$。只要每個 $x_j$ 的新係數都 $\ge c_j$（這恰好就是 Dual 的限制式！），因 $x_j \ge 0$，右側的 $\sum_i b_i y_i$ 就自動成了 Primal 目標值的**有效上界**。我們當然想要**最緊（最小）的上界**——這正是 Dual 要最小化的目標！

> **原文引用（PDF p.1121）**
> "Observe that we have just described the dual linear program as the problem of finding the smallest possible upper bound on the primal."

- **Lemma 29.1（弱對偶 Weak linear-programming duality）**：對任意 Primal 可行解 $\bar{x}$ 與 Dual 可行解 $\bar{y}$，恆有 $\sum_j c_j \bar{x}_j \le \sum_i b_i \bar{y}_i$。證明只需三行：用 Dual 限制放大 $c_j$ → 交換雙重求和次序 → 用 Primal 限制放大 $\sum_j a_{ij}\bar{x}_j$（PDF p.1121–1122）。
- **Corollary 29.2（最佳性憑證）**：只要找到一對可行解 $(\bar{x}, \bar{y})$ 使 $c^T \bar{x} = b^T \bar{y}$，兩者都無法再改進，必**同時為最佳解**。

**要記住的觀點**：Dual 本質上是在「用原問題限制式的非負線性組合，榨出目標值的最小上界」；弱對偶保證兩者永不交叉，一旦相等即互為最佳憑證。

---

## 重點 6：強對偶（Farkas 引理）與線性規劃基本定理（29.3）

弱對偶只保證 $c^T x^* \le b^T y^*$；**強對偶（Strong Duality）**進一步保證只要雙方都有可行有界解，兩端**必然碰頭相等**，中間絕無空隙（PDF p.1122–1125）：

> **原文引用（PDF p.1123）**
> "Given the primal linear program in (29.31)–(29.33) and its corresponding dual in (29.34)–(29.36), if both are feasible and bounded, then for optimal solutions x* and y*, we have cTx* = bTy*."

**Theorem 29.4 證明最關鍵的一步（靠 Lemma 29.3 Farkas's lemma 反證）**：
1. **Farkas 引理（二擇一）**：對矩陣 $M \in \mathbb{R}^{(m+1)\times n}$ 與向量 $g \in \mathbb{R}^{m+1}$，下面兩件事**恰有一件為真**：(1) 存在 $v$ 使 $Mv \le g$；(2) 存在 $w \ge 0$ 使 $w^T M = 0$ 且 $w^T g < 0$。
2. **構造增廣原問題**：設 Dual 最佳值為 $\mu = b^T y^*$。把條件「原目標 $\ge \mu$」改寫成 $-c^T x \le -\mu$，與 $Ax \le b$ 疊成增廣系統 $\binom{A}{-c^T}x \le \binom{b}{-\mu}$。若它有解，搭弱對偶立得 $c^T x = \mu$ 即證畢。
3. **反證矛盾**：假設它無解，由 Farkas 引理必存在 $w = (\bar{y}^T, \lambda)^T \ge 0$（$\bar{y}\in\mathbb{R}^m, \lambda\in\mathbb{R}$）滿足 $\bar{y}^T A - \lambda c^T = 0$ 且 $\bar{y}^T b - \lambda \mu < 0$：
   - **情況一（$\lambda = 0$）**：得 $\bar{y}^T A = 0$ 且 $\bar{y}^T b < 0$；取 $y' = y^* + \epsilon \bar{y}$（任意 $\epsilon > 0$）仍可行，目標值 $b^T y' = b^T y^* + \epsilon b^T \bar{y} < \mu$，矛盾！
   - **情況二（$\lambda > 0$）**：同除以 $\lambda$ 令 $y' = \bar{y}/\lambda$，得 $y'^T A = c^T$（可行）且 $y'^T b < \mu$，同樣矛盾！
   （註：原書 PDF p.1123–1124 為簡化記法，在增廣矩陣中略寫了 $x \ge 0$ 約束；若顯式納入 $-I x \le 0$，Farkas 條件二即給出 $\bar{y}^T A \ge \lambda c^T$，兩種情況同樣嚴格導出矛盾。）

最後原書以 **Theorem 29.5（線性規劃基本定理 Fundamental theorem of linear programming，PDF p.1125）**收束全章：任何標準型線性規劃必恰屬於三者之一——**(1) 具有限最佳解、(2) 不可行、(3) 無界**。（勘誤備註：PDF p.1125 定理前導句將 `infeasible or unbounded` 誤植為 `either feasible or unbounded`。）

**要記住的觀點**：強對偶靠 Farkas 引理「增廣系統無解 → 必能造出更小的可行對偶解」反證成立；它既是線性規劃理論基石，也是 Max-Flow Min-Cut 等組合對偶定理的共同母體。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 29 章 *Chapter Notes*（PDF p.1130–1131）梳理了線性規劃七十餘年的演算法演進史：

- **奠基與三大算法里程碑**：**G. Dantzig**（1947）發明 **Simplex 演算法**，催生各領域 LP 應用，其變體至今仍是最流行方法；**L. G. Khachian**（1979，承襲 Shor、Judin、Nemirovskii）提出第一個多項式時間演算法——**橢球法**，但實務上不敵 Simplex；**Karmarkar** 發表首個**內點法**，開啟另一條兼顧多項式理論與大規模實務速度的路線。
- **解開 Simplex「最壞指數、實務極快」之謎**：**Klee 與 Minty** 構造出讓 Simplex 跑 $2^n - 1$ 步的最壞反例；**K. H. Borgwardt** 等人開創機率假設下的期望多項式分析；**Spielman 與 Teng** 進一步發明「**平滑分析（smoothed analysis）**」套用於 Simplex，為其實務速度提供理論解釋。
- **網路特化**：專為網路流設計的 **network-simplex** 變體，在最短路徑、最大流與最小費用流上可達多項式時間（見 Orlin）。本章架構主要參考 Chvátal 專書。

> **原文引用（PDF p.1131）**
> "The simplex algorithm usually performs well in practice, and many researchers have tried to give theoretical justification for this empirical observation. A line of research begun by K. H. Borgwardt, and carried on by many others, shows that under certain probabilistic assumptions on the input, the simplex algorithm converges in expected polynomial time. Spielman and Teng [421] made progress in this area, introducing the “smoothed analysis of algorithms” and applying it to the simplex algorithm."

---

## 精選習題／思考題

- **Exercise 29.1-5 & 29.1-6–29.1-7**（PDF p.1109–1110）：舉出「可行域無界但最佳目標值有限」的 LP 反例；並展示如何把等式、不等式與最小化 LP 等價轉成標準型（含引入鬆弛變數 slack variable $s \ge 0$）。
- **Exercise 29.2-5 & 29.2-6**（PDF p.1117–1118）：把最大二分匹配寫成 LP；並用「所有 $s\to t$ 簡單路徑流量」改寫最大流 LP，體會同一問題可有多種建模但規模可能差到指數級。
- **Exercise 29.3-3**（PDF p.1126）：直接寫出最大流 LP 的對偶問題，並詮釋它為何正好對應**最小割（minimum-cut）**問題。
- **Problem 29-2（Complementary slackness 互補鬆弛性）**（PDF p.1127–1128）：證明一組可行解 $(\bar{x}, \bar{y})$ 為最佳的充要條件是「原變數正則對偶限制必緊、對偶變數正則原限制必緊」。
- **Problem 29-3（Integer linear programming）**（PDF p.1128–1129）：驗證弱對偶對 ILP 仍成立、強對偶卻可能失效，並證明 $IP \le P = D \le ID$（也是第 35 章 LP 鬆弛近似演算法的基礎不等式）。

---

## 我的整理：本章帶走的 4 句話

1. **會建模就拿到多項式求解器**：只要能把問題寫成多項式規模的線性目標與非嚴格線性限制，就能交由多項式時間 LP 演算法求解；但一旦加上「變數為整數」，問題立刻跳進 NP-hard。
2. **凸性讓極值鎖定在頂點**：半空間交集形成凸多胞體，線性目標的極值必含頂點；Simplex 沿外圍頂點爬坡（實務快、最壞指數），內點法穿越內部直奔頂點（最壞多項式）。
3. **圖論問題能統一納入 LP 框架**：最短路徑靠「最大化 $d_t$ 受三角不等式約束」、網路流靠容量與流守恆；多商品流更仰賴 LP 作為唯一已知的多項式時間解法。
4. **對偶性就是「尋找最小上界」與「最佳性證明」**：弱對偶保證 $c^T\bar{x} \le b^T\bar{y}$，強對偶（藉 Farkas 引理反證）保證可行有界時 $c^T x^* = b^T y^*$，讓原問題與對偶問題互為最佳憑證。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.22 Single-Source Shortest Paths](ch22-single-source-shortest-paths.md)（22.4 差分約束系統與三角不等式）+ [Ch.24 Maximum Flow](ch24-maximum-flow.md)（Max-Flow Min-Cut 定理）+ [Ch.28 Matrix Operations](ch28-matrix-operations.md)（矩陣向量運算）→ **本章 `Ch.29 Linear Programming`** → [Ch.34 NP-Completeness](ch34-np-completeness.md)（Ex. 34.5-3 整數線性規劃為 NP-hard）+ [Ch.35 Approximation Algorithms](ch35-approximation-algorithms.md)（35.4 LP 鬆弛與捨入求近似解）
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
