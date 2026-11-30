# 第 16 章：Amortized Analysis（攤還分析）

> 對應原書 PDF p.593–628｜**完整版**

## 這章在幹嘛

有些資料結構的操作，**單獨看最壞情況非常昂貴**（例如一次清空整個堆疊、陣列滿了重新配置並搬移全部元素），但這種昂貴操作在整個操作序列中**不可能每次都發生**；若直接用「單次最壞 × 操作次數 $n$」估算，得到的界線雖然正確卻嚴重過鬆。**攤還分析（Amortized Analysis）**將一整段操作序列的總成本平均分攤到每次操作上，給出**不依賴機率、在最壞情況下依然成立**的緊緻平均效能保證。

整章的結構極具系統性，分成兩大階段：

1. **三大分析工具（16.1–16.3）**：依序介紹**聚合分析（Aggregate Analysis）**、**記帳法（Accounting Method）**與**勢能法（Potential Method）**，並用「支援 `MULTIPOP` 的堆疊」與「$k$-bit 二進位計數器」這兩個貫穿範例反覆對照演練。
2. **以分析反推結構設計（16.4）**：用三種方法分析**動態表（Dynamic Table）**的擴張，更進一步用勢能法揭露「半滿就減半」為何退化成 $\Theta(n^2)$，從而設計出「滿格倍增、低於 $1/4$ 滿才減半」的常數攤還時間方案。

---

## 重點 1：什麼是攤還分析？與平均情況分析的本質差異

CLRS 第 4 版用「Buff's Gym 健身房會費」開場（PDF p.593）：月費 $\$60$，每次進場另付 $\$3$；若 11 月連續 30 天每天報到，共付 $\$60 + \$90 = \$150$，相當於把月費攤提成每天 $\$2$、平均每天 $\$5$（註：PDF p.593 原文算式誤植為 `3 × $30 = $90`，應為 `30 × $3 = $90`）。

演算法時間分析也能做同樣的事——對一連串操作求平均成本。最容易混淆的是把它跟第 5 章的**平均情況分析（average-case analysis）**混為一談，CLRS 一開始就劃清界線：

> **原文引用（PDF p.593）**
> "Amortized analysis differs from average-case analysis in that probability is not involved. An amortized analysis guarantees the average performance of each operation in the worst case."

另一個工程師常見誤解，是把分析用的「點數（credit）」或「費用」當成要寫進 `struct` 的欄位：

> **原文引用（PDF p.594）**
> "While reading this chapter, bear in mind that the charges assigned during an amortized analysis are for analysis purposes only. They need not—and should not—appear in the code. If, for example, you assign a credit to an object x when using the accounting method, you have no need to assign an appropriate amount to some attribute, such as x.credit, in the code."

本章三大方法核心差異總覽（PDF p.593–594）：

| 方法（Method） | 核心做法 | 不同操作能否有不同攤還成本？ | 預付工作存放處 |
|---|---|---|---|
| **聚合分析（Aggregate）**（16.1） | 直接求 $n$ 次操作總成本上界 $T(n)$，再除 $n$ | 否（全體統一為 $T(n)/n$） | 不區分預付概念 |
| **記帳法（Accounting）**（16.2） | 預先指派各操作攤還成本 $\hat{c}_i$，多收存起來補貼後續 | 是 | 貼在資料結構內的**特定物件**上（credit） |
| **勢能法（Potential）**（16.3） | 定義結構狀態函數 $\Phi(D_i)$，令 $\hat{c}_i = c_i + \Delta\Phi_i$ | 是 | 歸屬**整個資料結構**（potential energy） |

**要記住的觀點**：攤還分析**完全沒有機率**，保證的是「任何最壞操作序列」的平均單次成本；而且所有 credit／勢能都只存在於紙面證明，絕不寫進程式碼。

---

## 重點 2：聚合分析（16.1）——含 `MULTIPOP` 的 Stack

在標準堆疊的 $O(1)$ 操作 `PUSH(S, x)`、`POP(S)`（各計成本 1）之外，新增 `MULTIPOP(S, k)`，一次彈出頂端最多 $k$ 個元素（若堆疊元素數 $s < k$ 則清空，PDF p.595–596）：

```text
MULTIPOP(S, k)
1  while not STACK-EMPTY(S) and k > 0
2      POP(S)
3      k = k - 1
```

對含 $s$ 個元素的堆疊，`MULTIPOP(S, k)` 實際執行 $\min\{s, k\}$ 次 `POP`，成本即 $\min\{s, k\}$。若從空堆疊開始執行 $n$ 次 `PUSH`、`POP`、`MULTIPOP`：

- **粗估法（正確但太鬆）**：堆疊大小不超過 $n$，單次 `MULTIPOP` 最壞 $O(n)$，因此 $n$ 次操作最壞 $O(n^2)$。
- **聚合分析關鍵一步**：看整個序列的總量守恆——**一個元素必須先被 `PUSH` 進堆疊，才可能被彈出（不論經由 `POP` 還是 `MULTIPOP`）**，且最多只會被彈出一次。

> **原文引用（PDF p.596）**
> "An object cannot be popped from the stack unless it was first pushed. Therefore, the number of times that POP can be called on a nonempty stack, including calls within MULTIPOP, is at most the number of PUSH operations, which is at most n. For any value of n, any sequence of n PUSH, POP, and MULTIPOP operations takes a total of O(n) time."

總成本 $T(n) = O(n)$，除以操作次數 $n$ 得每次操作攤還成本 $T(n)/n = O(1)$。在聚合分析下，`PUSH`、`POP`、`MULTIPOP` 三者分到相同的攤還成本 $O(1)$。

**要記住的觀點**：聚合分析靠的是「跨操作的總量守恆約束」——你不可能彈出比推入更多的元素，所以昂貴的 `MULTIPOP` 無法連發。

---

## 重點 3：聚合分析（16.1）——$k$-bit 二進位計數器（Binary Counter）

用位元陣列 `A[0 : k - 1]` 表示 $k$ 位元二進位整數 $x = \sum_{i=0}^{k-1} A[i] \cdot 2^i$（`A[0]` 為最低位），初值全為 0。每次呼叫 `INCREMENT(A, k)` 做加 1（模 $2^k$），實際執行時間與**翻轉的位元數**成正比（PDF p.597）：

```text
INCREMENT(A, k)
1  i = 0
2  while i < k and A[i] == 1
3      A[i] = 0
4      i = i + 1
5  if i < k
6      A[i] = 1
```

- **粗估法**：最壞情況全部 $k$ 位皆為 1，單次 `INCREMENT` 花 $\Theta(k)$，故 $n$ 次操作粗估 $O(nk)$。
- **聚合分析關鍵一步**：改從**每個位元位置 $i$ 在整個序列中翻轉幾次**切入（類似橫看改直看，PDF p.598–599）：
  - `A[0]` 每次呼叫都翻轉 → 共 $n$ 次
  - `A[1]` 每 2 次翻轉一次 → 共 $\lfloor n/2 \rfloor$ 次
  - `A[2]` 每 4 次翻轉一次 → 共 $\lfloor n/4 \rfloor$ 次
  - 一般地，對 $i = 0, 1, \dots, k-1$，`A[i]` 僅翻轉 $\lfloor n / 2^i \rfloor$ 次（$i \ge k$ 的位元不存在，不翻轉）。

> **原文引用（PDF p.598）**
> "Although a single call of INCREMENT might flip all k bits, not all bits flip upon each call. (Note the similarity to MULTIPOP, where a single call might pop many objects, but not every call pops many objects.) As Figure 16.2 shows, A[0] does flip each time INCREMENT is called."

將全部位元的翻轉次數加總，套用無窮幾何級數（原書 Eq. A.7，p.1142）：

$$\sum_{i=0}^{k-1} \left\lfloor \frac{n}{2^i} \right\rfloor < n \sum_{i=0}^{\infty} \frac{1}{2^i} = 2n$$

因此從 0 開始連續 $n$ 次 `INCREMENT`，總翻轉數嚴格小於 $2n$，最壞總時間 $O(n)$，單次攤還成本 $O(n)/n = O(1)$。

**要記住的觀點**：高位元雖然偶爾會造成一長串進位連鎖翻轉，但它們的觸發頻率呈指數衰減（$1/2^i$），幾何級數把總成本鎖死在 $2n$ 以內。

---

## 重點 4：記帳法（16.2）——預付點數（Credit）與絕不賒帳原則

**記帳法（Accounting Method）**允許不同操作擁有**不同的攤還成本 $\hat{c}_i$**（甚至漸近階數都可不同）。當 $\hat{c}_i > c_i$，把多收的差額以 **credit（點數）**形式存放在資料結構中的**特定物件**上；日後遇到 $\hat{c}_i < c_i$ 的昂貴操作，就拿存好的點數補貼實際成本（PDF p.599–600）。

要讓總攤還成本成為總實際成本的有效上界，必須對**任何長度 $n$ 的操作序列**滿足不等式（Eq. 16.1）：

$$\sum_{i=1}^{n} \hat{c}_i \ge \sum_{i=1}^{n} c_i$$

換句話說，資料結構內儲存的總點數 $\sum_{i=1}^{n} \hat{c}_i - \sum_{i=1}^{n} c_i$ **在任何時刻都必須是非負的**（只能先儲值、絕不可賒帳）：

> **原文引用（PDF p.600）**
> "By inequality (16.1), the total credit associated with the data structure must be nonnegative at all times. If you ever allowed the total credit to become negative (the result of undercharging early operations with the promise of repaying the account later on), then the total amortized costs incurred at that time would be below the total actual costs incurred. In that case, for the sequence of operations up to that time, the total amortized cost would not be an upper bound on the total actual cost."

用「$\$1$ 代表 1 單位實際成本」重做前兩題：

1. **Stack（餐盤類比，PDF p.600–601）**：
   - 指派攤還成本：`PUSH` $= 2$，`POP` $= 0$，`MULTIPOP` $= 0$。
   - 每次 `PUSH` 放一個盤子時付 $\$2$：$\$1$ 付本次推入，剩餘 $\$1$ 直接貼在該盤子上預付未來的彈出。
   - 之後不管是 `POP` 或 `MULTIPOP` 彈出 $k$ 個盤子，全靠盤子身上那 $\$1$ 結帳，操作本身免費。因為盤子數 $\ge 0$，總點數恆 $\ge 0$，故 $n$ 次操作總實際成本 $\le O(n)$。
2. **Binary Counter（PDF p.601–602）**：
   - 規則：把位元從 `0` 設成 `1` 收 $\$2$（$\$1$ 實付，$\$1$ 貼在該 1-bit 上預付未來歸零）；把 `1` 重設成 `0` 收 $\$0$（花掉該位元上的 $\$1$）。
   - 觀察 `INCREMENT` 偽代碼：`while` 迴圈裡的所有 `1 -> 0` 都靠位元上的點數免費付清，第 6 行**至多只把 1 個 bit 從 `0` 設成 `1`**，因此每次 `INCREMENT` 攤還成本至多 $\$2$；且 1-bit 個數永不為負，故 $n$ 次操作總時間 $O(n)$。

> **原文引用（PDF p.602）**
> "At any point in time, every 1-bit in the counter has $1 of credit on it, and thus resetting a bit to 0 can be viewed as costing nothing, and the $1 on the bit prepays for the reset."

**要記住的觀點**：記帳法的精髓是「誰製造未來清理工作，誰就當場多付一倍」——推盤子順便付彈盤費、寫 1 順便付清零費，且隨時確保總點數 $\ge 0$。

---

## 重點 5：勢能法（16.3）——從個別物件點數昇華為整體結構「勢能」

當資料結構變複雜（例如動態表、費氏堆積、互斥集森林），點數該貼在哪個物件上往往變得難以追蹤。**勢能法（Potential Method）**把預付工作抽象成物理學的「勢能（potential energy）」，直接定義在**整個資料結構狀態**上（PDF p.603）：

> **原文引用（PDF p.603）**
> "Instead of representing prepaid work as credit stored with specific objects in the data structure, the potential method of amortized analysis represents the prepaid work as “potential energy,” or just “potential,” which can be released to pay for future operations. The potential applies to the data structure as a whole rather than to specific objects within the data structure."

設初始資料結構為 $D_0$，第 $i$ 次操作（實際成本 $c_i$）將 $D_{i-1}$ 轉變為 $D_i$。定義**勢能函數（potential function）** $\Phi: D_i \mapsto \mathbb{R}$，則第 $i$ 次操作的攤還成本定義為（Eq. 16.2）：

$$\hat{c}_i = c_i + \Phi(D_i) - \Phi(D_{i-1}) = c_i + \Delta\Phi_i$$

將 $i = 1 \dots n$ 加總，中間項像望遠鏡般兩兩相消（telescoping sum，原書 Eq. A.12），得到總攤還成本（Eq. 16.3）：

$$\sum_{i=1}^{n} \hat{c}_i = \sum_{i=1}^{n} c_i + \Phi(D_n) - \Phi(D_0)$$

**證明上界的黃金條件**（PDF p.603–604）：只要保證對所有 $i$ 皆有 $\Phi(D_i) \ge \Phi(D_0)$，就有 $\sum \hat{c}_i \ge \sum c_i$。實務上最簡便的做法是令 $\Phi(D_0) = 0$，並證明對所有 $i$ 都有 $\Phi(D_i) \ge 0$。

> **原文引用（PDF p.604）**
> "Intuitively, if the potential difference Φ(Di) − Φ(Di−1) of the ith operation is positive, then the amortized cost ĉi represents an overcharge to the ith operation, and the potential of the data structure increases. If the potential difference is negative, then the amortized cost represents an undercharge to the ith operation, and the decrease in the potential pays for the actual cost of the operation."

![CLRS 第 16 章：攤還分析三大方法比較](images/ch16-three-methods-comparison.png)

**要記住的觀點**：勢能法的公式 $\hat{c}_i = c_i + \Delta\Phi_i$ 看似抽象，直覺極簡單——**便宜操作讓 $\Phi$ 升高（蓄能），昂貴操作讓 $\Phi$ 驟降（釋能），兩者相抵後 $\hat{c}_i$ 保持為常數**。

---

## 重點 6：勢能法實戰——Stack 與「非零起始」的 Binary Counter

把勢能法套回兩個經典範例，能清楚看見「關鍵抵消項」與勢能法處理**非零初值**的獨特威力（PDF p.604–607）：

1. **Stack（PDF p.604–605）**：定義 $\Phi(D_i) =$ 堆疊中的物件數 $s$。顯然 $\Phi(D_0) = 0$ 且 $\Phi(D_i) \ge 0$。
   - `PUSH`：$\Delta\Phi_i = (s+1) - s = 1 \implies \hat{c}_i = 1 + 1 = 2$。
   - `MULTIPOP(S, k)`（彈出 $k' = \min\{s, k\}$ 個）：$c_i = k'$，$\Delta\Phi_i = -k' \implies \hat{c}_i = k' + (-k') = 0$。
   - `POP`：同理 $\hat{c}_i = 0$。三種操作皆 $O(1)$，總成本 $O(n)$。
2. **Binary Counter（PDF p.605–607）**：定義 $\Phi(D_i) = b_i$（第 $i$ 次 `INCREMENT` 後計數器內 `1`-bit 的個數）。
   - 假設第 $i$ 次 `INCREMENT` 在 `while` 迴圈內將 $t_i$ 個 `1` 重設為 `0`，且至多將 1 個 `0` 設為 `1`：
     - 實際成本：$c_i \le t_i + 1$。
     - 勢能變化：若 $b_i = 0$ 則代表溢位清空全部 $k$ 位（$b_{i-1} = t_i = k$）；若 $b_i > 0$ 則 $b_i = b_{i-1} - t_i + 1$。兩種情形恆滿足 $b_i \le b_{i-1} - t_i + 1$，因此 $\Delta\Phi_i \le 1 - t_i$。
     - **關鍵抵消**：$\hat{c}_i = c_i + \Delta\Phi_i \le (t_i + 1) + (1 - t_i) = 2$（討厭的變數 $t_i$ 完美消掉！）。
   - **非零初值推廣（勢能法獨有亮點）**：若計數器一開始不是 0，而是已經有 $b_0$ 個 `1`-bit（$0 \le b_0, b_n \le k$），直接把 Eq. (16.3) 移項：
     $$\sum_{i=1}^{n} c_i = \sum_{i=1}^{n} \hat{c}_i - \Phi(D_n) + \Phi(D_0) \le 2n - b_n + b_0 \le 2n + k$$

> **原文引用（PDF p.607）**
> "In particular, b0 ≤ k means that as long as k = O(n), the total actual cost is O(n). In other words, if at least n = Ω(k) INCREMENT operations occur, the total actual cost is O(n), no matter what initial value the counter contains."

**要記住的觀點**：設計勢能函數時，目標是讓昂貴操作造成的負勢能變化 $\Delta\Phi_i$ 剛好抵消實際成本裡會爆衝的項（如 $k'$ 或 $t_i$）；且勢能移項能無痛處理「初始狀態非空」的情境。

---

## 重點 7：動態表問題與 `TABLE-INSERT` 的聚合／記帳分析（16.4.1）

當應用程式事先不知道資料量，表必須存在連續陣列中並在滿格時重新配置、搬移全部元素再釋放舊空間，這就是**動態表（Dynamic Table）**問題（C++ `std::vector`、動態雜湊表背後的核心模型，PDF p.608–612）。

CLRS 沿用第 11 章的**負載因子（load factor）**定義：對非空表 $T$，$\alpha(T) = T.\text{num} / T.\text{size}$；空表（$T.\text{size} = 0$）定義 $\alpha(T) = 1$。

> **原文引用（PDF p.609）**
> "The load factor α(T) of a nonempty table T is defined as the number of items stored in the table divided by the size (number of slots) of the table. An empty table (one with no slots) has size 0, and its load factor is defined to be 1. If the load factor of a dynamic table is bounded below by a constant, the unused space in the table is never more than a constant fraction of the total amount of space."

滿格時的經典策略是**容量倍增（doubling）**，保證只做插入時 $\alpha(T) \ge 1/2$（浪費空間絕不超過一半）。每個基本插入（elementary insertion，含搬移複製）計成本 1：

```text
TABLE-INSERT(T, x)
 1  if T.size == 0
 2      allocate T.table with 1 slot
 3      T.size = 1
 4  if T.num == T.size
 5      allocate new-table with 2 * T.size slots
 6      insert all items in T.table into new-table
 7      free T.table
 8      T.table = new-table
 9      T.size = 2 * T.size
10  insert x into T.table
11  T.num = T.num + 1
```

對空表執行 $n$ 次 `TABLE-INSERT`，只有當 $i - 1$ 是 2 的精確冪次時才會觸發擴張（$c_i = i$），其餘皆 $c_i = 1$：

- **聚合分析（PDF p.611）**：將每次都有的 1 單位插入與擴張搬移分開加總：
  $$\sum_{i=1}^{n} c_i \le n + \sum_{j=0}^{\lfloor \lg(n-1) \rfloor} 2^j < n + 2n = 3n \implies \text{單次攤還成本} \le 3$$
- **記帳法直覺（Fig. 16.3，PDF p.612）**：為何剛好是 **3**？假設剛擴張完表大小為 $m$，裡面有 $m/2$ 個舊元素且身上點數歸零。之後每插入 1 個新元素收 $\$3$：
  1. $\$1$ 支付自己立刻插入；
  2. $\$1$ 存自己身上，預付下次擴張時搬移自己；
  3. $\$1$ 貼到剛擴張完就已在表裡的某一個「身無分文的舊元素」身上，幫它預付下次搬移！
  等到再插入 $m/2$ 個元素把表塞滿時，表內全部 $m$ 個元素（$m/2$ 舊 + $m/2$ 新）剛好人手 $\$1$，完美支付下次倍增的搬移費。

> **原文引用（PDF p.612）**
> "You can think of each item paying for three elementary insertions: inserting itself into the current table, moving itself the next time that the table expands, and moving some other item that was already in the table the next time that the table expands."

**要記住的觀點**：滿格倍增的攤還常數「3」不是巧合——每筆新插入付 1 塊插自己、幫自己存 1 塊搬家費、再幫表裡一個舊夥伴存 1 塊搬家費。

---

## 重點 8：動態表擴張的勢能法設計（Eq. 16.4）

如何系統化「反推出」動態表擴張的勢能函數 $\Phi(T)$？CLRS 示範了非常實用的**逆向工程設計法**（PDF p.613–615）：

1. 剛擴張完（$T.\text{num} = T.\text{size}/2$）時，點數已花光，故令 $\Phi(T) = 0$。
2. 再經過 $T.\text{size}/2$ 次插入後表會全滿（$T.\text{num} = T.\text{size}$），下一次插入需搬移 $T.\text{size}$ 個元素，故 $\Phi(T)$ 必須在這 $T.\text{size}/2$ 次插入內從 $0$ 爬升到 $T.\text{size}$。
3. 因此每次插入應讓勢能增加 $\frac{T.\text{size}}{T.\text{size}/2} = 2$，自然寫出（Eq. 16.4）：

$$\Phi(T) = 2(T.\text{num} - T.\text{size}/2) = 2 \cdot T.\text{num} - T.\text{size}$$

> **原文引用（PDF p.613）**
> "Once the table fills, that is, when T.num = T.size, the potential Φ(T) equals T.size. The initial value of the potential is 0, and since the table is always at least half full, T.num ≥ T.size/2, which implies that Φ(T) is always nonnegative."

驗證兩種情況（PDF p.614）：
- **未觸發擴張**：$c_i = 1$，$\Delta\Phi_i = 2 \implies \hat{c}_i = 1 + 2 = 3$。
- **觸發擴張**：擴張前 $\text{size}_{i-1} = \text{num}_{i-1} = i - 1$，故 $\Phi_{i-1} = i - 1$；擴張搬移後勢能歸零，再插入第 $i$ 筆使 $\Phi_i = 2$，所以 $\Delta\Phi_i = 2 - (i - 1) = 3 - i$。加上實際成本 $c_i = i$，得 $\hat{c}_i = i + (3 - i) = 3$。

**要記住的觀點**：勢能函數不是猜出來的，而是由「歸零點（$\alpha=1/2$）→ 目標蓄能量（搬移費）÷ 緩衝操作數」直接解出斜率！

---

## 重點 9：動態表收縮陷阱——為何「半滿減半」退化成 $\Theta(n^2)$？

若同時支援 `TABLE-DELETE`，為了不浪費記憶體，表太稀疏時需要**收縮（contraction）**。設計必須同時守住兩個性質（PDF p.615–616）：
1. 負載因子 $\alpha(T)$ 有正常數下界（且 $\le 1$），浪費空間不超過固定比例；
2. 每次插入與刪除的攤還成本皆受常數上界限制 $O(1)$。

**直覺陷阱**：既然滿格（$\alpha = 1$）倍增，那低於半滿（$\alpha < 1/2$）就減半行不行？**不行！** CLRS 構造了一個致命反例（PDF p.616）：
- 先插入 $n/2$ 筆填滿大小為 $n/2$ 的表（總花 $\Theta(n)$）。
- 接著反覆執行：`insert, delete, delete, insert, insert, delete, delete, ...`
  - 第 1 次 `insert` 觸發倍增至 $n$；接著 2 次 `delete` 使元素數掉到 $n/2 - 1 < n/2$，立刻觸發減半回 $n/2$；再 2 次 `insert` 又觸發倍增……
  - 每隔 2 次操作就搬移 $\Theta(n)$ 個元素，共觸發 $\Theta(n)$ 次，總時間暴增至 **$\Theta(n^2)$**，單次攤還退化為 **$\Theta(n)$**！

> **原文引用（PDF p.616）**
> "The problem with this strategy is that after the table expands, not enough deletions occur to pay for a contraction. Likewise, after the table contracts, not enough insertions take place to pay for an expansion."

**解法（拉開擴張與收縮門檻，製造緩衝帶）**：

> **原文引用（PDF p.616）**
> "Specifically, continue to double the table size upon inserting an item into a full table, but halve the table size when deleting an item causes the table to become less than 1/4 full, rather than 1/2 full as before."

改用「$\alpha = 1$ 倍增、$\alpha < 1/4$ 減半」後，不僅負載因子恆保下界 $\alpha \ge 1/4$（空間利用率有保障），更重要的是：**無論剛擴張完還是剛收縮完，$\alpha$ 都回到正中央 $1/2$**，離下次擴張或下次收縮都至少隔著 $\Theta(T.\text{size})$ 次操作，徹底消滅邊界震盪（thrashing）。

**要記住的觀點**：這正是「用攤還分析指導資料結構設計」的經典示範——擴張門檻與收縮門檻之間必須留出緩衝區（hysteresis），讓剛做完昂貴搬移的結構有足夠操作重新蓄能。

---

## 重點 10：擴張＋收縮的分段勢能法（Eq. 16.5）與全情境分類驗證

同樣用逆向工程設計同時支援插入與刪除的分段勢能函數（PDF p.617–618）：

- **中心歸零點**：$\alpha(T) = 1/2$ 時 $\Phi(T) = 0$（剛擴張或剛收縮完）。
- **右半邊（$\alpha \ge 1/2$）**：維持 $\Phi(T) = 2(T.\text{num} - T.\text{size}/2)$，往右走到 $\alpha = 1$ 時蓄能至 $T.\text{size}$ 付擴張搬移。
- **左半邊（$1/4 \le \alpha < 1/2$）**：從 $\alpha = 1/2$ 往左走到觸發收縮（$T.\text{num} = T.\text{size}/4$）共需 $T.\text{size}/4$ 次刪除，而收縮時需搬移 $T.\text{size}/4$ 個元素；因此每次刪除只需讓勢能增加 $\frac{T.\text{size}/4}{T.\text{size}/4} = 1$！

合併兩段得不對稱 V 字形勢能函數（Eq. 16.5，並約定 $T.\text{num} = 0$ 時釋放表格使 $T.\text{size} = 0$）：

$$\Phi(T) = \begin{cases} 2(T.\text{num} - T.\text{size}/2) & \text{if } \alpha(T) \ge 1/2, \\ T.\text{size}/2 - T.\text{num} & \text{if } \alpha(T) < 1/2. \end{cases}$$

> **原文引用（PDF p.617）**
> "An expansion or contraction should exhaust all the built-up potential, so that immediately after expansion or contraction, when the load factor is 1/2, the table’s potential is 0. Figure 16.5 shows the idea. As the load factor deviates from 1/2, the potential increases so that by the time an expansion or contraction occurs, the table has garnered sufficient potential to pay for copying all the items into the newly allocated table."

![動態表擴張與收縮：不對稱 V 字形勢能 Φ(T) 與操作軌跡](images/ch16-dynamic-table-potential.png)

空表 $\Phi_0 = 0$ 且恆有 $\Phi_i \ge 0$。CLRS 逐一驗證全部 8 種操作情境（PDF p.619–622）：

| 操作 | 負載因子區間與事件 | 實際成本 $c_i$ | 勢能變化 $\Delta\Phi_i$ | 攤還成本 $\hat{c}_i = c_i + \Delta\Phi_i$ |
|---|---|---|---|---|
| `INSERT` | $\alpha_{i-1} \ge 1/2$，未擴張 | $1$ | $+2$ | **$3$** |
| `INSERT` | $\alpha_{i-1} = 1$，觸發倍增擴張 | $i$（舊 $i-1$ + 新 $1$） | $2 - (i-1) = 3 - i$ | **$3$** |
| `INSERT` | $\alpha_{i-1} < 1/2$，維持 $\alpha_i < 1/2$ | $1$ | $-1$ | **$0$** |
| `INSERT` | $\alpha_{i-1} < 1/2$，跨至 $\alpha_i = 1/2$ | $1$ | $-1$ | **$0$** |
| `DELETE` | $\alpha_{i-1} \ge 1/2$，維持 $\alpha_i \ge 1/2$ | $1$ | $-2$ | **$-1$** |
| `DELETE` | $\alpha_{i-1} = 1/2$，跨至 $\alpha_i < 1/2$ | $1$ | $1 - 0 = +1$ | **$2$** |
| `DELETE` | $\alpha_{i-1} < 1/2$，未收縮 | $1$ | $+1$ | **$2$** |
| `DELETE` | $\alpha_{i-1} = 1/4$，刪除後觸發減半收縮 | $\text{size}_{i-1}/4$ | $1 - \text{size}_{i-1}/4$ | **$1$** |

（表末註：觸發收縮那一步中，刪除前 $\text{num}_{i-1} = \text{size}_{i-1}/4$ 故 $\Phi_{i-1} = \text{size}_{i-1}/4$；刪除並減半後 $\text{num}_i = \text{size}_i/2 - 1$，故 $\Phi_i = 1$，實際成本 $= 1$（刪）$+ (\text{size}_{i-1}/4 - 1)$（搬）$= \text{size}_{i-1}/4$，相加剛好消成 $\hat{c}_i = 1$！PDF p.621。）

> **原文引用（PDF p.622）**
> "In summary, since the amortized cost of each operation is bounded above by a constant, the actual time for any sequence of n operations on a dynamic table is O(n)."

**要記住的觀點**：分段勢能函數精準捕捉了「只要偏離 $1/2$ 就開始蓄能、越靠近 $1/2$ 就釋放勢能」的物理直覺——所有 8 種情況的攤還成本都 $\le 3$，證明任意混合插入／刪除序列均為 $O(n)$。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 16 章末的 *Chapter Notes*（PDF p.627–628）梳理了攤還分析的術語起源、方法歸屬與另一種意想不到的用途：

- **早期案例與文獻歸屬**：**Aho、Hopcroft 與 Ullman** 曾用聚合分析推導互斥集森林（disjoint-set forest）的時間複雜度（CLRS 將在第 19 章改用勢能法分析）。**R. E. Tarjan** 撰寫了攤還分析的經典綜述，將**記帳法**歸功於 **M. R. Brown、R. E. Tarjan、S. Huddleston 與 K. Mehlhorn**，將**勢能法**歸功於 **D. D. Sleator**，而 **“amortized”** 一詞正是由 **D. D. Sleator 與 R. E. Tarjan** 所定名。
- **勢能法的反向應用——證明問題下界（Lower Bounds）**：為問題的每個狀態配置定義勢能函數，算出初態 $\Phi_{\text{init}}$、終態 $\Phi_{\text{final}}$ 與單步最大勢能變化 $\Delta\Phi_{\max}$，則完成任務至少需要 $|\Phi_{\text{final}} - \Phi_{\text{init}}| / |\Delta\Phi_{\max}|$ 步。此技巧被廣泛用於證明 **I/O 複雜度下界**（Cormen 等、Floyd、Aggarwal & Vitter）與圖上 **gossiping（八卦傳播）問題下界**（Krumme 等）。

> **原文引用（PDF p.627）**
> "Aho, Hopcroft, and Ullman [5] used aggregate analysis to determine the running time of operations on a disjoint-set forest. We’ll analyze this data structure using the potential method in Chapter 19."

> **原文引用（PDF p.628）**
> "He attributes the potential method to D. D. Sleator. The term “amortized” is due to D. D. Sleator and R. E. Tarjan."

---

## 精選習題／思考題

- **Exercise 16.1-2**（PDF p.599）：如果在 $k$-bit 計數器同時支援 `INCREMENT` 與 `DECREMENT`，證明 $n$ 次操作最壞可達 $\Theta(nk)$（與動態表「半滿減半」邊界震盪完全同構！）。
- **Exercise 16.3-5**（PDF p.608）：用兩個普通 Stack 實作 Queue（對應 Ch.10 Exercise 10.1-7），並證明每次 `ENQUEUE` 與 `DEQUEUE` 的攤還成本皆為 $O(1)$（經典面試必考題）。
- **Exercise 16.4-2**（PDF p.622）：在動態**開放定址雜湊表（open-address hash table）**中，為何必須在負載因子 $\alpha < 1$ 的某常數就視同滿格擴張？如何做到期望攤還插入時間 $O(1)$，又為何並非每次單獨插入的期望實際成本皆 $O(1)$？
- **Problem 16-2（Making binary search dynamic）**（PDF p.624）：維護 $k = \lceil \lg(n+1) \rceil$ 個大小為 $2^0, 2^1, \dots, 2^{k-1}$ 的已排序陣列（依 $n$ 的二進位決定滿或空），讓靜態二分搜尋支援動態插入——結合二進位計數器進位思想分析 `SEARCH` 與 `INSERT` 的攤還成本。
- **Problem 16-4（The cost of restructuring red-black trees）**（PDF p.625–627）：雖然單次紅黑樹 `RB-INSERT`／`RB-DELETE` 最壞會觸發 $\Omega(\lg n)$ 次變色，用勢能法證明對空樹執行 $m$ 次插入與刪除，全部結構修改（插入、刪除、旋轉、變色）總計僅 $O(m)$，即單次攤還 $O(1)$！

---

## 我的整理：本章帶走的 5 句話

1. **攤還不是平均情況**：攤還分析不靠機率假設，保證的是「任何最壞操作序列」下每次操作的平均成本；所有點數與勢能只存在於證明裡，絕不寫進程式。
2. **三種方法是一體三面**：聚合分析算總量除以 $n$、記帳法把預付款貼在物件上、勢能法把預付款收斂為整體狀態函數 $\Phi(D_i)$——核心不變量都是「總預付永遠 $\ge$ 總實付（$\Phi(D_i) \ge \Phi(D_0)$）」。
3. **勢能法的代數精髓是「對消」**：設計 $\Phi$ 的目標是讓昂貴操作造成的負 $\Delta\Phi_i$ 剛好抵消實際成本中會暴增的變數項，把 $\hat{c}_i = c_i + \Delta\Phi_i$ 壓回常數。
4. **擴張與收縮必須留緩衝區**：動態表「滿格倍增、半滿減半」會在邊界反覆震盪退化成 $\Theta(n^2)$；把收縮門檻降到 $\alpha < 1/4$，讓擴縮後一律回到 $\alpha = 1/2$（$\Phi=0$），同時兼顧 $O(1)$ 攤還時間與 $\alpha \ge 1/4$ 空間效率。
5. **攤還分析不只用來算時間，更能反推設計**：只要發現某操作會瞬間耗盡勢能卻無法靠先前操作蓄足，就代表演算法或門檻設計存在邊界退化漏洞。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.3 Characterizing Running Times（漸近分析）](ch03-characterizing-running-times.md) + [Ch.5 Probabilistic Analysis（對比平均情況）](ch05-probabilistic-analysis.md) + [Ch.10 Elementary Data Structures（Stack）](ch10-elementary-data-structures.md) + [Ch.11 Hash Tables（Load Factor）](ch11-hash-tables.md) → **本章 `Ch.16 Amortized Analysis`** → [Ch.19 Data Structures for Disjoint Sets（勢能法分析 Union-Find）](ch19-disjoint-sets.md) + [Ch.27 Online Algorithms（競爭分析與勢能法）](ch27-online-algorithms.md) + [Ch.13 Red-Black Trees（Problem 16-4 結構修改攤還 $O(1)$）](ch13-red-black-trees.md)
- **另一本書對應**：Thareja 無獨立章節（僅在 [Thareja 第 12 章 Heaps（12.3 Fibonacci Heaps）](../thareja/ch12-heaps.md) 使用攤還分析結論來陳述 Fibonacci Heap 各操作的攤還複雜度，未展開三種分析方法與證明推導）。
- **本專案實作對應**：本專案未實作
