# 第 7 章：Stacks（堆疊）

> 對應原書 p.219–252（PDF p.233–266，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

這章探討最基礎也最核心的受限線性資料結構——**Stack（堆疊）**，解決「**當處理順序必須嚴格遵守後進先出、或必須暫緩當前工作待子任務完成再回來接續時，該如何組織資料與狀態**」的問題。

整章的骨架沿著「概念 → 實作 → 空間最佳化 → 四大類應用」展開：

1. **LIFO 概念與系統堆疊（7.1）**：以疊盤子與函式呼叫（System Stack / Call Stack）建立直覺
2. **兩種底層實作與空間共享（7.2–7.6）**：Array 實作（固定容量）、Linked List 實作（動態空間），以及同一陣列中容納 Multiple Stacks 的相向成長設計
3. **經典顯式應用（7.7.1–7.7.3）**：串列反轉、括號配對檢查，以及 **Polish / Reverse Polish Notation**（Infix／Postfix／Prefix 轉換與求值）
4. **隱式應用：Recursion（7.7.4）**：深入剖析系統堆疊如何支撐遞迴、四大經典題（階乘、GCD、次方、費氏數列）、遞迴三大分類與尾遞迴轉換、河內塔，以及遞迴與迭代的取捨

---

## 重點 1：Stack 的 LIFO 定義與 System Stack（呼叫堆疊）

**Stack（堆疊）** 是一種**線性資料結構（linear data structure）**，所有元素的加入與移除都只能在同一端進行，這一端稱為 **`TOP`**。因此堆疊遵循 **LIFO（Last-In-First-Out，後進先出）** 原則：最後放入的元素一定最先被取出（如一疊盤子，Fig. 7.1，p.219）。

> **原文引用（p.219）**
> "A stack is a linear data structure which uses the same principle, i.e., the elements in a stack are added and removed only from one end, which is called the TOP. Hence, a stack is called a LIFO (Last-In-First-Out) data structure, as the element that was inserted last is the first one to be taken out."

電腦科學中最根本的堆疊應用就是**函式呼叫（function calls）**：當 `A` 呼叫 `B`、`B` 呼叫 `C`、`C` 呼叫 `D`、`D` 呼叫 `E` 時，系統會把每個呼叫者（calling function）壓進 **system stack（或稱 call stack）**；等 `E` 執行完畢，再依 `D → C → B → A` 的相反順序彈出恢復執行（Fig. 7.2–7.3，p.220）。

> **原文引用（p.220）**
> "In order to keep track of the returning point of each active function, a special stack called system stack or call stack is used. Whenever a function calls another function, the calling function is pushed onto the top of the stack. This is because after the called function gets executed, the control is passed back to the calling function."

**要記住的觀點**：凡是需要「**先暫停當前任務、等後來發生的子任務結束再回來接續**」的場景，本質上都是 LIFO 堆疊。

---

## 重點 2：Array 表示法與基本操作（Push / Pop / Peek）

用線性陣列表示堆疊時（7.2，p.220），需維護兩個變數：
- **`TOP`**：記錄頂端元素的位置（書中偽代碼以 `TOP = NULL` 表示空堆疊，C 實作則以 0-based 索引 `top = -1` 表示空）
- **`MAX`**：堆疊可容納的最大元素數；當 `TOP = MAX - 1` 時代表堆疊已滿

> **原文引用（p.221）**
> "A stack supports three basic operations: push, pop, and peek. The push operation adds an element to the top of the stack and the pop operation removes the element from the top of the stack. The peek operation returns the value of the topmost element of the stack."

三個核心操作與邊界檢查（Fig. 7.7、7.10、7.11，p.221–222）：

```c
void push(int st[], int val) {
    if (top == MAX - 1) printf("STACK OVERFLOW");   // 滿堆疊溢出
    else st[++top] = val;
}

int pop(int st[]) {
    if (top == -1) { printf("STACK UNDERFLOW"); return -1; } // 空堆疊下溢
    return st[top--];
}

int peek(int st[]) {
    return (top == -1) ? -1 : st[top];              // 只讀不刪
}
```

- **Push**：先檢 `OVERFLOW`（`TOP == MAX - 1`），再 `TOP` 加 1 並寫入值
- **Pop**：先檢 `UNDERFLOW`（`TOP == NULL` / `-1`），讀出 `STACK[TOP]` 再將 `TOP` 減 1
- **Peek**：檢查非空後直接回傳 `STACK[TOP]`，**不修改堆疊內容**

**要記住的觀點**：陣列版堆疊的 Push／Pop／Peek 皆僅動到 `TOP` 單一索引，時間為 $O(1)$，但必須在寫入前防 **Overflow**、取出前防 **Underflow**。

---

## 重點 3：Linked Representation 與操作（動態空間 vs. 固定陣列）

陣列實作簡單高效，但前提是**容量必須事先確定**；若無法預知堆疊大小，則改用單向鏈結串列實作 **Linked Stack**（7.4–7.5，p.224–227）。

> **原文引用（p.224）**
> "In case the stack is a very small one or its maximum size is known in advance, then the array implementation of the stack gives an efficient implementation. But if the array size cannot be determined in advance, then the other alternative, i.e., linked representation, is used."

> **原文引用（p.224）**
> "The storage requirement of linked representation of the stack with n elements is O(n), and the typical time requirement for the operations is O(1)."

在鏈結堆疊中，每個節點含 `data` 與 `next`，**單向鏈結串列的 `START` 指標直接作為 `TOP`**，所有操作都在串列**頭部**完成（無須走訪）：

```c
// Push（頭端插入，Fig. 7.16，p.225）
ptr->data = val;
ptr->next = top;    // 若原本 top == NULL，ptr->next 自然為 NULL
top = ptr;

// Pop（頭端刪除，Fig. 7.19，p.225）
if (top == NULL) printf("STACK UNDERFLOW");
else { ptr = top; top = top->next; free(ptr); }
```

**要記住的觀點**：Linked Stack 把「頭端插入／刪除」直接對映成 Push／Pop，保住 $O(1)$ 操作時間並消除固定上限，代價是每個節點多存一個指標與 `malloc`/`free` 開銷。

---

## 重點 4：Multiple Stacks（單一陣列共用多組堆疊）

用固定陣列實作堆疊面臨兩難：配置太小會頻繁 **OVERFLOW**，配置太大又會**浪費記憶體**。折衷方案是在**同一條陣列 `STACK[n]` 中同時存放多個堆疊**（7.6，p.227–230）。

> **原文引用（p.227）**
> "In case we allocate a large amount of space for the stack, it may result in sheer wastage of memory. Thus, there lies a trade-off between the frequency of overflows and the space allocated. So, a better solution to deal with this problem is to have multiple stacks or to have more than one stack in the same array of sufficient size."

- **雙堆疊相向成長（Fig. 7.20，p.227–228）**：
  - **Stack A** 從左端向右成長（初始 `topA = -1`，push 時 `topA++`）
  - **Stack B** 從右端向左成長（初始 `topB = MAX`，push 時 `topB--`）
  - 兩者共享中間空槽，只有當總元素數填滿整條陣列、兩指標相鄰 **`topA == topB - 1`** 時才發生 **OVERFLOW**
- **推廣至多個堆疊（Fig. 7.21，p.228）**：把陣列等分成多個區段，第 $i$ 個堆疊各自擁有邊界索引 `b[i]` 與 `e[i]`。

> **原書勘誤提醒**：Programming Example 3（p.229）中 `int popB()` 計算完 `val` 後漏寫了 `return val;`。

![Stack 的三種記憶體表示法：Array、Linked List 與 Multiple Stacks](images/ch07-stack-representations.png)

**要記住的觀點**：雙堆疊「一左一右相向成長」能讓此消彼長的兩個堆疊動態互借空間，大幅延後 Overflow 的發生。

---

## 重點 5：基礎應用——串列反轉與括號配對檢查

7.7 節展開堆疊的實戰應用，前兩個範例最直觀地展現 LIFO 的威力（p.230–232）：

1. **Reversing a List（串列反轉，7.7.1，p.230–231）**：把陣列元素從頭到尾依序 Push 進堆疊，再逐一 Pop 寫回原陣列，即完成反轉。

> **原文引用（p.230）**
> "A list of numbers can be reversed by reading each number from an array starting from the first index and pushing it on a stack. Once all the numbers have been read, the numbers can be popped one at a time and then stored in the array starting from the first index."

2. **Parentheses Checker（括號配對檢查，7.7.2，p.231–232）**：掃描代數表示式檢查 `()`, `{}`, `[]` 是否成對且正確巢狀（如 `{A + (B - C)}` 合法，`(A + B}` 不合法）：
   - 遇左括號 `(`, `{`, `[` → **Push** 入堆疊
   - 遇右括號 `)`, `}`, `]` → 若堆疊已空則非法；否則 **Pop** 頂端左括號檢查種類是否匹配
   - 掃描結束後，堆疊**必須為空**（`top == -1`），否則代表尚有未關閉的左括號

> **原文引用（p.231）**
> "Stacks can be used to check the validity of parentheses in any algebraic expression. For example, an algebraic expression is valid if for every open bracket there is a corresponding closing bracket."

**要記住的觀點**：巢狀結構的「最後開的最先關」天然對應 LIFO，因此編譯器語法檢查與括號匹配皆以堆疊為核心工具。

---

## 重點 6：算術表示法——Infix、Prefix（Polish）與 Postfix（RPN）

代數表示式有三種等價寫法（7.7.3，p.232–233）：

| 表示法 | 英文原名 | 運算子位置 | 範例（對應 `(A + B) * C`） | 特性 |
|---|---|---|---|---|
| **中序** | Infix Notation | 兩運算元**之間** | `(A + B) * C` | 人類易讀，但電腦需處理優先權、結合律與括號 |
| **前序** | Prefix / Polish Notation | 運算元**之前** | `* + A B C` | 無需括號、不需優先權規則；運算子作用於緊鄰右側的運算元 |
| **後序** | Postfix / Reverse Polish Notation (RPN) | 運算元**之後** | `A B + C *` | 無需括號、不需優先權規則；由左到右掃描，作用於緊鄰左側的運算元 |

前序與後序表示法由波蘭邏輯學家 **Jan Łukasiewicz** 提出，目的就是設計**無括號（parenthesis-free）** 的表示式，讓電腦不必反覆解析優先權與結合性：

> **原文引用（p.233）**
> "Although it is easy for us to write expressions using infix notation, computers find it difficult to parse as the computer needs a lot of information to evaluate the expression. Information is needed about operator precedence and associativity rules, and brackets which override these rules. So, computers work more efficiently with expressions written using prefix and postfix notations."

> **原文引用（p.233）**
> "The order of evaluation of a postfix expression is always from left to right. Even brackets cannot alter the order of evaluation."

**要記住的觀點**：Infix 是給人看的，Postfix / Prefix 是給機器算的——把運算順序直接編進字元排列後，求值完全不需要括號與優先權表。

---

## 重點 7：Infix 轉 Postfix 與 Postfix 求值

電腦計算中序算式通常分成**兩個堆疊階段**：先用「運算子堆疊」轉成後序，再用「運算元堆疊」線性求值（p.233–238）。

### 1. Infix → Postfix（Fig. 7.22，p.234）
本書考慮五種左結合運算子，優先權分兩級：**高（`*`, `/`, `%`）** ＞ **低（`+`, `-`）**。演算法核心規則：
1. 預處理：在 Infix 尾端補 `)`，並先將 `(` Push 進堆疊當哨兵
2. 逐字掃描：
   - 遇 `(` → Push 入堆疊
   - 遇**運算元** → 直接輸出到 Postfix
   - 遇 `)` → 持續 Pop 輸出直到遇見 `(`，再將 `(` 丟棄（不輸出）
   - 遇**運算子 `op`** → 先把堆疊頂端**優先權大於或等於 `op`** 的運算子全 Pop 出來加入輸出，再把 `op` Push 進堆疊
3. 最後將堆疊剩餘運算子全 Pop 出來加入輸出

> **原文引用（p.234）**
> "The algorithm uses a stack to temporarily hold operators. The postfix expression is obtained from left-to-right using the operands from the infix expression and the operators which are removed from the stack. The first step in this algorithm is to push a left parenthesis on the stack and to add a corresponding right parenthesis at the end of the infix expression. The algorithm is repeated until the stack is empty."

> **原書勘誤提醒**：Fig. 7.22 正確寫明同優先權也須先 Pop（`same precedence or a higher precedence`），但 Programming Example 6（p.235）條件錯寫成嚴格大於 `getPriority(st[top]) > getPriority(source[i])`（Example 7.3 追蹤表中 `%` 與 `*` 也因此未彈出）；同頁 Output 範例 `A+B-C*D → AB+CD*-` 則符合正確的 `>=` 規則。

### 2. Evaluation of Postfix（Fig. 7.23 與 Table 7.1，p.236–238）
由左到右掃描後序式，遇運算元直接 Push；遇運算子則連 Pop 兩個數運算後再 Push 回堆疊：

```c
// Programming Example 7 核心（p.237–238）
if (isdigit(exp[i])) push(st, (float)(exp[i] - '0'));
else {
    op2 = pop(st);              // 先彈出的是右運算元！
    op1 = pop(st);              // 後彈出的是左運算元！
    value = apply(op1, exp[i], op2);
    push(st, value);
}
```

> **原文引用（p.236）**
> "Every character of the postfix expression is scanned from left to right. If the character encountered is an operand, it is pushed on to the stack. However, if an operator is encountered, then the top two values are popped from the stack and the operator is applied on these values. The result is then pushed on to the stack."

![算術表示法雙階段堆疊流程：Infix → Postfix 與 Postfix 求值](images/ch07-infix-postfix-flow.png)

**要記住的觀點**：Infix→Postfix 用堆疊暫存「還沒輪到出場的運算子」；Postfix 求值時務必記住**先 Pop 出的為 `op2`、後 Pop 出的為 `op1`**，減法與除法不可寫反。

---

## 重點 8：Infix 轉 Prefix 與 Prefix 求值

書中給出**兩種** Infix 轉 Prefix 的做法（p.238–241）：

1. **雙堆疊法（Fig. 7.24，p.239，適用完全括號化算式）**：同時維護 operator stack 與 operand stack，忽略 `(`，每遇 `)` 就彈出 `operand 2`、`operand 1` 與 `operator`，組合成 `operator + operand 1 + operand 2` 再推回 operand stack。
2. **反轉借道法（Fig. 7.25，p.239，Programming Example 8 實作）**：直接複用已有的 Infix→Postfix 演算法，只需三步：

> **原文引用（p.239）**
> "Step 1: Reverse the infix string. Note that while reversing the string you must interchange left and right parentheses. Step 2: Obtain the postfix expression of the infix expression obtained in Step 1. Step 3: Reverse the postfix expression to get the prefix expression"

以書中範例 `(A - B / C) * (A / K - L)` 為例：
1. 反轉並互換括號 → `(L - K / A) * (C / B - A)`
2. 轉成 Postfix → `L K A / - C B / A - *`
3. 再次反轉 → `* - A / B C - / A K L`

**Prefix 求值（Fig. 7.26，Programming Example 9，p.241–243）**：與 Postfix 剛好鏡像——**從右往左掃描**（`for (i = len - 1; i >= 0; i--)`），遇運算元 Push；遇運算子時**先 Pop 出的是 `opr1`（左運算元），再 Pop 出的是 `opr2`（右運算元）**，算出 `opr1 op opr2` 後推回堆疊。例如 `+ - 9 2 7` 由右往左掃：`7`, `2`, `9` 入堆疊 → 遇 `-` 算 `9 - 2 = 7` → 遇 `+` 算 `7 + 7 = 14`（p.243 Output）。

**要記住的觀點**：Infix→Prefix 最實用的技巧是「反轉（互換括號）→ 轉 Postfix → 再反轉」；Prefix 求值則從右往左掃，先 Pop 的反而是左運算元 `opr1`。

---

## 重點 9：Recursion（遞迴）與系統堆疊、四大經典範例

**Recursion（遞迴）** 是 Stack ADT 的**隱式應用（implicit application）**——程式設計師不需手寫堆疊，由系統自動使用 **system stack** 儲存每次呼叫的返回位址（return address）與區域變數（7.7.4，p.243–247）。

> **原文引用（p.243）**
> "A recursive function is defined as a function that calls itself to solve a smaller version of its task until a final call is made which does not require a call to itself. Since a recursive function repeatedly calls itself, it makes use of the system stack to temporarily store the return address and local variables of the calling function."

每個遞迴解都必須包含兩個核心部分：
- **Base case（終止條件）**：問題已足夠簡單，直接回傳答案不再呼叫自己
- **Recursive case（遞迴情況）**：切分為較小子問題 → 呼叫自己解子問題 → 組合結果

> **原文引用（p.244）**
> "Every recursive function must have at least one base case. Otherwise, the recursive function will generate an infinite sequence of calls, thereby resulting in an error condition known as an infinite stack."

書中依序示範了四個經典遞迴定義（p.243–247）：

| 問題 | Base Case | Recursive Case | 備註 |
|---|---|---|---|
| **Factorial（階乘）** | $n = 1 \Rightarrow 1$ | $n \times \text{Fact}(n-1)$ | 單一基礎情況、線性展開（Fig. 7.27） |
| **GCD（歐幾里得演算法）** | $a \bmod b = 0 \Rightarrow b$ | $\text{GCD}(b, a \bmod b)$ | 參數嚴格縮小，無待完成運算（屬尾遞迴） |
| **Exponents（次方 $x^y$）** | $y = 0 \Rightarrow 1$ | $x \times \text{EXP}(x, y-1)$ | 每層返回後乘一次 $x$ |
| **Fibonacci Series（費氏數列）** | $n=0 \Rightarrow 0$；$n=1 \Rightarrow 1$ | $\text{FIB}(n-1) + \text{FIB}(n-2)$ | 拆成兩個子問題，因此**必須有兩個 Base Case** |

**要記住的觀點**：寫遞迴先定 Base Case 防「無限堆疊」，再確認每次遞迴呼叫都把問題規模嚴格縮向 Base Case。

---

## 重點 10：遞迴的三大分類與尾遞迴轉換

書中從三個維度將遞迴函式分類（p.247–248）：

1. **Direct vs. Indirect Recursion（直接 vs. 間接遞迴，Fig. 7.28–7.29）**：函式直接呼叫自己為直接遞迴；`Func1` 呼叫 `Func2`、`Func2` 再回頭呼叫 `Func1` 則為間接遞迴。
2. **Tail vs. Non-tail Recursion（尾遞迴 vs. 非尾遞迴，Fig. 7.30–7.31）**：
   - 若遞迴呼叫返回後**還有待完成運算（pending operation）**（例如 `n * Fact(n-1)` 返回後還要做乘法），就必須在系統堆疊留存每層資訊，堆疊用量與呼叫次數成正比，屬**非尾遞迴**。
   - 若返回後**沒有任何待完成運算**，直接把子呼叫結果原封不動回傳，則為**尾遞迴**，系統堆疊只需**常數空間**（與遞迴深度無關）。
   - **轉換技巧**：引入一個**輔助參數（auxiliary parameter）**累積中間結果，把原本的 pending operation 提前在呼叫前算完，並用輔助函式隱藏介面：

```c
// 非尾遞迴（Fig. 7.30）          // 尾遞迴轉換（Fig. 7.31，p.248）
int Fact(int n) {                 int Fact1(int n, int res) {
    if (n == 1) return 1;             if (n == 1) return res;
    return n * Fact(n - 1);           return Fact1(n - 1, n * res);
}                                 }
                                  int Fact(int n) { return Fact1(n, 1); }
```

> **原文引用（p.248）**
> "A non-tail recursive function can be converted into a tail-recursive function by using an auxiliary parameter as we did in case of the Factorial function. The auxiliary parameter is used to form the result. When we use such a parameter, the pending operation is incorporated into the auxiliary parameter so that the recursive call no longer has a pending operation."

3. **Linear vs. Tree Recursion（線性 vs. 樹狀遞迴，Fig. 7.32）**：
   - **線性遞迴**：待完成運算不會再觸發另一次遞迴呼叫（如 `Fact` 只做乘法）。
   - **樹狀（非線性）遞迴**：待完成運算還會再次呼叫自己（如 `Fibonacci(n-1) + Fibonacci(n-2)`），呼叫軌跡展開成一棵樹。

> **原文引用（p.248）**
> "In simple words, a recursive function is said to be linearly recursive when the pending operation (if any) does not make another recursive call to the function."

**要記住的觀點**：決定遞迴效能的關鍵在「有無 pending operation（是否尾遞迴）」與「每層呼叫幾次自己（線性還是樹狀）」；用累加器參數就能把常見的線性非尾遞迴改寫成尾遞迴。

---

## 重點 11：Tower of Hanoi（河內塔）與 Recursion vs. Iteration 取捨

### Tower of Hanoi（p.248–250）
將 $n$ 個大小遞減的圓盤從來源柱 `A` 搬到目標柱 `C`（輔助柱 `B`），大盤絕不可壓在小盤上。遞迴核心思想是「**只要會解 $n-1$ 盤，就能立刻解 $n$ 盤**」（Fig. 7.33–7.37）：

> **原文引用（p.248）**
> "The tower of Hanoi is one of the main applications of recursion. It says, ‘if you can solve n–1 cases, then you can easily solve the nth case’."

```c
void move(int n, char source, char dest, char spare) {
    if (n == 1) printf("\n Move from %c to %c", source, dest);
    else {
        move(n - 1, source, spare, dest);  // 1. 上方 n-1 盤：A → B（借 C）
        move(1, source, dest, spare);      // 2. 最大盤：A → C
        move(n - 1, spare, dest, source);  // 3. n-1 盤：B → C（借 A）
    }
}
```

### Recursion vs. Iteration（p.249–251）
兩者代表相反的解題方向，工程上存在「**開發維護成本 vs. 執行時間與記憶體開銷**」的權衡：

> **原文引用（p.249）**
> "Recursion is more of a top-down approach to problem solving in which the original problem is divided into smaller sub-problems. On the contrary, iteration follows a bottom-up approach that begins with what is known and then constructing the solution step by step."

- **遞迴優點**：程式更短更清晰、貼近數學遞迴式、天然契合分治（divide and conquer）策略。
- **遞迴缺點**：每次呼叫皆須將原參數、區域變數與返回位址壓入／彈出系統堆疊，**時間與記憶體開銷較高**；系統堆疊空間有限時難以支援過深遞迴；中途終止緩慢，搭配全域變數時更難除錯。

> **原文引用（p.250）**
> "To conclude, one must use recursion only to find solution to a problem for which no obvious iterative solution is known."

**要記住的觀點**：遞迴是自頂向下（top-down）的清晰表達，迭代是自底向上（bottom-up）的省空間實作；只有在迭代解法不明顯或結構本質遞迴時才優先選用遞迴。

---

## 本章總結（原書收尾）

本書第 7 章末 *Points to Remember*（p.251）濃縮出整章骨架：
1. **Stack 是 LIFO 線性結構**，所有增刪僅發生在 `TOP` 端；記憶體中可用**陣列**或**鏈結串列**實作（鏈結版空間 $O(n)$、操作 $O(1)$）。
2. **Multiple Stacks** 在單一陣列內同時管理多個堆疊以改善空間利用率。
3. **Infix、Prefix、Postfix** 是等價的算術表示法；後序運算子在後、前序運算子在前，利用堆疊即可由左至右線性求值後序式。
4. **遞迴函式**靠系統堆疊保存呼叫狀態，持續將問題縮小直到不需再呼叫自己的終止條件。

> **原文引用（p.251）**
> "A stack is a linear data structure in which elements are added and removed only from one end, which is called the top. Hence, a stack is called a LIFO (Last-In, First-Out) data structure as the element that is inserted last is the first one to be taken out."

---

## 精選習題／思考題

- **Review Question 3**（p.251）：比較用鏈結串列實作的堆疊與用陣列實作的堆疊有何差異。
- **Review Question 5 & 6**（p.251）：為何 Postfix / Prefix 表示式不需要括號？非遞迴程式又如何利用堆疊？
- **Review Question 7**（p.251）：什麼是 Multiple Stack？它解決了什麼問題？
- **Review Question 12**（p.252）：將 `10 + ((7 - 5) + 10) / 2` 轉為 Postfix 表示式並利用堆疊逐步求值。
- **Review Question 13**（p.252）：寫出函式將第一個堆疊的內容複製到第二個堆疊且**保持原有順序**（提示：利用一個暫存堆疊）。
- **Review Question 15**（p.252）：比較迭代函式與遞迴函式的差異，並說明各自適合在何種情境選用。

---

## 我的整理：本章帶走的 4 句話

1. **Stack 的全部本質就是 LIFO 與「暫緩與回溯」**：無論是系統呼叫堆疊、括號巢狀配對，還是運算子暫存，都在用單端進出維護精確的逆序恢復。
2. **陣列、鏈結、雙向共用是三種空間策略**：容量已知選陣列（最省額外空間）、容量未知選鏈結（頭插頭刪 $O(1)$）、雙堆疊相向成長則把單一陣列榨乾到 `topA == topB - 1`。
3. **算術求值兩步拆解最乾淨**：先用運算子堆疊把 Infix 轉成無括號的 Postfix（或透過「反轉→轉後序→反轉」得 Prefix），再用運算元堆疊一趟掃描求值，留意減除法的 `op1 / op2` 彈出順序。
4. **遞迴背後藏著系統堆疊的真實成本**：每個遞迴都必須有 Base Case；能透過累加參數改寫為尾遞迴（或直接迭代）的線性遞迴可大幅降低堆疊開銷，而河內塔這類結構化分治則是遞迴最能發揮清晰優勢的戰場。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.3 Arrays` + `Ch.6 Linked Lists` → **本章 `Ch.7 Stacks`** → `Ch.8 Queues` + `Ch.9 Trees（樹走訪與遞迴）` + `Ch.13 Graphs（DFS 深度優先搜尋）`
- **另一本書對應**：
  - [CLRS 第 10 章 Elementary Data Structures（10.1 Stacks）](../clrs/ch10-elementary-data-structures.md)：CLRS 以極精煉的偽代碼定義陣列版 Stack（`STACK-EMPTY`、`PUSH`、`POP`，並以習題帶出雙堆疊共用陣列），不展開算術表示式與遞迴專節；Thareja 則以大量圖解與 C 實作完整展開 Linked Stack、Polish Notations 與 Recursion。
  - [CLRS 第 4 章 Divide-and-Conquer](../clrs/ch04-divide-and-conquer.md)：對應本章 7.7.4 的遞迴思想，CLRS 進一步將其系統化為遞迴式求解（代入法、遞迴樹與 Master Theorem）。
- **本專案實作對應**：
  - [06-stack/README.md](../../06-stack/README.md)（動態擴容陣列版與鏈結串列版 Stack、`paren_balanced`、`infix_to_postfix`、`eval_postfix` 與 LeetCode 題解）
  - [02-recursion/README.md](../../02-recursion/README.md)（呼叫堆疊、階乘、尾遞迴、費氏數列與河內塔等遞迴 C 實作）
