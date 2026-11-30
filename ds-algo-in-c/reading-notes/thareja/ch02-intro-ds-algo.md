# 第 2 章：Introduction to Data Structures and Algorithms（資料結構與演算法導論）

> 對應原書 p.43–65（PDF p.57–79，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

這章是全書的總綱，回答兩個最根本的問題：**資料該怎麼組織與抽象（Data Structures & ADT），以及我們該用什麼尺去衡量演算法的快慢與記憶體開銷（Complexity & Asymptotic Notations）？**

整章的骨架分成前後兩大塊：

1. **資料結構鳥瞰（2.1–2.4）**：建立資料階層術語（Data → Record → File → Primary Key）、資料結構的分類體系（Primitive / Linear / Non-linear）、六大基本操作，以及「把介面與實作分離」的抽象資料型別（ADT）觀念
2. **演算法設計與複雜度分析（2.5–2.12）**：從演算法定義、模組化（Top-down / Bottom-up）與三種控制結構出發，建立時間／空間複雜度、四種分析情境（Worst / Average / Best / Amortized）、迴圈計次法，最後給出五種漸近符號（$O, \Omega, \Theta, o, \omega$）的正式定義與推導範例

---

## 重點 1：好程式的標準、資料管理與「以資料為中心」的選型三步驟

第 1 章談的是把 C 程式寫對，第 2 章則把門檻拉高到**寫出「好且有效率」的程式**。書中定義好程式具備四個條件：執行正確、易讀易懂、易除錯、易修改；而**有效率（efficient）**是指以最少時間與最少記憶體完成任務（p.43）。

> **原文引用（p.43）**
> "A data structure is basically a group of data elements that are put together under one name, and which defines a particular way of storing and organizing data in a computer so that it can be used efficiently."

作者強調，軟體的核心目的往往不是繁複計算，而是高速存取資訊：

> **原文引用（p.44）**
> "The primary goal of a program or software is not to perform calculations or operations but to store and retrieve information as fast as possible."

書中列出資料結構的八大應用領域：編譯器設計、作業系統、統計分析套件、DBMS（點出 Network 模型用圖、Hierarchical 模型用樹、RDBMS 用陣列）、數值分析、模擬、人工智慧與圖學（p.44）。

選型時不能「只挑自己熟的結構」，也不能「為了炫技把簡單問題複雜化」，而應依循**以資料為中心（data-centred）的三步驟**（p.44）：

1. **分析問題**：界定必須支援的基本操作（如插入、刪除、搜尋）
2. **量化資源限制**：釐清每種操作能容忍的時間與空間上限
3. **挑選結構**：選出最符合上述條件的資料結構

> **原文引用（p.44）**
> "In the approach, the first concern is the data and the operations that are to be performed on them. The second concern is the representation of the data, and the final concern is the implementation of that representation."

**要記住的觀點**：選資料結構的優先序永遠是「資料與操作 → 邏輯表示 → 具體實作」，而不是先寫死實作再遷就問題。

---

## 重點 2：資料的階層組織——從 Elementary Item 到 Primary Key

在進入複雜結構前，2.1.1 節先統一最底層的資料組織名詞（p.45）：

- **Data（資料）**：數值或數值集合（變數或常數的值）
- **Elementary item（基本項目）vs. Group item（群組項目）**：不能再細分的是基本項目（如學號 `roll number`）；由多個子項目組成的是群組項目（如姓名由 first / middle / last name 組成）
- **Record（紀錄）**：多個資料項目的集合（例如單一學生的姓名、地址、課程、分數）
- **File（檔案）**：相關紀錄的集合（例如全班 60 名學生的紀錄）
- **Primary key（主鍵）**：紀錄中能**唯一識別**該筆紀錄的欄位 $K$（其值 $K_1, K_2, \dots$ 稱為 keys）。例如學號可當主鍵，但姓名、地址、分數可能重複，不能當主鍵

**要記住的觀點**：從單一數值一路往上打包成 `Item → Record → File`，靠 Primary Key 確保每筆紀錄可被唯一鎖定。

---

## 重點 3：資料結構分類與六大核心結構總覽

2.2 節將資料結構先分成 **Primitive（基本型別）** 與 **Non-primitive（非基本型別）**，後者再依元素是否具循序相鄰關係分為 **Linear（線性）** 與 **Non-linear（非線性）**（p.45–46）。

> **原文引用（p.45）**
> "If the elements of a data structure are stored in a linear or sequential order, then it is a linear data structure. Examples include arrays, linked lists, stacks, and queues."

其中線性結構在記憶體中有兩種表示法：**連續記憶體位址（sequential memory locations）** 或 **指標串接（links）**；非線性結構則不維持相鄰順序。

![資料結構分類體系與記憶體組織總覽](images/ch02-ds-classification.png)

書中逐一預告後續各章的主角與取捨（p.46–49）：

| 結構 | 類別 | 關鍵特徵與邊界條件 | 書中列出的優缺點 |
|---|---|---|---|
| **Array（陣列）** | 線性 | 同型別、連續記憶體、0-based 索引 | 優：索引直覺；缺：大小固定、需連續空間、增刪要搬移元素 |
| **Linked List（鏈結串列）** | 線性 | 動態配置節點（`data` + `next` 指標），尾端為 `NULL` | 優：增刪容易、長度僅受記憶體限制；缺：搜尋慢、多佔指標空間 |
| **Stack（堆疊）** | 線性（LIFO） | 僅在 `top` 端操作：`push`、`pop`、`peep`；`top = MAX - 1` 滿（overflow）、`top = NULL` 空（underflow） | 可用陣列或鏈結串列實作 |
| **Queue（佇列）** | 線性（FIFO） | `rear` 加入、`front` 刪除；`rear = MAX - 1` 滿、`front = rear = NULL` 空 | 可用陣列或鏈結串列實作 |
| **Tree（樹）** | 非線性 | 階層式結構，單一 `root` 與互斥子樹；最簡形式為二元樹（`data` + `left`/`right` 指標） | 優：搜尋／插入／刪除快；缺：刪除演算法複雜 |
| **Graph（圖）** | 非線性 | 頂點（vertices）與邊（edges）集合，無根節點，相連兩點互為 neighbours | 優：最能建模真實世界；缺：部分演算法慢且非常複雜 |

> **原文引用（p.49）**
> "A graph is often viewed as a generalization of the tree structure, where instead of a purely parent-to-child relationship between tree nodes, any kind of complex relationships between the nodes can exist."

**要記住的觀點**：線性結構的兩大底層是「連續陣列」與「動態鏈結」，Stack／Queue 是在其上加操作限制，Tree 與 Graph 則逐步解放階層與連線限制。

---

## 重點 4：資料結構的六大基本操作

2.3 節歸納出跨資料結構通用的六種核心操作（p.49–50）：

1. **Traversing（走訪）**：恰好存取每個元素一次以進行處理（如印出全班名單）
2. **Searching（搜尋）**：找出滿足條件的一筆或多筆資料位置（可能不存在）
3. **Inserting（插入）**：加入新資料項目
4. **Deleting（刪除）**：移除特定資料項目
5. **Sorting（排序）**：依遞增或遞減等規則排列元素（如找前三名）
6. **Merging（合併）**：將兩個**已排序**的串列合併成單一已排序串列

實務上常會**複合使用**多種操作——例如刪除某位學生資料前，必須先 `Searching` 確認存在與位置，再執行 `Deleting`（p.50）。

**要記住的觀點**：比較任何資料結構的優劣，本質上都是在比較它對這六種基本操作的成本取捨。

---

## 重點 5：抽象資料型別 ADT——把「做什麼」與「怎麼做」拆開

**Abstract Data Type（ADT，抽象資料型別）** 把「介面規格」與「底層實作」徹底解耦（p.50）。

> **原文引用（p.50）**
> "An abstract data type (ADT) is the way we look at a data structure, focusing on what it does and ignoring how it does its job. For example, stacks and queues are perfect examples of an ADT. We can implement both these ADTs using an array or a linked list. This demonstrates the 'abstract' nature of stacks and queues."

拆解這三個字：
- **Data type**：不只包含「變數可取的值域」，還包含「允許施加在上的運算」（例如 `int` 的值域與 `+ - * /` 密不可分）
- **Abstract**：抽離實作細節，只提供「資料描述 + 可呼叫操作清單」。使用 Stack 的人只需要知道有 `push()` 與 `pop()`，不必管底層是陣列還是鏈結串列

**為什麼一定要用 ADT？** 因為真實軟體會隨需求演化——當你決定把原本的陣列換成鏈結串列以提升效能時，只要介面不變，呼叫端程式碼完全不用重寫：

> **原文引用（p.50）**
> "In such a scenario, rewriting every procedure that uses the changed structure is not desirable. Therefore, a better alternative is to separate the use of a data structure from the details of its implementation. This is the principle underlying the use of abstract data types."

**要記住的觀點**：ADT 就是「資料 + 操作合約」的邊界線，讓底層結構可以隨時替換而不波及外部程式。

---

## 重點 6：演算法定義、模組化與設計策略（Top-down vs. Bottom-up）

**演算法（Algorithm）** 是執行某項計算的形式化程序，能跨語言重用（C、C++、Java 都能實作同一份藍圖）（p.50–51）：

> **原文引用（p.51）**
> "In general terms, an algorithm provides a blueprint to write a program to solve a particular problem. It is considered to be an effective procedure for solving a problem in finite number of steps. That is, a well-defined algorithm always provides an answer and is guaranteed to terminate."

面對複雜問題時，我們透過 **Modularization（模組化）** 把演算法拆成可獨立設計、測試、除錯與維護的模組（p.51），並有兩種設計方向（2.6 節，p.51–52）：

- **Top-down approach（由上而下）**：採**逐步細化（stepwise refinement）**，從最上層抽象設計反覆分解為子模組，直到不需再細分。優點是好寫文件、好產生測資、好實作除錯；缺點是容易孤立分析子模組，忽略模組間通訊、元件重用與資訊隱藏（information hiding）。
- **Bottom-up approach（由下而上）**：先設計最底層的具體基本模組，再層層組合成高階模組。優點是天生支援資訊隱藏（封裝模組並暴露抽象介面），但純由下而上難以掌握全局，仍需搭配部分 top-down 規劃。

> **原文引用（p.52）**
> "All in all, design of complex algorithms must not be constrained to proceed according to a fixed pattern but should be a blend of top-down and bottom-up approaches."

2.7 節（p.52–54）補充任何演算法的步驟都由三種基本**控制結構（Control Structures）** 構成：**Sequence（循序）**、**Decision（條件分支，`IF` / `IF-ELSE`）**、**Repetition（重複迴圈，`while` / `do-while` / `for`）**，並以交換兩數、比大小、判斷奇偶、成績等第與累加 $1 \dots N$ 等五個簡易演算法示範偽代碼寫法。

**要記住的觀點**：好的演算法必須在有限步內終止；大型設計應混合 Top-down（切骨架）與 Bottom-up（做封裝重用）。

---

## 重點 7：時間與空間複雜度、四種分析情境與 Time–Space Trade-off

2.8 節正式進入演算法分析——用輸入規模 $n$ 的函數衡量資源消耗（p.54）：

> **原文引用（p.54）**
> "The time complexity of an algorithm is basically the running time of a program as a function of the input size. Similarly, the space complexity of an algorithm is the amount of computer memory that is required during the program execution as a function of the input size."

- **時間複雜度**：可視為程式執行的機器指令數，主要取決於輸入規模與演算法本身。
- **空間複雜度**分為兩部分：
  - **Fixed part（固定部分）**：指令碼、常數、一般變數與靜態陣列／結構
  - **Variable part（變動部分）**：**遞迴堆疊（recursion stack）** 與執行期動態配置的結構變數

**2.8.1 四種時間複雜度分析角度**（p.54）：
1. **Worst-case（最壞情況）**：所有可能輸入的執行時間上界——保證程式**絕不會超過**這個時間
2. **Average-case（平均情況）**：假設相同規模的所有輸入等機率出現時的期望表現
3. **Best-case（最佳情況）**：最理想輸入下的表現（如線性搜尋第一個就命中）；選演算法時**極少以最佳情況為依據**
4. **Amortized（攤還時間）**：把一連串相關操作的總時間平均分攤到每次操作上

> **原文引用（p.54）**
> "Amortized running time refers to the time required to perform a sequence of (related) operations averaged over all the operations performed. Amortized analysis guarantees the average performance of each operation in the worst case."

**2.8.2 Time–Space Trade-off（時間與空間的取捨）**（p.55）：同時達到最短時間與最小空間極為困難，實務上常需以空間換時間，或以時間換空間：

> **原文引用（p.55）**
> "So, if space is a big constraint, then one might choose a program that takes less space at the cost of more CPU time. On the contrary, if time is a major constraint, then one might choose a program that takes minimum time to execute at the cost of more space."

**要記住的觀點**：評估演算法以 Worst-case 與 Average-case 為主（必要時看 Amortized），並在時間與記憶體之間做明確取捨。

---

## 重點 8：從迴圈型態估算演算法效率

2.8.3–2.8.4 節說明如何直接從程式碼的**迴圈結構**推導執行次數函數 $f(n)$（p.55–57）。沒有迴圈或遞迴的程式只需數指令數；含迴圈時則依更新方式與巢狀乘法計算：

> **原文引用（p.56）**
> "We have seen that in linear loops, the loop updation statement either adds or subtracts the loop-controlling variable. However, in logarithmic loops, the loop-controlling variable is either multiplied or divided during each iteration of the loop."

書中整理出五種代表性迴圈模式（p.55–57）：

| 迴圈型態 | 典型 C 寫法（以輸入規模 $n$ 表示） | 執行次數 $f(n)$ | 直覺重點 |
|---|---|---|---|
| **Linear loop（線性）** | `for(i=0; i<n; i++)` / `i+=2` | $n$ 或 $n/2$ | 每次加減固定步長 |
| **Logarithmic loop（對數）** | `for(i=1; i<n; i*=2)` / `i/=2` | $\log n$ | 每次乘或除 2，$n=1000$ 僅跑約 $10$ 次 |
| **Linear logarithmic（線性對數）** | 外層 `i<n; i++`，內層 `j<n; j*=2` | $n \log n$ | 巢狀迴圈次數相乘 |
| **Quadratic（平方）** | 外層 `i<n; i++`，內層 `j<n; j++` | $n^2$ | 兩層各自跑 $n$ 次 |
| **Dependent quadratic（相依平方）** | 外層 `i<n; i++`，內層 `j<=i; j++` | $\frac{n(n+1)}{2}$ | $1 + 2 + \dots + n$，內層平均跑 $(n+1)/2$ 次 |

**要記住的觀點**：看到迴圈先看兩件事——控制變數是「加減（線性）」還是「乘除（對數）」，再把巢狀層數相乘。

---

## 重點 9：Big-O 記號、五大演算法等級與侷限性

2.9 節引進最常用的 **Big-O Notation**（$O$ 代表 *order of*），關注 $n$ 非常大時的主導成長項，並**忽略常數係數與低次項**（p.57–58）：

> **原文引用（p.57）**
> "When expressing complexity using the Big O notation, constant multipliers are ignored. So, an O(4n) algorithm is equivalent to O(n), which is how it should be written."

**正式定義（p.57）**：
$$O(g(n)) = \{\, h(n) : \exists \text{ positive constants } c, n_0 \text{ such that } 0 \le h(n) \le c \cdot g(n),\; \forall n \ge n_0 \,\}$$

- **白話直覺**：只要從某個門檻 $n_0$ 開始，$h(n)$ 永遠被壓在 $g(n)$ 的某個固定倍數 $c$ 以下，就說 $h(n) = O(g(n))$。書中點出常數 $c$ 吸收了六項與硬體／實作相關的雜訊：程式語言、編譯器／直譯器品質、CPU 速度、主記憶體大小與存取時間、程式員功力、以及演算法用到的指令耗時差異（p.57）。
- **求 $(c, n_0)$ 的關鍵一步（Example 2.1–2.4，p.58–59）**：把不等式兩邊同除以 $g(n)$，看 $n \to \infty$ 時左式是否收斂到有限常數（例如 $400n^3 + 20n^2 \le cn^3 \implies 400 + 20/n \le c$，取 $n=1$ 最大值可得 $c=420, n_0=1$；反之 $10n^3 + 20n \le cn^2 \implies 10n + 20/n \le c$ 會發散，故不屬 $O(n^2)$）。

**五大演算法複雜度等級與成長幅度（Table 2.2，p.58）**：
書中將演算法分為五類：Constant $O(1)$、Logarithmic $O(\log n)$、Linear $O(n)$、Polynomial $O(n^k)\,(k>1)$、Exponential $O(2^n)$。

| $n$ | $O(1)$ | $O(\log n)$ | $O(n)$ | $O(n \log n)$ | $O(n^2)$ | $O(n^3)$ |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 1 | 1* | 1 | 1* | 1 | 1 |
| 2 | 1 | 1 | 2 | 2 | 4 | 8 |
| 4 | 1 | 2 | 4 | 8 | 16 | 64 |
| 8 | 1 | 3 | 8 | 24 | 64 | 512 |
| 16 | 1 | 4 | 16 | 64 | 256 | 4096 |

**Big-O 的四大侷限（p.60）**：許多演算法難以數學分析；常缺乏足夠資訊計算平均情況；只反映成長率而不考量實作成本；以及**忽略常數係數在即時系統中可能致命**：

> **原文引用（p.60）**
> "Big O analysis only tells us how the algorithm grows with the size of the problem, not how efficient it is, as it does not consider the programming effort."

> **原書勘誤提醒（p.58–59）**：原書本節有三處明顯印誤——(1) p.58 將 $n^2, n^2+n, 540n+10$ 列為「不在 $O(n^3)$ 中」，與同頁 Example 2.1 證明的 $4n^2 = O(n^3)$ 矛盾（低次項均屬於 $O(n^3)$）；(2) p.58 將「Worst case $O$」誤印為 *lower bound*（$O$ 本質是上界）；(3) Table 2.2 在 $n=1$ 處將 $O(\log n)$ 與 $O(n \log n)$ 填成 `1`（數學上 $\log_2 1 = 0$，應為示意至少 1 步），另 Example 2.4 尾行 `O2(n2)` 為排版誤植。

**要記住的觀點**：Big-O 給出大 $n$ 下的成長上界，能快速淘汰量級錯誤的演算法，但在小輸入或即時系統中仍須留意被隱藏的常數因子。

---

## 重點 10：Omega（$\Omega$）與 Theta（$\Theta$）記號——下界與緊界

只有上界還不夠，2.10 與 2.11 節補齊**下界（$\Omega$）**與**上下夾擠的緊界（$\Theta$）**（p.60–62）。

![漸近複雜度符號幾何直覺](images/ch02-asymptotic-bounds.png)

**Omega Notation（$\Omega$，p.60）**：給出函數的漸近下界——執行時間「最好也就這麼快，不會比它更好」：
$$\Omega(g(n)) = \{\, h(n) : \exists \text{ positive constants } c > 0, n_0 \text{ such that } 0 \le c \cdot g(n) \le h(n),\; \forall n \ge n_0 \,\}$$

> **原文引用（p.60）**
> "The Omega notation provides a tight lower bound for f(n). This means that the function can never do better than the specified value but it may do worse."

例如 Example 2.5 證明 $5n^2 + 10n = \Omega(n^2)$（取 $c=5, n_0=1$）；Example 2.6 證明 $7n \neq \Omega(n^2)$（同除 $n^2$ 得 $0 \le c \le 7/n \to 0$，不存在正數常數 $c$）。

**Theta Notation（$\Theta$，p.61）**：同時夾住上下界，精準刻畫成長等級：
$$\Theta(g(n)) = \{\, h(n) : \exists \text{ positive constants } c_1, c_2, n_0 \text{ such that } 0 \le c_1 \cdot g(n) \le h(n) \le c_2 \cdot g(n),\; \forall n \ge n_0 \,\}$$

> **原文引用（p.61）**
> "Hence, we can say that Θ(g(n)) comprises a set of all the functions h(n) that are between c1g(n) and c2g(n) for all values of n ≥ n0."

**證明關鍵一步（Example 2.7，p.61–62）**：證明 $\frac{1}{2}n^2 - 2n = \Theta(n^2)$：
- 同除以 $n^2$ 得 $c_1 \le \frac{1}{2} - \frac{2}{n} \le c_2$
- 右邊當 $n \to \infty$ 趨近 $\frac{1}{2}$，故取 $c_2 = \frac{1}{2}$
- 左邊要保證 $0 < c_1 \le \frac{1}{2} - \frac{2}{n}$，當 $n=5$ 時右側剛轉正為 $\frac{1}{2} - \frac{2}{5} = \frac{1}{10}$，故取 $c_1 = \frac{1}{10},\, n_0 = 5$，即可對所有 $n \ge 5$ 夾住原式。

**要記住的觀點**：$O$ 封頂、$\Omega$ 托底、$\Theta$ 同時封頂又托底；證明時把不等式同除以 $g(n)$ 看極限，就能一眼看出常數是否存在。

---

## 重點 11：Little-o（$o$）與 Little-omega（$\omega$）——嚴格不等式的漸近界

2.12 節介紹兩個「不允許同階相等」的嚴格漸近符號（p.62–63）。

Big 家族與 Little 家族**最關鍵的一字之差**在於量詞：
- **Big-$O$ / Big-$\Omega$**：只需「**存在某個（for some）** $c > 0$」成立即可，因此允許 $f(n)$ 與 $g(n)$ 同階（例如 $5n^3 = O(n^3)$）
- **Little-$o$ / Little-$\omega$**：必須「**對任意（for any）** $c > 0$」都找得到 $n_0$ 使不等式成立，也就是成長率必須**嚴格小於或嚴格大於** $g(n)$

具體例子（p.62–63）：
- **Little-$o$**（非漸近緊上界）：$n^{2.9}, n^3/\log n, 2n^2 \in o(n^3)$；但 $n^3/1000 \notin o(n^3)$（Example 2.8：只要挑任意 $c < 1/1000$ 就會矛盾）
- **Little-$\omega$**（非漸近緊下界）：$n^3 = \omega(n^2)$、$n^{3.001} = \omega(n^3)$、$n^2 \log n = \omega(n^2)$；但 $50n^3/100 \notin \omega(n^3)$（Example 2.9：無法對任意大的 $c$ 滿足 $c < 1/2$）

書中最後給出一組極好記的實數類比（p.62–63）：

> **原文引用（p.62–63）**
> "An imprecise analogy between the asymptotic comparison of functions f(n) and g(n) and the relation between their values can be given as:
> f(n) = O(g(n)) ≈ f(n) ≤ g(n)   f(n) = o(g(n)) ≈ f(n) < g(n)   f(n) = Θ(g(n)) ≈ f(n) = g(n)
> f(n) = Ω(g(n)) ≈ f(n) ≥ g(n)   f(n) = ω(g(n)) ≈ f(n) > g(n)"

> **原書勘誤提醒（p.62）**：Little-$\omega$ 段落中，原書誤將舉例印成 `5n^3 = Ω(n^3) is asymptotically tight upper bound but 5n^2 = ω(n^3)`（明顯誤複製上段 Little-$o$ 的句型；$\Omega$ 為下界且 $5n^2$ 成長慢於 $n^3$，不屬於 $\omega(n^3)$），請以同段下一行的正確範例 $n^3 = \omega(n^2)$ 為準。

**要記住的觀點**：五個漸近符號正好對應實數的五個比較符號（$\le, <, =, \ge, >$），差別在於 Big 版只需「存在某常數 $c$」，Little 版要求「對任意正數 $c$」。

---

## 本章總結（原書收尾）

本書第 2 章末的 *Points to Remember*（p.63）串起全章核心脈絡：
1. **資料結構**是記憶體或磁碟中組織資料的方式，分為 Primitive / Non-primitive，後者再分為 Linear（Array、Linked List、Stack、Queue）與 Non-linear（Tree、Graph）。
2. **ADT** 讓我們只關注結構「做什麼」而忽略「怎麼做」；**演算法**則是解決問題的指令集。
3. **時間／空間複雜度**是輸入規模的函數，需區分 Worst-case、Average-case 與 Amortized 分析，並從輸入元素數量與迴圈型態評估演算法效率。

> **原文引用（p.63）**
> "The efficiency of an algorithm is expressed in terms of the number of elements that has to be processed and the type of the loop that is being used."

---

## 精選習題／思考題

- **Review Question 7**（p.64）：比較 Linked List 與 Array 的優缺點與適用情境。
- **Review Question 11 & 12**（p.64）：說明模組化（Modularization）的優點，並比較 Top-down 與 Bottom-up 兩種演算法設計策略。
- **Review Question 19**（p.64）：討論 Big-O 記號的意義與四大侷限。
- **Review Question 25 & 32**（p.64）：區分 Big-$O$ 與 Little-$o$、以及 Big-$\Omega$ 與 Little-$\omega$ 的定義差異。
- **Review Question 36 & 38**（p.64）：利用漸近定義證明 $\sqrt{n} = \Omega(\lg n)$ 與 $\frac{1}{2}n^2 - 3n \in \Theta(n^2)$。

---

## 我的整理：本章帶走的 5 句話

1. **先談資料與操作，再談表示與實作**：選資料結構不是挑順手的，而是依操作需求與資源上限做 data-centred 決策，並用 **ADT** 把介面與實作隔開。
2. **整本書的結構版圖只有兩條底層線 + 兩種解放**：線性世界建立在「連續記憶體（Array）」與「指標串接（Linked List）」上（Stack / Queue 是操作受限版），非線性世界則走向「階層（Tree）」與「任意連線（Graph）」。
3. **讀程式算複雜度先盯緊迴圈**：加減步長是 $O(n)$、乘除步長是 $O(\log n)$、巢狀直接相乘，三角相依迴圈是 $n(n+1)/2 = O(n^2)$。
4. **五個漸近符號就是五個不等號**：$O(\le)$、$o(<)$、$\Theta(=)$、$\Omega(\ge)$、$\omega(>)$；Big 系列是「存在一個 $c$」，Little 系列是「對任意 $c > 0$」。
5. **複雜度分析別迷信單一數字**：Worst-case 給安全保證、Amortized 看長期均攤、Time–Space Trade-off 看系統瓶頸，即時系統更不能忽略 Big-O 隱藏的常數係數。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.1 Introduction to C（C 語法基礎）` → **本章 `Ch.2 Introduction to Data Structures and Algorithms`** → `Ch.3 Arrays`、`Ch.4 Strings`、`Ch.6–8 Linear DS`、`Ch.9–13 Non-linear DS`、`Ch.14–15 Sorting & Hashing`（全書總地基）
- **另一本書對應**：[CLRS 第 1 章 The Role of Algorithms in Computing](../clrs/ch01-role-of-algorithms.md)、[CLRS 第 3 章 Characterizing Running Times](../clrs/ch03-characterizing-running-times.md)
  - **關鍵差異**：Thareja 第 2 章把「六大資料結構鳥瞰 + ADT + 迴圈計次 + 五種漸近符號」打包成一章入門總覽，部分定義與術語（如將 $O$ 與 Worst-case 混寫）較不嚴謹；CLRS 則將動機獨立於第 1 章，並在第 3 章嚴格區分「輸入情境（best/worst/average）」與「漸近符號（$O/\Omega/\Theta/o/\omega$）」，補上完整極限定理與數學工具。
- **本專案實作對應**：[01-complexity/README.md](../../01-complexity/README.md)（實測 7 種迴圈計數函式、動態陣列倍增 vs. 遞增的攤銷分析對照，以及 4 題複雜度優化 LeetCode）
