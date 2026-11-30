# 第 34 章：NP-Completeness（NP 完全性）

> 對應原書 PDF p.1343–1422｜**完整版**

## 這章在幹嘛

前面 33 章幾乎都是多項式時間演算法，但不是每個問題都有：停機問題根本不可解，有些問題可解但需要超多項式時間。本章研究一群**地位未知**的問題——**NP 完全（NP-complete）問題**：沒人找到多項式解，也沒人證明不存在，這就是 1971 年提出至今的 **P ≠ NP** 問題（PDF p.1343）。整章骨架：先把「問題」形式化成**判定問題與形式語言**，定義 **P**（34.1）→ 用「**驗證證書**」定義 **NP**（34.2）→ 用**多項式時間歸約**定義 NP 完全，並證明第一個 NP 完全問題 **CIRCUIT-SAT**（34.3）→ 用「從已知 NPC 問題歸約」的方法證明 **SAT、3-CNF-SAT**（34.4）→ 一路推到 **CLIQUE、VERTEX-COVER、HAM-CYCLE、TSP、SUBSET-SUM**，最後整理歸約技巧（34.5）。重點不是設計演算法，而是**證明一個問題有多難**。

---

## 重點 1：P ≠ NP——看起來只差一點，難度卻天差地遠

**可處理（tractable）** = 多項式時間可解，「簡單」；**不可處理（intractable）** = 需要超多項式時間，「困難」（PDF p.1343）。NP 完全問題最折磨人的地方，是它們表面上和 P 中的問題非常像。書中三組對照（PDF p.1344）：

| 在 P 中（多項式可解） | NP 完全 | 差在哪 |
|---|---|---|
| **最短**簡單路徑：即使有負權也 $O(VE)$（第 22 章） | **最長**簡單路徑 | 只是把 min 換成 max |
| **Euler tour**：每條**邊**恰走一次，$O(E)$ | **Hamiltonian cycle**：每個**頂點**恰走一次 | 邊換成頂點 |
| **2-CNF** 可滿足性 | **3-CNF** 可滿足性 | 每個子句 2 個文字變 3 個 |

> **原文引用（PDF p.1343）**
> "This so-called P ≠ NP question has been one of the deepest, most perplexing open research problems in theoretical computer science since it was first posed in 1971."

為什麼要學（PDF p.1346）：能證明一個問題是 NP 完全，就是它很可能不可處理的好證據；工程上應該改做**近似演算法**（第 35 章）或處理可解的特例，而不是硬找精確快解。

**要記住的觀點**：NP 完全性證明是「難度證明」，角色像第 8 章比較排序的 $\Omega(n \lg n)$ 下界，但手法完全不同。

---

## 重點 2：證明 NP 完全的三個關鍵概念

書中在開頭先點出三根支柱（PDF p.1346–1349）：

1. **判定問題 vs. 最佳化問題**：NP 完全理論只處理答案是「是／否」的**判定問題（decision problem）**。最佳化問題可加一個界轉成判定版，例如 SHORTEST-PATH → PATH（「有沒有 $u$ 到 $v$ 最多 $k$ 條邊的路徑？」）。判定版**不會更難**，所以證明判定版難，等於也證明最佳化版難。
2. **歸約（reduction）**：若能在多項式時間把 A 的任一實例 $\alpha$ 轉成 B 的實例 $\beta$，且答案相同，那麼「B 簡單 ⇒ A 簡單」。反過來用：**已知 A 難，就推出 B 也難**。
3. **第一個 NP 完全問題**：歸約需要一個起點，本章用**電路可滿足性（CIRCUIT-SAT）**。

> **原文引用（PDF p.1347）**
> "Stated in a way that has more relevance to NP-completeness, if you can provide evidence that a decision problem is hard, you also provide evidence that its related optimization problem is hard."

**要記住的觀點**：整章的推理方向都是「用已知的難，傳遞到新問題」，所以歸約的箭頭方向絕對不能弄反（見重點 13）。

---

## 重點 3：抽象問題、編碼，以及「一元編碼」陷阱（34.1）

**為什麼多項式時間 = 可處理**（PDF p.1350–1351）：(1) 實務上很少遇到 $\Theta(n^{100})$，第一個多項式演算法出現後常很快被改進；(2) 在合理計算模型間（RAM、圖靈機、處理器數多項式成長的平行機）多項式時間可互相模擬；(3) 多項式對加、乘、合成封閉。

- **抽象問題（abstract problem）**：實例集合 $I$ 與解集合 $S$ 之間的二元關係；**抽象判定問題**是 $I \to \{0,1\}$ 的函數。
- **編碼（encoding）**：把抽象物件對應到二進位字串；**具體問題（concrete problem）** 的實例就是二進位字串，大小為字串長度 $|i|$。**複雜度類別 P** = 多項式時間可解的具體判定問題集合（PDF p.1352）。

**陷阱**：同一個以整數 $k$ 為輸入、耗時 $\Theta(k)$ 的演算法，若 $k$ 用**一元（unary）** 表示是 $O(n)$ 多項式時間；用二進位表示則 $n = \lfloor \lg k \rfloor + 1$，耗時 $\Theta(2^n)$ 是指數時間（PDF p.1353）。

> **原文引用（PDF p.1353）**
> "The encoding of an abstract problem matters quite a bit to how we understand polynomial time."

**Lemma 34.1**：若兩種編碼 $e_1, e_2$ **多項式相關（polynomially related）**（可互相多項式時間轉換），則 $e_1(Q) \in P \iff e_2(Q) \in P$。證明關鍵：轉換 $O(n^c)$，輸出長度也只有 $O(n^c)$，再跑 $O(n^k)$ 演算法共 $O(n^{ck})$（PDF p.1354）。所以之後一律假設「合理、精簡」的標準編碼 $\langle \cdot \rangle$，排除一元編碼。

**要記住的觀點**：「多項式時間」是相對於**輸入長度**說的；整數用二進位，數值大小本身可能是輸入長度的指數（第 31 章、SUBSET-SUM 都會用到這點）。

---

## 重點 4：形式語言框架——「接受」與「判定」不一樣

把判定問題 $Q$ 看成語言 $L = \{x \in \Sigma^* : Q(x) = 1\}$，$\Sigma = \{0, 1\}$（PDF p.1355–1356）。例如 PATH 就是所有「$G$ 中有 $u$ 到 $v$ 最多 $k$ 邊路徑」的 $\langle G, u, v, k \rangle$ 構成的語言。

- 演算法 **接受（accept）** $x$：輸出 1；**拒絕（reject）**：輸出 0。
- **接受語言 $L$**：$L$ 中的字串都被接受即可，不在 $L$ 的可以**永遠不停**。
- **判定（decide）語言 $L$**：每個字串都要正確接受或拒絕（PDF p.1357）。

> **原文引用（PDF p.1357）**
> "Thus, to accept a language, an algorithm need only produce an answer when provided a string in L, but to decide a language, it must correctly accept or reject every string in {0, 1}*."

停機問題就是「有接受演算法、沒有判定演算法」的例子。

**Theorem 34.2**：$P = \{L : L$ 可被多項式時間演算法接受$\}$。證明用經典的**模擬論證（simulation argument）**：若 $A$ 在 $cn^k$ 步內接受，就造 $A'$ 模擬 $A$ 恰好 $cn^k$ 步，還沒接受就拒絕。這個證明是**非建構性的**——我們可能不知道 $c, k$ 實際是多少（PDF p.1358–1359）。

**要記住的觀點**：對 P 而言「接受」和「判定」等價，因為可以設時間上限強制停機；但這個等價在一般可計算性中不成立。

---

## 重點 5：多項式時間驗證與 NP、co-NP（34.2）

**Hamiltonian cycle**：經過每個頂點恰一次的簡單環。暴力列舉所有排列要 $\Omega(m!)$，不是多項式（PDF p.1361）。但若朋友直接給你一個環，**檢查**它是不是 Hamiltonian 只要 $O(n^2)$（PDF p.1362）。

- **驗證演算法（verification algorithm）** $A(x, y)$：$x$ 是輸入，$y$ 是**證書（certificate）**。$L$ 中的 $x$ 一定**存在**某個證書讓 $A$ 輸出 1；不在 $L$ 中的 $x$ 則**沒有任何**證書騙得過 $A$。
- **NP**：存在多項式時間驗證演算法 $A$ 與常數 $c$，使 $L = \{x : \exists y, |y| = O(|x|^c), A(x, y) = 1\}$（PDF p.1363）。NP 是 "nondeterministic polynomial time" 的縮寫，本書改用等價且較簡單的「驗證」觀點（PDF p.1421 註 9）。
- **$P \subseteq NP$**：P 的判定演算法直接忽略證書即可。

> **原文引用（PDF p.1363）**
> "Think of the class P as consisting of problems that can be solved quickly and the class NP as consisting of problems for which a solution can be verified quickly."

**co-NP**：補語言在 NP 中的語言集合。已知 $P \subseteq NP \cap \text{co-NP}$，但連 **NP 是否在補集下封閉（NP = co-NP?）** 都不知道；Fig. 34.3 畫出四種可能，多數學者認為最可能的是 $NP \ne \text{co-NP}$ 且 $P \ne NP \cap \text{co-NP}$（PDF p.1364）。

> **原文引用（PDF p.1364）**
> "Despite much work by many researchers, no one even knows whether the class NP is closed under complement."

**要記住的觀點**：NP 不是「非多項式」，而是「**有證書就能快速驗證**」；P 是「**不用證書就能快速解**」。

---

## 重點 6：多項式時間歸約、NP-hard 與 NP 完全的定義（34.3）

**$L_1 \le_P L_2$**：存在多項式時間可計算的**歸約函數（reduction function）** $f$，使對所有 $x$：$x \in L_1 \iff f(x) \in L_2$（PDF p.1368）。

- **Lemma 34.3**：$L_1 \le_P L_2$ 且 $L_2 \in P$ ⇒ $L_1 \in P$。（先用 $F$ 轉換、再用 $A_2$ 判定，兩段都多項式。）

> **原文引用（PDF p.1369）**
> "That is, if L1 ≤P L2, then L1 is not more than a polynomial factor harder than L2, which is why the “less than or equal to” notation for reduction is mnemonic."

**定義**（PDF p.1370）：語言 $L$ 是 **NP 完全**，若 (1) $L \in NP$，且 (2) 對每個 $L' \in NP$ 都有 $L' \le_P L$。只滿足 (2) 叫 **NP-hard**。NPC 是 NP 完全語言的集合。

![P、NP、NPC 的關係與本章的歸約樹](images/ch34-classes-and-reduction-tree.png)

**Theorem 34.4**：任何一個 NP 完全問題可多項式時間解 ⇒ $P = NP$。等價地，只要 NP 中有任何一個問題不是多項式可解，就沒有 NP 完全問題是多項式可解。證明：$L \in P \cap NPC$ 時，任何 $L' \in NP$ 都 $\le_P L$，由 Lemma 34.3 得 $L' \in P$。

> **原文引用（PDF p.1370）**
> "If any NP-complete problem is polynomial-time solvable, then P = NP."

**要記住的觀點**：NPC 是 NP 裡「最難的那一層」；P ≠ NP 的研究之所以全集中在 NPC，是因為只要攻破其中任何一個，整個 NP 就倒下。

---

## 重點 7：第一個 NP 完全問題——CIRCUIT-SAT（34.3）

**問題**：由 AND、OR、NOT 閘組成、沒有環的布林組合電路，是否存在輸入使輸出為 1？暴力試 $k$ 個輸入要 $\Omega(2^k)$（PDF p.1373–1374）。書中提到它的實際用途：若某子電路永遠輸出 0，就能直接換成常數 0。

證明分兩半（**Theorem 34.7**）：

1. **Lemma 34.5（CIRCUIT-SAT ∈ NP）**：證書是每條線的布林值；逐閘檢查輸出是否等於輸入的函數，最後看電路輸出是否為 1（PDF p.1374–1375）。
2. **Lemma 34.6（CIRCUIT-SAT 是 NP-hard）**：對任意 $L \in NP$，它有驗證演算法 $A$，在 $T(n) = O(n^k)$ 步內跑完。關鍵想法是把 $A$ 的計算看成一連串**組態（configuration）** $c_0, c_1, \dots$：每個組態包含程式、程式計數器、輸入 $x$、證書 $y$、工作記憶體；而電腦硬體本身就是一個把 $c_i$ 映到 $c_{i+1}$ 的組合電路 $M$（PDF p.1377–1378）。

> **原文引用（PDF p.1378）**
> "The reduction algorithm F constructs a single combinational circuit that computes all configurations produced by a given initial configuration. The idea is to paste together T (n) copies of the circuit M."

把除了證書 $y$ 以外的輸入都接死成已知值，只留 $A$ 的輸出位元，得到電路 $C$ 滿足 $C(y) = A(x, y)$。於是「$C$ 可滿足 ⟺ 存在證書使 $A$ 接受 ⟺ $x \in L$」。組態長度、$M$ 的大小、$T(n)$ 份 $M$ 都是 $n$ 的多項式，所以歸約是多項式時間（PDF p.1379）。書中註明正式證明超出本書範圍，這裡是非正式的證明概要（PDF p.1371）。

**要記住的觀點**：「多項式時間的驗證計算，可以被攤平成多項式大小的電路」——這一步把整個 NP 一次塞進 CIRCUIT-SAT。

---

## 重點 8：證明 NP 完全的標準流程與 SAT（34.4）

有了第一個 NPC 問題，之後就不必再「直接從所有 NP 語言歸約」。**Lemma 34.8**：若某個 $L' \in NPC$ 滿足 $L' \le_P L$，則 $L$ 是 NP-hard；再加上 $L \in NP$ 就是 NP 完全（靠 $\le_P$ 的遞移性）。於是得到標準流程（PDF p.1381–1382）：

```text
證明 L 是 NP 完全：
1. 證明 L ∈ NP（給出多項式時間可驗證的證書）
2. 證明 L 是 NP-hard：
   a. 選一個已知 NP 完全的語言 L'
   b. 描述一個演算法，把 L' 的任一實例 x 轉成 L 的實例 f(x)
   c. 證明對所有 x：x ∈ L'  ⟺  f(x) ∈ L
   d. 證明計算 f 的演算法是多項式時間
```

> **原文引用（PDF p.1382）**
> "This methodology of reducing from a single known NP-complete language is far simpler than the more complicated process of showing directly how to reduce from every language in NP."

**SAT（Theorem 34.9）**——史上**第一個**被證明 NP 完全的問題（PDF p.1382）：布林公式是否可滿足。
- **SAT ∈ NP**：證書是一組指派，代入計算即可。
- **CIRCUIT-SAT $\le_P$ SAT**：天真地把電路遞迴展開成公式，遇到扇出（fan-out）≥ 2 的共用子公式會**指數爆炸**（Exercise 34.4-1）。聰明的做法是：**每條線一個變數，每個閘寫一個「輸出 ↔ 閘函數(輸入)」的小子句**，最後全部 AND 起來再 AND 上輸出變數，例如 $x_{10} \leftrightarrow (x_7 \wedge x_8 \wedge x_9)$（PDF p.1384–1385）。

**要記住的觀點**：為中間結果「取名字」（引入新變數）是避免公式指數膨脹的標準技巧，下一個重點會再用一次。

---

## 重點 9：3-CNF-SAT——結構越受限，越好當歸約起點

**文字（literal）** = 變數或它的否定；**子句（clause）** = 文字的 OR；**CNF** = 子句的 AND；**3-CNF** = 每個子句**恰有 3 個不同文字**（PDF p.1386）。

**Theorem 34.10：SAT $\le_P$ 3-CNF-SAT**，三步轉換（PDF p.1387–1390）：
1. **剖析樹 + 新變數**：為公式建二元剖析樹，每個內部節點的輸出取名 $y_i$，改寫成「根變數 ∧ 每個節點的 ↔ 子句」。每個子句最多 3 個文字。
2. **真值表 → CNF**：對每個小子句列真值表（最多 $2^3 = 8$ 列），把結果為 0 的列寫成 DNF 得到 $\neg\phi'_i$，再用 **De Morgan 定律**取反得到 CNF。
3. **湊滿 3 個文字**：2 個文字的子句 $(l_1 \vee l_2)$ 換成 $(l_1 \vee l_2 \vee p) \wedge (l_1 \vee l_2 \vee \neg p)$；1 個文字的換成 $p, q$ 四種組合的 4 個子句。不論 $p, q$ 取什麼，效果都等於原子句。

每步最多把一個子句變成常數個子句，所以總大小仍是多項式。

> **原文引用（PDF p.1386）**
> "Instead, it is usually simpler to reduce from a restricted language of boolean formulas. Of course, the restricted language must not be polynomial-time solvable."

注意對照：**2-CNF-SAT 屬於 P**（Exercise 34.4-7，可轉成有向圖問題），所以「3」這個數字正好卡在難與易的分界上。

**要記住的觀點**：3-CNF-SAT 夠難（NPC）又夠規整（每子句恰 3 個文字），是跨領域歸約最常用的起點。

---

## 重點 10：CLIQUE 與 VERTEX-COVER——從邏輯跳到圖（34.5.1–34.5.2）

**團（clique）**：兩兩相鄰的頂點子集。CLIQUE = $\{\langle G, k \rangle : G$ 有大小 $k$ 的團$\}$。列舉所有 $k$-子集只在 $k$ 是常數時才是多項式（PDF p.1392–1393）。

**Theorem 34.11：3-CNF-SAT $\le_P$ CLIQUE**（PDF p.1393–1394）：$\phi$ 有 $k$ 個子句，每個子句的 3 個文字各放一個頂點；兩頂點**屬於不同子句**且**文字不互為否定**時才連邊。
- 可滿足 ⇒ 每個子句挑一個為真的文字，這 $k$ 個頂點兩兩相容，形成 $k$-團。
- 有 $k$-團 ⇒ 同子句的點之間沒邊，所以每個子句恰一點；把它們設為真，不會有矛盾。

![兩個跨領域歸約：3-CNF-SAT 到 CLIQUE 與 SUBSET-SUM](images/ch34-cross-domain-reductions.png)

書中兩個重要提醒（PDF p.1395–1396）：
- 我們只證明了 CLIQUE 在「頂點三個一組」這種**特殊圖**上是 NP-hard，但這就夠了——一般圖的演算法也能解特殊圖。反方向（從**特殊**的 3-CNF 實例出發）則不夠，因為那些特殊實例可能本來就簡單。
- 歸約只能用**實例**，不能用**解**（我們不知道怎麼快速判斷 $\phi$ 可不可滿足）。

> **原文引用（PDF p.1396）**
> "Moreover, the reduction uses the instance of 3-CNF-SAT, but not the solution."

**頂點覆蓋（vertex cover）**：每條邊至少一端在其中的頂點子集。**Theorem 34.12：CLIQUE $\le_P$ VERTEX-COVER**——取**補圖** $\bar{G}$，輸出 $\langle \bar{G}, |V| - k \rangle$。$V'$ 是 $G$ 的團 ⟺ $V - V'$ 是 $\bar{G}$ 的頂點覆蓋（$\bar{G}$ 的邊在 $G$ 中不存在，所以兩端不可能都在團裡）（PDF p.1397–1398）。

> **原文引用（PDF p.1398）**
> "Thus, you shouldn’t give up hope just because a problem is NP-complete."

（下一句接著說：第 35.1 節的近似演算法保證頂點覆蓋大小不超過最佳解的兩倍。）

**要記住的觀點**：歸約只需要處理來源問題的**任意實例**，目標問題的實例可以長得很特殊；而且全程不能偷看答案。

---

## 重點 11：HAM-CYCLE 與 TSP——gadget 與「大獎勵」（34.5.3–34.5.4）

**Theorem 34.13：VERTEX-COVER $\le_P$ HAM-CYCLE**（PDF p.1398–1404，證明改編自 Garey 與 Johnson）。這是本章最精巧的構造：
- **gadget（零件）**：$G$ 的每條邊 $(u, v)$ 對應一個 12 頂點、14 條邊的子圖 $\Gamma_{uv}$，只有 4 個角 $[u,v,1], [u,v,6], [v,u,1], [v,u,6]$ 能連到外面。任何 Hamiltonian cycle 穿過它**只有三種走法**：從 $u$ 側進出一次走完 12 點、從 $v$ 側一次走完、或兩側各走一次 6 點。
- 每個頂點 $u$ 的所有 gadget 串成一條路；再加 $k$ 個**選擇點（selector vertices）** $s_1, \dots, s_k$ 連到每條路的頭尾。
- 直覺：環會經過 $k$ 個選擇點，等於「選出 $k$ 個頂點」；每個 gadget 都要被走完，等於「每條邊至少一端被選中」——正好是大小 $k$ 的頂點覆蓋。

**Theorem 34.14：HAM-CYCLE $\le_P$ TSP**（PDF p.1404–1406）：**旅行推銷員問題（traveling-salesperson problem）** 判定版問完全圖上有沒有總成本 $\le k$ 的巡迴。歸約極簡單：在完全圖上，原本 $G$ 有的邊成本 0，沒有的邊成本 1，問有沒有成本 $\le 0$ 的巡迴。成本為 0 的巡迴只能用原圖的邊，所以就是 Hamiltonian cycle。

**要記住的觀點**：gadget 用「局部結構只允許少數幾種走法」來強迫全域性質；邊權 0／1 則是「用大獎勵（或大懲罰）強迫只用某些邊」。

---

## 重點 12：SUBSET-SUM——把子句變成數字的位數（34.5.5）

**問題**：正整數集合 $S$ 與目標 $t$，是否有子集合剛好加到 $t$？**輸入整數以二進位編碼**——這點很重要（見重點 3）（PDF p.1406）。

**Theorem 34.15：3-CNF-SAT $\le_P$ SUBSET-SUM**（PDF p.1407–1411）：$n$ 個變數、$k$ 個子句，造 $2n + 2k$ 個 $n + k$ 位的**十進位**數：
- 每個變數 $x_i$ 造 $v_i$ 與 $v'_i$：在 $x_i$ 那一位放 1；若 $x_i$（或 $\neg x_i$）出現在子句 $C_j$，就在 $v_i$（或 $v'_i$）的 $C_j$ 位放 1。
- 每個子句 $C_j$ 造兩個 **slack** 數 $s_j = 1$、$s'_j = 2$（只在 $C_j$ 位）。
- 目標 $t$：變數位全是 1，子句位全是 4。
- **為什麼成立**：變數位要剛好 1 ⇒ 每個 $x_i$ 恰選 $v_i$ 或 $v'_i$ 之一（就是真假指派）；子句位要湊到 4，但 slack 最多只能補 3 ⇒ 每個子句至少要有一個為真的文字。每一位最多加到 6，十進位不會進位，所以各位互不干擾（任何 $b \ge 7$ 的進位制都行，PDF p.1422 註 12）。

**要記住的觀點**：用「不會進位的位數」把多個獨立限制塞進一個加法；slack 數就是一種簡單的 gadget。

---

## 重點 13：歸約策略與常見陷阱（34.5.6）

書中把整章的經驗濃縮成一份清單（PDF p.1411–1414）：

| 策略 | 說明 | 本章例子 |
|---|---|---|
| **別把方向弄反** | 要證 Y 是 NPC，應從已知 NPC 的 X **歸約到** Y（X ≤P Y），不是反過來 | — |
| **NP-hard ≠ NPC** | 歸約只證明 NP-hard，還要另外證明 Y ∈ NP | 每個定理都先證 ∈ NP |
| **由一般到特殊** | 必須處理 X 的任意輸入，但可以只產生 Y 的特殊輸入 | SUBSET-SUM 只產生 $2n+2k$ 個特殊數 |
| **利用來源問題的結構** | 3-CNF-SAT 比 SAT 好用；HAM-CYCLE 比 TSP 好用（0/1 權重的完全圖） | — |
| **找特例** | X 是 Y 的特例且 X 難 ⇒ Y 也難 | 集合分割是 0-1 背包判定版的特例 |
| **選對起點** | 同領域就近歸約；跨領域常從 3-CNF-SAT 出發；圖中選子集用 VERTEX-COVER，在意順序用 HAM-CYCLE/HAM-PATH | CLIQUE→VC→HAM→TSP |
| **大獎勵／大懲罰** | 給想要的結構極低成本，或給不要的結構無限成本 | HAM-CYCLE → TSP |
| **設計 gadget** | 用局部元件強制某些性質 | Fig. 34.16 的 12 點零件、slack 數 |

> **原文引用（PDF p.1411）**
> "Make sure that you don’t get the reduction backward. That is, in trying to show that problem Y is NP-complete, you might take a known NP-complete problem X and give a polynomial-time reduction from Y to X. That is the wrong direction."

> **原文引用（PDF p.1414）**
> "More generally, a gadget is a component that enforces certain properties."

**要記住的觀點**：寫歸約前先問三件事——方向對嗎？有證明 ∈ NP 嗎？我處理的是來源問題的**任意**實例嗎？

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 34 章 *Chapter Notes*（PDF p.1420–1421）：

1. **經典參考**：Garey 與 Johnson 的書是 NP 完全性的權威指南，收錄 1979 年已知的大量 NPC 問題；Theorem 34.13 的證明與 34.5 開頭的問題領域清單都取自該書。Johnson 在 1981–1992 年於 *Journal of Algorithms* 連載 23 篇專欄；Fortnow 的書談 NP 完全性的歷史與社會影響。
2. **起源**：**P** 由 Cobham（1964）與 Edmonds（1965）各自提出，Edmonds 同時提出 **NP** 並猜想 P ≠ NP。**Cook（1971）** 提出 NP 完全的概念，並證明 SAT 與 3-CNF-SAT 是 NP 完全；**Levin** 獨立發現此概念（以鋪磚問題為例）。**Karp（1972）** 引入歸約方法，證明了 CLIQUE、VERTEX-COVER、HAM-CYCLE 等問題 NP 完全；此後已有數千個問題被證明是 NP 完全。
3. **近似的難度**：用「可機率檢查證明（probabilistically checkable proofs, PCP）」重新定義 NP 的研究顯示，對 CLIQUE、VERTEX-COVER、滿足三角不等式的 TSP 等問題，**連求好的近似解都是 NP-hard**。

> **原文引用（PDF p.1420）**
> "The notion of NP-completeness was proposed in 1971 by Cook [100], who gave the first NP-completeness proofs for formula satisfiability and 3-CNF satisfiability."

> **原文引用（PDF p.1420）**
> "Karp [248] introduced the methodology of reductions in 1972 and demonstrated the rich variety of NP-complete problems."

---

## 精選習題／思考題

- **Exercise 34.2-2 & 34.2-10**（PDF p.1365–1366）：證明頂點數為奇數的二分圖沒有 Hamiltonian cycle；以及證明「若 NP ≠ co-NP，則 P ≠ NP」。
- **Exercise 34.4-6**（PDF p.1391）：若有人給你判定 SAT 的多項式演算法，如何用它在多項式時間**找出**滿足指派？（判定版與搜尋版的關係。）
- **Exercise 34.4-7**（PDF p.1391）：證明 2-CNF-SAT ∈ P（提示：$x \vee y$ 等價於 $\neg x \to y$，轉成有向圖問題）——對照 3-CNF-SAT 是 NPC。
- **Exercise 34.5-5 & 34.5-6**（PDF p.1415）：證明集合分割問題（set-partition）與 Hamiltonian path 問題是 NP 完全。
- **Problem 34-1 & 34-3**（PDF p.1415–1419）：獨立集（independent set）的 NP 完全性（由 CLIQUE 歸約）及用判定黑盒找最大獨立集；圖著色（graph coloring）中 2-著色可多項式解、3-著色為 NP 完全。

---

## 我的整理：本章帶走的 5 句話

1. **P 是「快速解得出」，NP 是「有證書就能快速驗證」**：$P \subseteq NP$ 已知，P ≠ NP 至今未解；NPC 是 NP 裡最難的一層，攻破任何一個就等於 P = NP。
2. **歸約是傳遞難度的管線**：$A \le_P B$ 讀作「A 不比 B 難」；要證新問題難，就把已知 NPC 問題歸約**到**它，方向絕不能反。
3. **CIRCUIT-SAT 是整棵樹的根**：多項式時間的驗證計算可攤平成多項式大小的電路，一口氣把所有 NP 問題歸約過來；之後 SAT → 3-CNF-SAT → 圖與數字問題都只要從一個已知 NPC 出發。
4. **歸約的工具箱很固定**：取新變數避免膨脹、補圖、gadget 局部強制、0/1 或無限權重做獎懲、不進位的位數編碼；而且只能用實例，不能偷看解。
5. **證明 NPC 不是終點而是轉向**：知道問題很難後，改做近似演算法、特例或小 $n$ 的指數解；但 PCP 結果也提醒，有些問題連近似都難。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.3 Characterizing Running Times](ch03-characterizing-running-times.md)（多項式與漸近記號）+ [Ch.8 Sorting in Linear Time](ch08-sorting-in-linear-time.md)（下界證明的「難度」思維）+ [Ch.20 Elementary Graph Algorithms](ch20-elementary-graph-algorithms.md)（Euler tour、圖的基本概念）+ [Ch.22 Single-Source Shortest Paths](ch22-single-source-shortest-paths.md)（最短 vs. 最長路徑）+ [Ch.31 Number-Theoretic Algorithms](ch31-number-theoretic-algorithms.md)（位元長度的輸入規模）→ **本章 `Ch.34 NP-Completeness`** → [Ch.35 Approximation Algorithms](ch35-approximation-algorithms.md)（NPC 問題的近似解：頂點覆蓋、TSP、集合覆蓋、子集合和）；k-means 的 NP-hard 見 [Ch.33](ch33-machine-learning-algorithms.md)
- **另一本書對應**：Thareja 無對應章節（《Data Structures Using C》不涵蓋計算複雜度理論）
- **本專案實作對應**：[34-np/README.md](../../34-np/README.md)（依計劃只寫筆記、沒有主程式：整理 P／NP／NP-hard／NPC 名詞與常見 NPC 問題，並附 LeetCode C 解法示範 $n$ 很小時如何用回溯、位元 DP 等方式處理 NP-hard 問題）
