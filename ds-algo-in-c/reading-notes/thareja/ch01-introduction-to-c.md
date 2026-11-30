# 第 1 章：Introduction to C（C 語言導論）

> 對應原書 p.1–42（PDF p.15–56，換算：`PDF 頁 = 書頁 + 14`）｜**精簡版**

## 這章在幹嘛

這章是整本《Data Structures Using C》的**C 語言快速複習與約定基準**，目標是在進入資料結構之前，先統一全書會反覆用到的語法、型別、流程控制、函式呼叫與指標模型。對已熟悉 C 的讀者而言，本章重點不在從頭學語法，而在掌握**本書的環境假設**（如 16-bit 平台字寬與舊式標頭檔），以及直接銜接後續鏈結串列、樹與圖的核心機制：**Call by Reference、指標算術優先序、`NULL`、`void *` 與雙重指標**。

整章骨架分成五塊：程式結構與基本型別（1.1–1.4）→ I/O、運算子優先序與型別轉換（1.5–1.8）→ 流程控制（1.9）→ 函式與參數傳遞（1.10）→ 指標與常見錯誤（1.11）。

---

## 重點 1：程式結構、詞彙規則與基本型別（1.1–1.4）

C 由 Dennis Ritchie 於 1970 年代初在 Bell Laboratories 開發，原為撰寫系統軟體而生，最大優勢是可攜性高。C 程式由一或多個函式構成，執行固定從 `main()` 開始，回傳 `0` 向作業系統表示無誤結束。

- **識別字（Identifier）與保留字（Keyword）**：程式中每個字不是識別字就是保留字。識別字區分大小寫、不可含連續雙底線、應避免以底線開頭（以免與標準庫衝突），編譯器僅辨識前 **31 個字元**；Table 1.1（p.2）列出 **32 個小寫 ANSI C 保留字**。
- **四種基本型別與四種修飾字**：基本型別為 `char`、`int`、`float`、`double`，搭配符號修飾字（`signed`、`unsigned`，預設為 `signed`）與大小修飾字（`short`、`long`）；宣告中省略基本型別時預設為 `int`（如 `long var;`）。
- **變數與常數**：變數分為數值（numeric）與字元（character），須先宣告後使用且建議貼近首次使用處；常數以 `const` 修飾並在宣告時給值，避免被誤改。

> **原文引用（p.3）**
> "The answer is that in the memory, characters are stored in their ASCII codes. For example, the character 'A' has the ASCII code of 65. In memory we will not store 'A' but 65 (in binary number format)."

> **本書平台約定提醒**：Table 1.2–1.3（p.3）與 p.14 `sizeof` 範例均以 **16-bit 編譯環境（Turbo C）** 為準，列出 `int` 佔 2 bytes（`-32768` 至 `32767`）、`long double` 佔 10 bytes，且 1.5 節（p.6）並列了非標準標頭檔 `conio.h` 與 `alloc.h`；作者於 p.34 另註 32-bit 系統上 `int` 為 4 bytes。

**要記住的觀點**：本章奠定全書的 C89／傳統編譯器基線——讀後續章節遇到 `int` 佔 2 bytes、`clrscr()` 或 `<alloc.h>` 時，皆源於此一平台設定。

---

## 重點 2：格式化 I/O、運算子優先序與型別轉換（1.5–1.8）

- **標準 I/O（1.6）**：
  - `scanf("control string", arg1, ...)` 格式原型為 `%[*][width][modifier]type`，`*` 可抑制賦值（讀入但丟棄），回傳成功掃描並存入的欄位數；讀取字串時不加 `&`。
  - `printf("control string", arg1, ...)` 格式原型為 `%[flags][width][.precision][modifier]type`（`flags` 支援 `-`、`+`、`#`、`0`）；實參不足時結果不可預測，多餘參數則被忽略。
- **十大類運算子與關鍵規則（1.7，Table 1.15）**：涵蓋算術、關係、相等、邏輯、一元、三元條件（`?:`）、位元、指定、逗號與 `sizeof`。幾條易錯規則：
  - `%` 僅適用整數，餘數符號永遠跟隨被除數（如 `-16 % 3 = -1`、`16 % -3 = 1`）；整數除法捨去餘數。（*勘誤註*：p.9 原書印 `-9/4 = -3` 與同頁餘數規則不一致；p.14 Table 1.14 亦將 `%=` 誤印為 `\=`。）
  - 位元左移 `x << y` 相當於乘以 $2^y$；非負或無號數右移 `x >> y` 相當於除以 $2^y$。
  - **優先序階層**：`() [] . ->` → 後置 `++ --` → 前置一元（`+ - ! ~ (type) * & sizeof`）→ 算術 → 位移 → 關係 `< <= > >=` → 相等 `== !=` → 位元 `& ^ |` → 邏輯 `&& ||` → 三元 `?:` → 指定（右結合）→ 逗號 `,`（**全體最低優先序**，由左至右求值並回傳最右值）。（*勘誤註*：p.15 Table 1.15 將後置 `++`/`--` 結合性誤標為 `right-to-left`。）
- **隱式轉換 vs. 顯式強制轉型（1.8）**：混合型別運算時，系統自動依階層 `char → short → int → long → float → double` 由低往高提升（Type Conversion）；強制轉型（Typecasting，如 `(int)salary`）則由程式設計師明示，浮點轉整數會直接截斷小數造成資料遺失。

> **原文引用（p.16）**
> "Type conversion or typecasting of variables refers to changing a variable of one data type into another. While type conversion is done implicitly, casting has to be done explicitly by the programmer."

**要記住的觀點**：優先序最常踩坑的是關係高於相等、後置遞增高於解參考、逗號最低；強制轉型由浮點轉整數會無條件截斷小數。

---

## 重點 3：流程控制——分支、迴圈與跳轉（1.9）

預設程式由上而下循序執行，流程控制敘述將其擴展為三大類：

> **原文引用（p.17）**
> "There are three types of control statements: decision control (branching), iterative (looping), and jump statements. While branching means deciding what actions have to be taken, looping, on the other hand, decides how many times the action has to be taken. Jump statements transfer control from one point to another point."

- **決策控制（1.9.1）**：包含 `if`、`if–else`、`if–else–if` 與多路分支 `switch–case`。當單一**整數型別變數**（含 `char`）須比對多個離散值時，`switch–case` 較長串 `if–else–if` 更易讀且執行更快；每個 `case` 尾端缺 `break` 會貫穿（fall-through）至後續分支，建議一律保留 `default` 處理意外值。
- **迭代迴圈（1.9.2）**：`while` 先測條件再執行；`do–while` 後測條件、**保證至少執行一次**（常用於選單驅動程式，缺點是輸入非法值仍會進迴圈一次）；`for(init; cond; update)` 三段皆可留空但須保留分號，條件留空即視為恆真。
- **跳轉控制（1.9.3）**：`break` 立即終止**最近一層**迴圈或 `switch`；`continue` 跳過本輪剩餘敘述——在 `while`/`do–while` 跳往條件測試，在 `for` 則先跳往**迴圈變數更新**敘述。

**要記住的觀點**：`switch` 靠 `break` 防貫穿、`do–while` 適合選單但必跑一次、`continue` 在 `for` 中會先執行更新段。

---

## 重點 4：函式模組化與參數傳遞（1.10）

函式將大型程式切分為可獨立撰寫、測試與重用的「黑箱（black box）」。**函式宣告（Declaration）** 置於呼叫之前，讓編譯器驗證參數數量、型別與回傳值；**函式定義（Definition）** 含 header 與 body，此時編譯器才為函式配置記憶體空間。`void` 作回傳型別代表不回傳值，作參數列代表不接受參數。

參數傳遞分為兩種機制（1.10.3，p.31–34）：

| 傳遞方式 | 傳入內容 | 對呼叫端原變數的影響 | 優點 | 缺點 |
|---|---|---|---|---|
| **Call by Value**（傳值） | 變數值（複本） | 無影響（僅改複本） | 可直接傳常值或表達式；保護原值 | 複製耗額外記憶體與時間 |
| **Call by Reference**（傳址，本書以指標參數 `int *` 實作） | 變數記憶體位址（`&x`） | 直接改寫原變數 | 免複製、省時空；**可透過參數回傳多個結果** | 函式內誤改會直接覆寫原資料 |

> **原文引用（p.33）**
> "A function can return only one value. In case we need to return multiple values, we can pass those arguments by reference, so that the modified values are visible in the calling function."

**要記住的觀點**：C 函式單次只能 `return` 一個值，凡須原地修改資料或同時回傳多項結果（後續更新鏈結串列 `head` 或樹根時極常見），都仰賴傳址機制。

---

## 重點 5：指標核心模型、特殊指標與常見陷阱（1.11）

每個變數都綁定兩個屬性：**lvalue（記憶體位址）** 與 **rvalue（儲存的值）**。`&` 取出 lvalue，一元 `*` 進行解參考（dereference）取得該位址的 rvalue（故 `*(&num)` 等價於 `num`）。不論指向 `int`、`char` 或 `float`，指標變數本身佔用的位元組數依平台固定。指標是建構動態記憶體配置、鏈結串列、樹與圖的核心工具。

> **原文引用（p.34）**
> "Actually pointers are nothing but memory addresses. A pointer is a variable that contains the memory location of another variable. Therefore, a pointer is a variable that represents the location of a data item, such as a variable or an array element."

![C 指標記憶體模型：lvalue / rvalue、雙重指標與參數傳遞](images/ch01-pointers-memory-model.png)

- **指標算術與優先序陷阱（1.11.2）**：支援指標加減整數、指標相減與大小比較。因後置 `++`/`--` 優先序高於 `*`，**`*ptr++` 等價於 `*(ptr++)`**（先移動指標而非遞增所指的值）；欲將目標值加 1 必須寫成 `(*ptr)++`。
- **Null Pointer（空指標，1.11.3）**：以 `<stdio.h>`／`<stdlib.h>`／`<string.h>` 定義的巨集 `NULL`（通常為 `0`）表示不指向任何有效位址，常作函式失敗回傳值或結構終點。
- **Generic Pointer（通用指標 `void *`，1.11.4）**：可指向任意型別變數，但無法直接解參考，使用前須強制轉型（如 `*(int*)gp`）。作者建議非必要勿用，因會繞過編譯器型別檢查。

> **原文引用（p.37）**
> "In C, since you cannot have a variable of type void, the void pointer will therefore not point to any data and, thus, cannot be dereferenced. You need to cast a void pointer to another kind of pointer before using it."

- **Pointer to Pointers（多層指標，1.11.5）**：每增一層間接參考就多一個 `*`（如 `int **ppx = &px;`，以 `**ppx` 取得原值 `x`）。
- **三大常見指標錯誤（1.11.6）**：（1）解參考未初始化指標 `*px = 20`（覆寫未知記憶體）；（2）漏寫取址運算子 `px = x`（應為 `px = &x`）；（3）比較位址而非比較值 `if (px < py)`（應為 `if (*px < *py)`）。

**要記住的觀點**：寫 C 資料結構時，牢記 `(*ptr)++` 與 `*ptr++` 的差別、`void *` 須先轉型、`NULL` 保護與「指標初始化」四條底線，就能避開絕大多數記憶體錯誤。

---

## 本章總結（原書收尾）

本書第 1 章末 *Points to Remember*（p.38–39）重申 C 語言的結構主軸：程式由一或多個函式構成並由 `main()` 啟動；資料型別、運算子優先序、隱式／顯式轉型與三類流程控制共同定義程式行為；函式依需求選用傳值或傳址；而指標（含 `NULL`、`void *` 與多層指標）則是連結記憶體位址與後續動態資料結構的關鍵橋樑。

> **原文引用（p.39）**
> "Every C program contains a main() function which is the starting point of the program. It is the function that is called by the operating system when the user runs the program."

---

## 精選習題／思考題

- **Review Question 2, 18 & 19**（p.40）：區分宣告（declaration）與定義（definition），並說明為何函式宣告須置於使用前，以及何時為函式配置記憶體（對照 MCQ 12，p.41）。
- **Review Question 13**（p.40）：比較隱式型別轉換（type conversion）與顯式強制轉型（typecasting）的差異與潛在資料遺失。
- **Review Question 21**（p.40）：比較 call by value 與 call by reference 的運作差異與取捨。
- **Review Question 23 & 24**（p.40）：說明 null pointer 與 generic（`void`）pointer 的差別，以及通用指標使用前的限制。
- **True or False 23 & 24**（p.42）：驗證 `&` 取得變數 lvalue，以及一元遞增／遞減運算子優先序高於解參考 `*`（對照 `*ptr++` 與 `(*ptr)++`）。

---

## 我的整理：本章帶走的 4 句話

1. **看懂原書先對齊平台假設**：Thareja 以傳統 16-bit C 環境為例（`int` 2 bytes、含 `conio.h`），閱讀後續記憶體位址算術時心裡要有數。
2. **優先序與轉型是隱形 Bug 溫床**：逗號優先序最低、關係高於相等、後置 `++` 高於 `*`（`(*ptr)++` 才加值），浮點強制轉整數直接截斷小數。
3. **傳值保安全，傳址換效能與多回傳值**：C 函式只能回傳單一值，跨函式改動原變數或回傳多個結果全靠傳遞位址（指標參數）。
4. **指標四件套打通後續所有動態結構**：理解 lvalue／rvalue、`NULL` 終止標記、`void *` 須先轉型、以及 `**ppx` 雙重指標，就備齊了進入鏈結串列與樹的前置工具。

---

## 知識樹定位與對應

- **知識樹位置**：`本書起點（無前置章節）` → **本章 `Ch.1 Introduction to C`** → [Ch.2 Introduction to Data Structures and Algorithms](ch02-intro-ds-algo.md)、[Ch.3 Arrays](ch03-arrays.md)、[Ch.5 Structures and Unions](ch05-structures-and-unions.md)、[Ch.6 Linked Lists](ch06-linked-lists.md)、[Appendices（Appendix A：記憶體配置）](appendices.md)
- **另一本書對應**：CLRS 無對應章節（CLRS 使用與語言無關的偽代碼，不介紹 C 語言基礎語法）。
- **本專案實作對應**：本專案未實作（C 基礎語法背景）。
