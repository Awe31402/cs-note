# 第 4 章：Strings（字串）

> 對應原書 p.115–137（PDF p.129–151，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

繼第 3 章的整數陣列之後，本章進入文字處理的核心資料結構——**字串（Strings）**，回答的核心問題是：**在沒有內建字串型別的 C 語言中，文字如何以連續字元陣列表示、讀寫、組裝各種編輯與搜尋操作，以及多字串集合在記憶體中的代價為何？**

整章的骨架沿著四個層次展開：

1. **字串表示與 I/O（4.1）**：以 `'\0'` 結尾的字元陣列、ASCII 實存規則、宣告邊界陷阱，以及三組讀寫函式的取捨
2. **九大基礎字串操作（4.2）**：從長度、大小寫、串接、比較、反轉、擷取、插入、暴力模式比對，一路組合到刪除與取代
3. **字串陣列（4.3）**：以 2D 字元陣列存放多筆字串，直視固定寬度造成的記憶體浪費，並演練排序、字數統計與回文判定
4. **指標與字串（4.4）**：以字元指標走訪字串，以及函式參數 `const char *` 的唯讀保護語意

---

## 重點 1：C 字串的本質——以 `'\0'` 結尾的字元陣列與記憶體配置

在 C 語言中，**字串（string）就是以空字元 `'\0'`（null character）結尾的字元陣列（null-terminated character array）**。陣列名稱本身指向字串開頭；長度為 $n$ 的字串需要 **$n + 1$ 個連續記憶體位置**（最後 1 byte 保留給 `'\0'`），索引由 0 開始（p.115–116）。

> **原文引用（p.115）**
> "In C, a string is a null-terminated character array. This means that after the last character, a null character ('\0') is stored to signify the end of the character array."

記憶體裡實際存的不是字元外觀，而是對應的 **ASCII 編碼**（例如 `'H'` 存的是 `72`）：

> **原文引用（p.116）**
> "For simplicity, the figure shows that H is stored at memory location 1000 but in reality, the ASCII code of a character is stored in the memory and not the character itself. So, at address 1000, 72 will be stored as the ASCII code for H is 72."

書中特別釐清字元與字串的差異，以及宣告初始化的邊界規則（p.115–117）：
- **字元 vs. 字串（Fig. 4.1）**：`'H'` 是字元（佔 1 byte，無 `'\0'`）；`"H"` 是字串（佔 2 bytes：`H` + `\0`）；空字串 `""` 合法（佔 1 byte：`\0`），但 C **不允許空字元**。
- **三種合法宣告**：`char str[] = "HELLO";`（自動補 `'\0'`，佔 6 bytes）、`char str[] = {'H','E','L','L','O','\0'};`（手動補 `'\0'`）、`char str[10] = "HELLO";`（寫入 `HELLO\0` 後，**剩餘元素自動初始化為 NULL**）。一般寫 `char str[size];` 最多只能存 **`size - 1`** 個字元。
- **兩個經典陷阱**：
  1. `char str[5] = "HELLO";`：5 格全被字元塞滿，編譯器**不會自動附加 `'\0'`**（p.115）。
  2. `char str[3]; str = "HELLO";`：編譯錯誤——容量不足，且 C 不允許將陣列宣告與字串初始化拆開（p.117）。

（勘誤備註：原書 p.116 稱 `char str[] = "HELLO";` 宣告了「constant string」，嚴格來說在 C 裡它是可修改的字元陣列，僅以字串字面值做初始化。）

![C 字串記憶體配置與 '\0' 邊界對比](images/ch04-string-memory-layout.png)

**要記住的觀點**：永遠為 `'\0'` 多留 1 byte；沒有 `'\0'` 結尾的 `char` 陣列不是合法 C 字串。

---

## 重點 2：字串的輸入與輸出——三組函式的取捨與格式控制

原書 4.1.1 與 4.1.2（p.117–118）各列出三種讀寫字串的方法，核心差異在於**空白處理、是否自動補 `'\0'`，以及欄位對齊能力**：

| 方向 | 函式 | 行為與限制 | `'\0'` 處理 |
|---|---|---|---|
| 輸入（4.1.1） | `scanf("%s", str)` | 遇到空白即終止（輸入 `Hello World` 只讀到 `Hello`）；可加欄位寬度限制（多餘字元留於輸入緩衝區）；**不加 `&`** | 自動補 `'\0'` |
| 輸入（4.1.1） | `gets(str)` | 接收起始位址，可讀含空白的整行輸入 | 自動補 `'\0'` |
| 輸入（4.1.1） | 迴圈呼叫 `getchar()` / `getch()` / `getche()` | 逐字讀到指定終止字元（如 `'*'`）為止 | **必須手動補 `str[i] = '\0'`** |
| 輸出（4.1.2） | `printf("%s", str)` | 支援寬度與精度控制（見下方說明）；不加 `&` | 讀到 `'\0'` 停 |
| 輸出（4.1.2） | `puts(str)` | 簡易整串輸出 | 讀到 `'\0'` 停 |
| 輸出（4.1.2） | 迴圈呼叫 `putchar(str[i])` | 配合 `while(str[i] != '\0')` 逐字輸出 | 讀到 `'\0'` 停 |

> **原文引用（p.117）**
> "Although the syntax of using scanf() function is well known and easy to use, the main pitfall of using this function is that the function terminates as soon as it finds a blank space."

`printf` 的 **`%width.precision s`** 格式控制是 4.1.2 的考點（p.118）：
- **`printf("%5.3s", str)`**：最多印前 3 字元（precision 截斷），在 5 格欄位中**預設靠右對齊**。
- **`printf("%-5.3s", str)`**：負號改為**靠左對齊**。
- 若欄位寬度小於字串長度，仍會印出完整字串；若精度設為 0，則什麼都不印。

> **原文引用（p.118）**
> "The width specifies the minimum output field width. If the string is short, the extra space is either left padded or right padded. A negative width left pads short string rather than the default right justification. The precision specifies the maximum number of characters to be displayed, after which the string is truncated."

（實務備註：原書教學廣泛使用 `gets()`，但現代 C11 標準已因緩衝區溢位風險移除 `gets()`，實務應改用具長度上限的輸入方式。）

**要記住的觀點**：`scanf("%s")` 遇空白就停、`getchar()` 迴圈要自己補 `'\0'`，`printf` 則靠 `%±w.ps` 控制欄位寬度、左右對齊與截斷長度。

---

## 重點 3：基礎掃描操作——計算長度與大小寫轉換

C 字串沒有內建長度欄位，所有掃描型操作都從索引 `0` 出發，一路走到 `'\0'` 為止（p.118–120）：

1. **計算長度（Finding Length，Fig. 4.3）**：以索引 `I` 掃描 `while STR[I] != NULL` 遞增 `I`，跳出迴圈時 `LENGTH = I`。**空白字元也計入長度**，例如 `LENGTH("C PROGRAMMING IS FUN") = 20`。對應標準函式庫：`<string.h>` 的 `strlen(s1)`。

> **原文引用（p.118）**
> "The number of characters in a string constitutes the length of the string. For example, LENGTH("C PROGRAMMING IS FUN") will return 20. Note that even blank spaces are counted as characters in the string."

2. **大小寫轉換（Upper/Lower Case，Fig. 4.4）**：利用記憶體實存 ASCII 碼的特性，大小寫英文字母之間固定相差 **32**——小寫轉大寫減 32、大寫轉小寫加 32，其餘字元原樣複製，結尾補上 `'\0'`。對應標準函式庫：`<ctype.h>` 的 `toupper()` 與 `tolower()`。

> **原文引用（p.119）**
> "So, if we have to convert a lower case character into uppercase, we just need to subtract 32 from the ASCII value of the character. And if we have to convert an upper case character into lower case, we need to add 32 to the ASCII value of the character."

> **原書勘誤備註（p.119）**：原書正文誤將 ASCII 範圍寫成 `A–Z varies from 65 to 91` 與 `a–z ranges from 97 to 123`（標準 ASCII 中 `A–Z` 為 65–90、`a–z` 為 97–122，91 與 123 分別是 `'['` 與 `'{'`）；另 Fig. 4.4 印刷誤把 `'z'` 印成 `'2'`。

**要記住的觀點**：沒有長度欄位的代價是求長度必為線性掃描 $O(n)$，而字元轉換的底層本質就是對連續 ASCII 數值做算術偏移。

---

## 重點 4：字串串接（Appending）與字典序比較（Comparing）

這兩項操作分別對應 `<string.h>` 的 `strcat` 與 `strcmp`（p.120–123）：

1. **串接（Appending，Fig. 4.5）**：將來源字串 `S1` 接到目的字串 `S2` 尾端（結果 `S2 = S2 + S1`，`S1` 保持不變）。演算法分兩段掃描：
   - 第一段：索引 `I` 走完 `DEST_STR`，停在它原本的 `'\0'` 位置
   - 第二段：索引 `J` 走訪 `SOURCE_STR`，逐字寫入 `DEST_STR[I]` 並同步遞增 `I, J`，最後補上 `DEST_STR[I] = NULL`
   - 對應標準函式：`strcat(s1, s2)`（將 `s2` 接到 `s1` 後方）。

> **原文引用（p.120）**
> "Appending one string to another string involves copying the contents of the source string at the end of the destination string."

2. **比較（Comparing，Fig. 4.6）**：比較 `S1` 與 `S2` 會有三種結果——相等（`S1 == S2`）、`S1 > S2`（字典序 `S1` 在 `S2` 之後）、`S1 < S2`（字典序 `S1` 在 `S2` 之前）。對應標準函式：`strcmp(s1, s2)`。

> **原文引用（p.121）**
> "To compare the two strings, each and every character is compared from both the strings. If all the characters are the same, then the two strings are said to be equal."

> **原書勘誤備註（p.121–123）**：書中 Fig. 4.6 與 Programming Example 4 先判斷 `len1 == len2`，**只有在長度相等時才進迴圈逐字推進索引 `i`**；若兩字串長度不同，`i` 停留在 `0`，後續 `str1[i] > str2[i]` 只比到首字元（例如 `"cat"` 與 `"cats"` 會因首字元相同而漏判字典序大小）。

**要記住的觀點**：串接是「先找目的地結尾、再覆寫 `'\0'` 接上來源」；比較則必須從頭逐字比對直到第一個不同字元或任一方遇到 `'\0'`。

---

## 重點 5：就地反轉（Reversing）與回文判定（Palindrome）

**雙指標由兩端向中間夾逼**是本章最簡潔的線性技巧，同時解決反轉與回文兩個問題：

1. **字串反轉（Fig. 4.7，p.123–124）**：令 `I = 0`、`J = Length(STR) - 1`，當 `I < J` 時反覆交換 `STR[I]` 與 `STR[J]`，並令 `I++`、`J--`，不需要額外配置輸出陣列。書中註明函式庫有 `strrev(s1)`（註：屬舊式編譯器擴充，非 ISO C 標準）。

```text
I = 0; J = Length(STR) - 1
while I < J:
    SWAP(STR[I], STR[J])
    I = I + 1
    J = J - 1
```

> **原文引用（p.123）**
> "If S1 = "HELLO", then reverse of S1 = "OLLEH". To reverse a string, we just need to swap the first character with the last, second character with the second last character, and so on."

2. **回文判定（Programming Example 12，p.131–132）**：與反轉完全同構——先掃描得 `length`，讓 `i = 0`、`j = length - 1` 往中間走；只要 `str[i] == str[j]` 就繼續逼近，一旦不相等立刻 `break`。迴圈結束後若 `i >= j` 即為回文（`PALINDROME`，如 `"madam"`）。

**要記住的觀點**：反轉與回文共享同一套「頭尾雙指標夾逼」骨架，只需一次線性掃描與 $O(1)$ 額外空間。

---

## 重點 6：子字串擷取（Extracting）與指定位置插入（Inserting）

編輯文字最基本的兩個區塊操作，皆以新緩衝區承接結果（p.124–126）：

1. **擷取子字串（Fig. 4.8，p.124–125）**：例如 `SUBSTRING("Welcome to the world of programming", 15, 5) = world`。從起點 `I = M` 開始，條件為 `STR[I] != NULL and N > 0`，每複製一字元到 `SUBSTR[J]` 就遞增 `I, J` 並遞減 `N`，最後補 `SUBSTR[J] = NULL`。

> **原文引用（p.124）**
> "To extract a substring from a given string, we need the following three parameters:
> 1. the main string,
> 2. the position of the first character of the substring in the given string, and
> 3. the maximum number of characters/length of the substring."

2. **插入字串（Fig. 4.9，p.125–126）**：語法 `INSERT(text, position, string)`，例如 `INSERT("XYZXYZ", 3, "AAA") = "XYZAAAXYZ"`。用三個索引 `I`（主文）、`J`（新字串 `new_str`）、`K`（待插入字串 `Str`）掃描，到達 `I == pos` 時把整段 `Str` 寫進 `new_str`，其餘位置複製 `TEXT[I]`，最後補 `'\0'`。

> **原書勘誤備註（p.125–126）**：Fig. 4.9 與 Programming Example 7 寫成 `if (i == pos) { copy str } else { copy text[i] }; i++;`，這個 `else` 會導致在 `i == pos` 插入完 `str` 後**直接跳過 `text[pos]`**（例如 Example 7 在 `"newsman"` 的 `pos = 4` 插入 `"paper"`，程式實跑會漏掉 `'m'` 而得 `"newspapern"`，而非書上印的 `"newspaperman"`）。正確做法應在插入 `str` 後照常複製 `text[pos]`（不放在 `else` 裡）。

**要記住的觀點**：擷取要同時防範「到達 `'\0'`」與「已滿 `N` 字元」雙重終止條件；插入則要注意別把原位置 `pos` 的字元蓋掉或跳過。

---

## 重點 7：模式比對（Pattern Matching）——暴力滑動視窗 `INDEX`

**模式比對（Pattern Matching）** 負責找出樣式 `STR` 在主文 `TEXT` 中**第一次出現的起始位置**，例如 `INDEX("Welcome to the world of programming", "world") = 15`（p.126）。

核心邊界公式是 **`MAX = Length(TEXT) - Length(STR) + 1`**——一旦起始位置超過 `MAX - 1`，主文剩餘字元數已經比 `STR` 短，不可能再匹配。

> **原文引用（p.126）**
> "In this algorithm, MAX is initialized to length(TEXT) – Length(STR) + 1. For example, if a text contains 'Welcome To Programming' and the string contains 'World', in the main text, we will look for at the most 22 – 5 + 1 = 18 characters because after that there is no scope left for the string to be present in the text."

核心演算法骨架（整理自 Fig. 4.10，p.126；註：原書正文 p.126 說找不到回傳 `0`，但 Fig. 4.10 Step 7 實際設為 `-1`，且 0-based 內迴圈上界應為 `Length(STR) - 1`）：

```text
I = 0; MAX = Length(TEXT) - Length(STR) + 1
while I < MAX:
    for K = 0 to Length(STR) - 1:
        if STR[K] != TEXT[I + K]:
            break           // 失配，移至下一個起點 I + 1
    if all K matched:
        return INDEX = I
    I = I + 1
return INDEX = -1
```

書中以 `TEXT = "WELCOME TO THE WORLD"`、`STRING = "COME"` 逐步走訪：第 1～3 輪分別比 `WELC`、`ELCO`、`LCOM`，都在首字元就失配並右移一格；直到第 4 輪（`I = 3`）4 字元全吻合（p.127）。這套雙層迴圈暴力比對是後續刪除與取代的基礎元件。

![暴力模式比對 INDEX 與 REPLACE 組合流程](images/ch04-pattern-matching.png)

**要記住的觀點**：暴力比對的起點只需掃到 `n - m`（共 `n - m + 1` 個位置），外層滑動起點、內層逐字比對且遇失配即提前中斷。

---

## 重點 8：刪除子字串（Deleting）與模式取代（Replacing）的組合設計

有了前幾個基礎原語，刪除與取代變得極為模組化（p.127–129）：

1. **刪除（Deletion，Fig. 4.11，p.127–128）**：`DELETE(text, position, length)`，例如 `DELETE("ABCDXXXABCD", 4, 3) = "ABCDABCD"`。掃描 `TEXT` 複製到 `NEW_STR`；當 `I == M` 時，以內迴圈單純把 `I` 往前跳過 `N` 格，再繼續複製後續字元。Programming Example 8 更結合了模式比對，直接搜尋指定子字串並跳過它（註：Example 8 程式碼尾端變數名誤把宣告的 `new_text` 寫成 `new_str`）。
2. **取代（Replacement，Fig. 4.12，p.128–129）**：`REPLACE(text, P1, P2)` 直接組合三個既有操作——**先找、再刪、後插**：
   - `Step 1: POS = INDEX(TEXT, P1)`
   - `Step 2: TEXT = DELETE(TEXT, POS, LENGTH(P1))`
   - `Step 3: INSERT(TEXT, POS, P2)`
   - 若 `P1` 未出現則字串維持不變（勘誤：p.128 第二範例 `("AAABBBCCC", "X", "YYY") = AAABBBCC` 誤漏最後一個 `C`）。

> **原文引用（p.128）**
> "The algorithm is very simple, where we first find the position POS, at which the pattern occurs in the text, then delete the existing pattern from that position and insert a new pattern there."

**4.2 節九大字串操作與原書對照表**：

| 操作（4.2 節） | 原書範例／語法 | 對應原書提及函式庫 |
|---|---|---|
| Length（長度） | `LENGTH("C PROGRAMMING IS FUN") = 20` | `strlen()`（`string.h`） |
| Upper/Lower（大小寫） | ASCII `±32` | `toupper()` / `tolower()`（`ctype.h`） |
| Appending（串接） | `S2 = S2 + S1` | `strcat()`（`string.h`） |
| Comparing（比較） | `S1 == S2` / `>` / `<` | `strcmp()`（`string.h`） |
| Reversing（反轉） | `"HELLO"` → `"OLLEH"` | `strrev()`（原書列於 `string.h`，非標準） |
| Substring（擷取） | `SUBSTRING(str, 15, 5)` | 自實作（Fig. 4.8） |
| Inserting（插入） | `INSERT("XYZXYZ", 3, "AAA")` | 自實作（Fig. 4.9） |
| Pattern Matching（比對） | `INDEX(TEXT, STR)` | 自實作（Fig. 4.10） |
| Deleting / Replacing（刪／取代） | `DELETE(t, pos, len)` / `REPLACE(t, P1, P2)` | 自實作（Fig. 4.11–4.12） |

**要記住的觀點**：高階字串編輯（`REPLACE`）可拆解成 `INDEX` + `DELETE` + `INSERT` 的管線組合，把複雜度隔離在基礎原語裡。

---

## 重點 9：字串陣列（Arrays of Strings）——2D 字元陣列與空間浪費

當需要存放多筆字串（例如全班 20 位學生姓名）時，可用 **2D 字元陣列（array of strings）** 宣告：`char names[20][30];`（p.129）。

> **原文引用（p.129）**
> "Here, the first index will specify how many strings are needed and the second index will specify the length of every individual string."

但矩形 2D 陣列有一個顯著的空間代價。以原書 Fig. 4.13 的 `char name[5][10] = {"Ram", "Mohan", "Shyam", "Hari", "Gopal"};` 為例：總共配置 `5 × 10 = 50 bytes`，但 5 個字串加上各自的 `'\0'` 實際只佔 `4 + 6 + 6 + 5 + 6 = 27 bytes`，將近一半記憶體閒置浪費：

> **原文引用（p.130）**
> "By declaring the array names, we allocate 50 bytes. But the actual memory occupied is 27 bytes. Thus, we see that about half of the memory allocated is wasted."

處理字串陣列時，只要對第一維索引 `I` 跑迴圈即可逐一存取每條字串 `NAMES[I]`（Fig. 4.14，p.130）。書中展示了兩個實戰應用：
- **姓名排序（Example 10，p.130）**：在 `names[5][10]` 上做氣泡排序，用 `strcmp(names[j], names[j+1]) > 0` 判斷字典序，並以 `strcpy` 透過暫存陣列 `temp[10]` 交換整條字串。
- **多行文字統計（Example 11，p.130–131）**：逐字讀到 `'*'` 結束，單趟掃描同時統計字元數、空白分隔的字數與換行數。

**要記住的觀點**：2D 字元陣列 `char a[M][N]` 實作直覺且記憶體連續，但每列都得按最長字串預留寬度 `N`，在字串長短不一的場景會浪費大量空間。

---

## 重點 10：指標與字串（Pointers and Strings）與 `const` 介面設計

4.4 節（p.132–134）把字串與指標銜接起來：陣列名稱 `str` 本身代表首元素位址 `&str[0]`，因此宣告 `char *pstr = str;` 後，可直接用 `*pstr != '\0'` 與 `pstr++` 走訪整條字串，也能直接把 `pstr` 傳給 `puts(pstr)`。

> **原文引用（p.133）**
> "The parameter passed to puts() is a pointer which is nothing but the address to which it points to or simply an address. Thus, writing puts(str) means passing the address of str[0]. Similarly when we write puts(pstr); we are passing the same address, because we have written pstr = str;."

書中同時透過 `puts` 的函式原型點出 C 字串 API 的關鍵設計習慣（p.133）：

```c
int puts(const char *s);
```

- **`const` 修飾詞的意義**：向呼叫端保證該函式**不會修改**指標所指向的來源字串內容，只讀取位址上的資料。
- 書末以兩個指標範例（Example 13 字串複製、Example 14 字串串接，p.133–134）示範雙指標 `*pcopy_str = *pstr; pstr++, pcopy_str++;` 推進直到 `'\0'` 再補上 `*pcopy_str = '\0'`。

> **原書勘誤備註（p.134）**：Examples 13 與 14 在寫入 `*pcopy_str = '\0';` 之後，未先將 `pcopy_str` 重設回 `copy_str` 起點就執行 `while (*pcopy_str != '\0')` 列印，實際執行會因指標已停在 `'\0'` 而輸出空白（應先加 `pcopy_str = copy_str;`）。

**要記住的觀點**：傳遞字串給函式本質上是傳遞首字元位址；不應修改來源內容的字串介面，一律加上 `const char *` 標明契約。

---

## 本章總結（原書收尾）

原書第 4 章末 *Points to Remember*（p.135）收斂出五條主幹：
1. 字串是**以 `'\0'` 結尾的字元陣列**，字元存放於連續記憶體位址，索引由 0 開始。
2. 讀入字串三法為 `scanf()`（遇空白即停）、`gets()`（自動補 `'\0'`）與反覆 `getchar()`；輸出三法為 `printf()`、`puts()` 與反覆 `putchar()`。
3. C 標準函式庫（主要於 `string.h`）提供大量預定義字串操作函式，也可自行實作相同邏輯（最基礎的是計算長度）。
4. 字串名稱本身即為指向首字元的指標。
5. 字串陣列 `char strings[20][30]` 的第一維表字串個數、第二維表每條字串最大長度。

> **原文引用（p.135）**
> "C standard library supports a number of pre-defined functions for manipulating strings or changing the contents of strings. Many of these functions are defined in the header file string.h."

---

## 精選習題／思考題

- **Review Question 17 & 18**（p.135）：比較「字元 vs. 字串」與「字元陣列 vs. 字串」的本質差異。（檢驗 `'\0'` 與空間計算觀念）
- **Review Question 6 & 7**（p.135）：列出 `"ABCD"` 所有可能的子字串，並寫出模式比對（Pattern Matching）的演算法。
- **Programming Exercise 10 & 11**（p.136）：找出子字串在主文中**最後一次出現**的位置；以及將 `"HAPPY BIRTHDAY TO YOU"` 以單字為單位反轉輸出為 `"YOU TO BIRTHDAY HAPPY"`。
- **Programming Exercise 29 & 30**（p.136）：在已按字母序排列的 2D 字串陣列 `STUD[][]` 中，實作「插入新姓名」與「刪除指定姓名」並維持有序。
- **MCQ 1, 2, 6 & True/False 14**（p.136–137）：手算 `Insert("XXXYYYZZZ", 1, "PPP")`、`Delete("XXXYYYZZZ", 4, 3)`、`Replace("XXXYYYZZZ", "XY", "AB")` 的結果，並判斷 `strcmp("and", "ant")` 的正負號。

---

## 我的整理：本章帶走的 4 句話

1. **C 字串沒有中繼資料，只有哨兵 `'\0'`**：長度為 $n$ 的字串必佔 $n+1$ bytes，忘記留空給 `'\0'` 是所有字串越界錯誤的源頭。
2. **九大操作可以層層組合**：掃描（長度、大小寫、比較、串接）與雙指標（反轉、回文）打底，暴力比對 `INDEX` 加上 `DELETE` 與 `INSERT` 即可組裝出 `REPLACE`。
3. **2D 字元陣列用空間換簡單**：`char names[M][N]` 讓多字串存取像表格一樣直覺，代價是短字串浪費大量尾端欄位（書中範例浪費近半空間）。
4. **字串傳參就是傳指標，唯讀就加 `const`**：陣列名稱即首字元位址，透過指標移動走訪時別忘了保留起點位址，且唯讀函式原型應採 `const char *`。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.1 Introduction to C](ch01-introduction-to-c.md) + [Ch.3 Arrays](ch03-arrays.md) → **本章 `Ch.4 Strings`** → [Ch.5 Structures and Unions](ch05-structures-and-unions.md) / [Ch.16 Files](ch16-files.md)（文字處理與檔案 I/O）
- **另一本書對應**：[CLRS 第 32 章 String Matching](../clrs/ch32-string-matching.md)
  - **關鍵差異**：CLRS 沒有 C 語言字串資料結構基礎章，直接從本章 4.2 節的暴力模式比對出發，進一步推導 Rabin-Karp、有限自動機與 KMP 等進階字串比對演算法；Thareja 本章則專注 C 字串的記憶體配置、I/O、基礎編輯操作與 2D 字串陣列。
- **本專案實作對應**：[04-string/README.md](../../04-string/README.md)（C 實作長度、比較、反轉、轉大寫、安全複製 `s_copy`、暴力子字串搜尋 `s_index`、擷取／插入／刪除與 `s_atoi`，附單元測試與 5 題字串 LeetCode；進階線性比對 KMP 另見 [30-kmp/README.md](../../30-kmp/README.md)）
