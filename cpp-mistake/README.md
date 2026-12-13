# 100 C++ Mistakes and How to Avoid Them 導讀筆記

《*100 C++ Mistakes and How to Avoid Them*》（Rich Yonts，Manning，2025）繁體中文導讀。一個 Mistake 一篇，另加 Ch1 導論與 5 篇理論篇，共 **106 篇**。每篇講清楚：為什麼錯、錯誤長什麼樣、怎麼改，範例都在本機實際編譯執行過。

> 目前進度：**106 / 106 篇，全部完成**（每篇都跑過 `scripts/check_note.py`：引文逐字對原書、連結都存在）
>
> 寫法規範見 [`notes/BRIEF.md`](notes/BRIEF.md)（母本：`../running-linux-kernel/notes/BRIEF.md`）。

---

## 怎麼讀

| 你想做什麼 | 從哪裡開始 |
| --- | --- |
| 把舊 C++ 改成 Modern C++（move、智慧指標、`auto`、structured binding） | Part 1：Ch2–Ch4（Mistake 1–25） |
| 改掉從 C 帶來的習慣（巨集、`NULL`、C cast、`malloc`、`printf`） | Part 2：Ch5–Ch6（Mistake 26–43） |
| 學會設計類別（class invariant、big 3/5、繼承、複製語意） | Part 3：Ch7–Ch9（Mistake 44–73） |
| 例外與資源管理（RAII、建構子／解構子丟例外） | Ch10（Mistake 74–81） |
| 函式與一般寫法（Ch11–Ch12，含 Mistake 100 編譯器警告） | Ch11–Ch12（Mistake 82–100） |

---

## 筆記長什麼樣

| 區塊 | 內容 |
| --- | --- |
| **開頭（為什麼）** | 1~3 句：不這樣做會怎樣，不放 code |
| **1. 基本概念** | 讀懂這個 Mistake 需要的語言概念，同類 ≥ 4 個用表格 |
| **2. 錯誤長什麼樣** | 自繪圖（物件佈局 SVG 或 PlantUML）＋辨識特徵＋相關語言規則地圖 |
| **3. 判斷與修正流程** | code review 時的縮排決策樹，編號對應第 4 節 |
| **4. 詳細分析** | 照原書 Problem → Analysis → Solution，每節附英文原文＋出處；再加本機實測輸出 |
| **5. 名詞表** | 中英術語對照 |
| **6. 重點整理** | 原書 Recommendations 全收＋See also 連結＋「所以呢」 |

---

# 目錄

分工：`claude` 第 1–5、7 章，並校對第 6 章；`antigravity` 第 6、8–12 章，以及第 7 章的程式碼和圖。

### 第 1 章：C++: With great power comes great responsibility

- [x] [Ch1 導論](notes/ch01/1-intro.md)

## Part 1. Modern C++

### 第 2 章：Better modern C++: Classes and types

- [x] [Mistake 1：Failing to use move semantics](notes/ch02/m001-failing-to-use-move-semantics.md)（§2.1）
- [x] [Mistake 2：Using empty exception specifications](notes/ch02/m002-using-empty-exception-specifications.md)（§2.2）
- [x] [Mistake 3：Not using override on derived virtual functions](notes/ch02/m003-not-using-override-on-derived-virtual-functions.md)（§2.3）
- [x] [Mistake 4：Writing simple or hiding unwanted supplied class members](notes/ch02/m004-writing-simple-or-hiding-unwanted-supplied-class.md)（§2.4）
- [x] [Mistake 5：Not using in-class initializers](notes/ch02/m005-not-using-in-class-initializers.md)（§2.5）
- [x] [Mistake 6：Overusing index-based loops](notes/ch02/m006-overusing-index-based-loops.md)（§2.6）
- [x] [Mistake 7：Failing to use nullptr](notes/ch02/m007-failing-to-use-nullptr.md)（§2.7）
- [x] [Mistake 8：Not using unique_ptrs for exclusive ownership](notes/ch02/m008-not-using-uniqueptrs-for-exclusive-ownership.md)（§2.8）
- [x] [Mistake 9：Not using shared_ptrs for shared ownership](notes/ch02/m009-not-using-sharedptrs-for-shared-ownership.md)（§2.9）

### 第 3 章：Better modern C++: General programming

- [x] [Mistake 10：Failing to use if with initialization](notes/ch03/m010-failing-to-use-if-with-initialization.md)（§3.1）
- [x] [Mistake 11：Not using type inference for variables](notes/ch03/m011-not-using-type-inference-for-variables.md)（§3.2）
- [x] [Mistake 12：Using typedef](notes/ch03/m012-using-typedef.md)（§3.3）
- [x] [Mistake 13：Writing common algorithms](notes/ch03/m013-writing-common-algorithms.md)（§3.4）
- [x] [Mistake 14：Not using uniform initialization](notes/ch03/m014-not-using-uniform-initialization.md)（§3.5）
- [x] [Mistake 15：Failing to use emplacement](notes/ch03/m015-failing-to-use-emplacement.md)（§3.6）
- [x] [Mistake 16：Failing to use tuples](notes/ch03/m016-failing-to-use-tuples.md)（§3.7）
- [x] [Mistake 17：Not using structured binding](notes/ch03/m017-not-using-structured-binding.md)（§3.8）

### 第 4 章：Better modern C++: Additional topics

- [x] [Mistake 18：Not using variadic templates](notes/ch04/m018-not-using-variadic-templates.md)（§4.1）
- [x] [Mistake 19：Using global namespace enums](notes/ch04/m019-using-global-namespace-enums.md)（§4.2）
- [x] [Mistake 20：Not using new formatting functionality](notes/ch04/m020-not-using-new-formatting-functionality.md)（§4.3）
- [x] [Mistake 21：Not using ranges with containers](notes/ch04/m021-not-using-ranges-with-containers.md)（§4.4）
- [x] [Mistake 22：Writing nonportable filesystem code](notes/ch04/m022-writing-nonportable-filesystem-code.md)（§4.5）
- [x] [Mistake 23：Writing excessive standalone functions](notes/ch04/m023-writing-excessive-standalone-functions.md)（§4.6）
- [x] [Mistake 24：Using awkward constants](notes/ch04/m024-using-awkward-constants.md)（§4.7）
- [x] [Mistake 25：Writing pattern-matching code](notes/ch04/m025-writing-pattern-matching-code.md)（§4.8）

## Part 2. Transitional C++

### 第 5 章：C idioms

- [x] [Mistake 26：Always declaring variables at the top of a function](notes/ch05/m026-always-declaring-variables-at-the-top-of.md)（§5.1）
- [x] [Mistake 27：Depending on macros](notes/ch05/m027-depending-on-macros.md)（§5.2）
- [x] [Mistake 28：Misunderstanding NULL](notes/ch05/m028-misunderstanding-null.md)（§5.3）
- [x] [Mistake 29：Accessing disk files using FILE](notes/ch05/m029-accessing-disk-files-using-file.md)（§5.4）
- [x] [Mistake 30：Using integers for Boolean values](notes/ch05/m030-using-integers-for-boolean-values.md)（§5.5）
- [x] [Mistake 31：Using C-style casts](notes/ch05/m031-using-c-style-casts.md)（§5.6）
- [x] [Mistake 32：Converting text with atoi](notes/ch05/m032-converting-text-with-atoi.md)（§5.7）
- [x] [Mistake 33：Using C-style strings](notes/ch05/m033-using-c-style-strings.md)（§5.8）
- [x] [Mistake 34：Calling the exit function](notes/ch05/m034-calling-the-exit-function.md)（§5.9）
- [x] [Mistake 35：Preferring arrays to vectors](notes/ch05/m035-preferring-arrays-to-vectors.md)（§5.10）

### 第 6 章：Better premodern C++

- [x] [Mistake 36：Input and output using scanf and printf](notes/ch06/m036-input-and-output-using-scanf-and-printf.md)（§6.1）
- [x] [Mistake 37：Overusing endl](notes/ch06/m037-overusing-endl.md)（§6.2）
- [x] [Mistake 38：Dynamic allocation with malloc and free](notes/ch06/m038-dynamic-allocation-with-malloc-and-free.md)（§6.3）
- [x] [Mistake 39：Using unions for type conversion](notes/ch06/m039-using-unions-for-type-conversion.md)（§6.4）
- [x] [Mistake 40：Using varargs for variable parameter lists](notes/ch06/m040-using-varargs-for-variable-parameter-lists.md)（§6.5）
- [x] [Mistake 41：Incorrect class initialization order](notes/ch06/m041-incorrect-class-initialization-order.md)（§6.6）
- [x] [Mistake 42：Adding nonvalue types to containers](notes/ch06/m042-adding-nonvalue-types-to-containers.md)（§6.7）
- [x] [Mistake 43：Favoring indexes over iterators](notes/ch06/m043-favoring-indexes-over-iterators.md)（§6.8）

## Part 3. Classic (premodern) C++

### 第 7 章：Establishing the class invariant

- [x] [7.1 Class invariants enforce proper class design](notes/ch07/7.1-class-invariants-enforce-proper-class-design.md)（理論篇）
- [x] [7.2 Mistakes in class design](notes/ch07/7.2-mistakes-in-class-design.md)（理論篇）
- [x] [Mistake 44：Failing to maintain the class invariant](notes/ch07/m044-failing-to-maintain-the-class-invariant.md)（§7.3）
- [x] [Mistake 45：Not thinking of classes as data types](notes/ch07/m045-not-thinking-of-classes-as-data-types.md)（§7.4）
- [x] [Mistake 46：Not establishing a basis for methods](notes/ch07/m046-not-establishing-a-basis-for-methods.md)（§7.5）
- [x] [Mistake 47：Failing to code the big 3](notes/ch07/m047-failing-to-code-the-big-3.md)（§7.6）
- [x] [Mistake 48：Using inheritance just for code reuse](notes/ch07/m048-using-inheritance-just-for-code-reuse.md)（§7.7）
- [x] [Mistake 49：Overusing default constructors](notes/ch07/m049-overusing-default-constructors.md)（§7.8）
- [x] [Mistake 50：Failing to maintain the is-a relationship](notes/ch07/m050-failing-to-maintain-the-is-a-relationship.md)（§7.9）

### 第 8 章：Maintaining the class invariant

- [x] [8.1 Maintaining the class invariant](notes/ch08/8.1-maintaining-the-class-invariant.md)（理論篇）
- [x] [Mistake 51：Writing nonessential accessors](notes/ch08/m051-writing-nonessential-accessors.md)（§8.2）
- [x] [Mistake 52：Providing trivial mutators](notes/ch08/m052-providing-trivial-mutators.md)（§8.3）
- [x] [Mistake 53：Overusing protected instance variables](notes/ch08/m053-overusing-protected-instance-variables.md)（§8.4）
- [x] [Mistake 54：Mistaking operator= and copy constructor semantics](notes/ch08/m054-mistaking-operator-and-copy-constructor-semantics.md)（§8.5）
- [x] [Mistake 55：Misunderstanding shallow and deep copy semantics](notes/ch08/m055-misunderstanding-shallow-and-deep-copy-semantics.md)（§8.6）
- [x] [Mistake 56：Failing to call base class operators](notes/ch08/m056-failing-to-call-base-class-operators.md)（§8.7）
- [x] [Mistake 57：Failing to use virtual destructors in polymorphic base classes](notes/ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)（§8.8）
- [x] [Mistake 58：Calling virtual functions in constructors and destructors](notes/ch08/m058-calling-virtual-functions-in-constructors-and-destructors.md)（§8.9）
- [x] [Mistake 59：Attempting to use polymorphic array elements](notes/ch08/m059-attempting-to-use-polymorphic-array-elements.md)（§8.10）
- [x] [Mistake 60：Failing to initialize all instance variables](notes/ch08/m060-failing-to-initialize-all-instance-variables.md)（§8.11）

### 第 9 章：Class operations

- [x] [Mistake 61：Misunderstanding variable shadowing](notes/ch09/m061-misunderstanding-variable-shadowing.md)（§9.1）
- [x] [Mistake 62：Allowing duplication of unique objects](notes/ch09/m062-allowing-duplication-of-unique-objects.md)（§9.2）
- [x] [Mistake 63：Not coding for return value optimization](notes/ch09/m063-not-coding-for-return-value-optimization.md)（§9.3）
- [x] [Mistake 64：Not returning a reference from copy assignment operators](notes/ch09/m064-not-returning-a-reference-from-copy-assignment.md)（§9.4）
- [x] [Mistake 65：Forgetting to handle self-assignment](notes/ch09/m065-forgetting-to-handle-self-assignment.md)（§9.5）
- [x] [Mistake 66：Misunderstanding prefix and postfix forms](notes/ch09/m066-misunderstanding-prefix-and-postfix-forms.md)（§9.6）
- [x] [Mistake 67：Misleading implicit conversion operators](notes/ch09/m067-misleading-implicit-conversion-operators.md)（§9.7）
- [x] [Mistake 68：Overusing implicit conversion constructors](notes/ch09/m068-overusing-implicit-conversion-constructors.md)（§9.8）
- [x] [Mistake 69：Focusing too much on standalone operators](notes/ch09/m069-focusing-too-much-on-standalone-operators.md)（§9.9）
- [x] [Mistake 70：Failing to mark nonmutating methods constant](notes/ch09/m070-failing-to-mark-nonmutating-methods-constant.md)（§9.10）
- [x] [Mistake 71：Not properly marking class methods static](notes/ch09/m071-not-properly-marking-class-methods-static.md)（§9.11）
- [x] [Mistake 72：Incorrectly choosing between member and nonmember functions](notes/ch09/m072-incorrectly-choosing-between-member-and-nonmember-functions.md)（§9.12）
- [x] [Mistake 73：Incorrectly returning strings from accessor methods](notes/ch09/m073-incorrectly-returning-strings-from-accessor-methods.md)（§9.13）

### 第 10 章：Exceptions and resources

- [x] [10.1 Using exceptions](notes/ch10/10.1-using-exceptions.md)（理論篇）
- [x] [Mistake 74：Not throwing exceptions from constructors](notes/ch10/m074-not-throwing-exceptions-from-constructors.md)（§10.2）
- [x] [Mistake 75：Throwing exceptions from destructors](notes/ch10/m075-throwing-exceptions-from-destructors.md)（§10.3）
- [x] [Mistake 76：Allowing resource leaks when using exceptions](notes/ch10/m076-allowing-resource-leaks-when-using-exceptions.md)（§10.4）
- [x] [Mistake 77：Failing to use the RAII pattern](notes/ch10/m077-failing-to-use-the-raii-pattern.md)（§10.5）
- [x] [Mistake 78：Using raw pointers to resources](notes/ch10/m078-using-raw-pointers-to-resources.md)（§10.6）
- [x] [Mistake 79：Mixing new and delete forms](notes/ch10/m079-mixing-new-and-delete-forms.md)（§10.7）
- [x] [Mistake 80：Trusting exception specifications](notes/ch10/m080-trusting-exception-specifications.md)（§10.8）
- [x] [Mistake 81：Failing to throw by value and catch by reference](notes/ch10/m081-failing-to-throw-by-value-and-catch.md)（§10.9）

### 第 11 章：Functions and coding

- [x] [11.1 Design considerations](notes/ch11/11.1-design-considerations.md)（理論篇）
- [x] [Mistake 82：Using overloaded functions instead of parameter defaulting](notes/ch11/m082-using-overloaded-functions-instead-of-parameter-defaulting.md)（§11.2）
- [x] [Mistake 83：Failing to use assertions](notes/ch11/m083-failing-to-use-assertions.md)（§11.3）
- [x] [Mistake 84：Returning pointers or references to local objects](notes/ch11/m084-returning-pointers-or-references-to-local-objects.md)（§11.4）
- [x] [Mistake 85：Using output parameters](notes/ch11/m085-using-output-parameters.md)（§11.5）
- [x] [Mistake 86：Incorrect use of parameter types](notes/ch11/m086-incorrect-use-of-parameter-types.md)（§11.6）
- [x] [Mistake 87：Depending on parameter evaluation order](notes/ch11/m087-depending-on-parameter-evaluation-order.md)（§11.7）
- [x] [Mistake 88：Passing excessive parameters](notes/ch11/m088-passing-excessive-parameters.md)（§11.8）
- [x] [Mistake 89：Overly long functions with multiple behaviors](notes/ch11/m089-overly-long-functions-with-multiple-behaviors.md)（§11.9）
- [x] [Mistake 90：Overly responsible functions](notes/ch11/m090-overly-responsible-functions.md)（§11.10）

### 第 12 章：General coding

- [x] [Mistake 91：Improperly handling division by zero](notes/ch12/m091-improperly-handling-division-by-zero.md)（§12.1）
- [x] [Mistake 92：Incorrectly using the continue keyword in loops](notes/ch12/m092-incorrectly-using-the-continue-keyword-in-loops.md)（§12.2）
- [x] [Mistake 93：Failing to set deleted pointers to NULL](notes/ch12/m093-failing-to-set-deleted-pointers-to-null.md)（§12.3）
- [x] [Mistake 94：Failing to return directly computed Boolean values](notes/ch12/m094-failing-to-return-directly-computed-boolean-values.md)（§12.4）
- [x] [Mistake 95：Underusing expressions](notes/ch12/m095-underusing-expressions.md)（§12.5）
- [x] [Mistake 96：Using extraneous else keywords](notes/ch12/m096-using-extraneous-else-keywords.md)（§12.6）
- [x] [Mistake 97：Not using helper functions](notes/ch12/m097-not-using-helper-functions.md)（§12.7）
- [x] [Mistake 98：Wrongly comparing floating-point values](notes/ch12/m098-wrongly-comparing-floating-point-values.md)（§12.8）
- [x] [Mistake 99：Floating-point to integer assignment](notes/ch12/m099-floating-point-to-integer-assignment.md)（§12.9）
- [x] [Mistake 100：Ignoring compiler warnings](notes/ch12/m100-ignoring-compiler-warnings.md)（§12.10）

---

## 讀這本書會撞到的坑

- **EPUB 沒有頁碼**：出處一律寫 `ChN §N.M Mistake K / 段名`（段名是 Problem／Analysis／Solution／Recommendations）。找原文：`python3 -I scripts/epub2txt.py <epub> book-txt` 再 `grep`。`book-txt/` 與 `.epub` 不進 git。
- **本機編譯器偏舊**：g++ 11.4、clang++ 14，沒有 `std::format`（GCC 13 起）、沒有 `std::print`。實測 `std::format` 時可用 `scripts/cxx_format.sh`（透過 `clang++ 14`＋`libc++ 14` 暫時開啟實驗性 `<format>`）；其餘編不過的部分會在筆記裡註明。
- **本機實測／繪圖工具坑**：
  - `clang++` 14 搭配的是 libstdc++ **12** 的標頭。
  - LSan 報洩漏後直接 `_exit`，stdout 導到 pipe 時 `printf` 輸出可能被吞掉（加 `ASAN_OPTIONS=detect_leaks=0` 可看完整輸出）。
  - `std::vector` 的越界讀寫若仍在 `capacity` 內，預設 ASan 抓不到，需加 `-D_GLIBCXX_SANITIZE_VECTOR`。
  - PlantUML 1.2020.02：字型缺 `✗`（會畫成方塊，`✓` 正常）；class diagram 不支援 `rectangle`；label 開頭寫 `=` 會被當成 creole 大標題；`~` 須寫成 `<U+007E>`。
- **已核實的原書勘誤**：
  - `Ch2 §2.1 Mistake 1`：`Listing 2.1` 中 `Page p2 = p1;` 註解誤寫為 assignment operation（實為複製建構初始化）、建構子內含無效的自我檢查 `if (this == &o) return;`、`main()` 配置給 `headers` 的 `new TextSection()` 未釋放；`Listing 2.2` 缺少 `#include <utility>`、callout ❶ 誤把複製建構子標成 "A move-capable copy constructor"，且正文提及 move assignment 但 listing 未實作。
  - `Ch2 §2.2 Mistake 2`：把 `noexcept` 規格誤稱為 "operator"；誤稱 `explicit` 是 Modern C++ 才有（C++98 已有）；「`noexcept` 違反不做 stack unwinding」實為實作定義（implementation-defined）；聲稱 `throw()` 會出警告，實測僅 `clang++` 加 `-Wdeprecated` 才有；Recommendations 誤植為 `throws()`。
  - `Ch2 §2.3 Mistake 3`：`Listing 2.5` 的 `int i < size()` 觸發 `-Wsign-compare`；多型基底 `Shape` 漏了 `virtual` 解構子。
  - `Ch2 §2.4 Mistake 4`：`Listing 2.7` 複製建構子漏了冒號無法編譯；誤稱「寫了 copy ctor/dtor 就什麼都不產生」（實為抑制 move 操作產生）。
  - `Ch2 §2.5 Mistake 5`：`Listing 2.10` callout ❹ 稱 `Complex c2(3)` 為 ambiguous，實為沒有單參數建構子。
  - `Ch2 §2.7 Mistake 7`：`Listing 2.13`／`2.14` 建構子寫成 `gpa(0)` 丟棄傳入參數；正文寫 `"A previous mistake demonstrated"` 但前面無此範例。
  - `Ch2 §2.8 Mistake 8`：誤稱「指定會轉移」（`unique_ptr` 的 copy assignment 是 deleted）；`make_unique` 不比 `new` 快；`auto_ptr` 在 libstdc++ C++17 模式下仍可編譯僅警告。
  - `Ch2 §2.9 Mistake 9（重要）`：`Listing 2.18` 的 `prev` 與 `next` 皆用 `shared_ptr`，形成循環參考，Deque 解構後 3 個節點全數洩漏（LSan 實測 168 bytes）；另 listing 殘留 `#B` 標記，正文 `std::weak_pointer` 應為 `std::weak_ptr`。
  - `Ch3 §3.1–3.4 Mistake 10–13`：M10 `Listing 3.1` 標題寫 "index-based search" 實為 `std::find`；M11 `Listing 3.3` 的 `std::find(...)` 漏 `key` 參數與分號、callout ❶ 稱編譯器總會選對型別（`auto i = 0` 推為 `int`）、`Listing 3.5` 的 `size_t i >= 0` 實測越界 segfault（exit 139）且與 ABI 無關（C++20 有 `std::ssize`）；M12 `Listing 3.7` 標題應為 "using using"、`return a + b;q` 多印孤立 `q`、撞名多為編譯錯誤（ambiguous）而非 UB；M13 `std::accumulate` 位於 `<numeric>` 而非 `<functional>`，且 `int` 初始值 `0` 會截斷 `double`（實測 `0.5×3` 算出 `0`）。
  - `Ch3 §3.5–3.8 Mistake 14–17`：M14 `auto x{v}` 推成 `v` 型別始於 C++17（N3922），`g++` 遇非常數窄化僅警告須加 `-Werror=narrowing`；M15 稱 `push_back` 一定複製屬 C++03 舊說（C++11 起改為搬移，實測搬 2 次複製 0 次），且 `emplace_back` 型別要求與 `push_back` 相同並會呼叫 `explicit` 建構子；M16 `Listing 3.14` 的 `Student` 非 POD 且同欄位 `tuple` 別名屬同一型別（無法多載）；M17 結構化繫結不做型別轉換，欄位順序對調後 `age` 直接變 `double` 且零警告（並非「型別可轉換時才出事」）。
  - `Ch4 §4.1–4.4 Mistake 18–21`：M18 遞迴版 `sum` 回傳第一參數型別（`sum(1, 2.5) == 3`）且從右邊相加導致 `sum(string("a"), "b", "c")` 編不過、單參數版是 overload 非 specialization、`-O0` 下仍有 4 次呼叫；M19 `Listing 4.4` 的 `case Paint::Yellow` 誤印 `"blue cube"` 導致 `Blue` 落入 `default` 印 `white`、`enum class` 擋不住 `static_cast<Traffic>(42)` 與 C++17 `Traffic t{7}`；**M20（重要）**：`{:0^4}` 為置中補 0，實測 GPA `4.0` 印成 `0400`（`Listing 4.6` 印成 `4000`），正確應為 `{:.2f}`；M21 初始值 `{42, 3, 7 -9, ...}` 漏逗號變成 `-2`、`Listing 4.8` 用 `auto v` 改副本等於沒做事（兩 listing 分別算出 `84` 與 `88`）、view 不建立第二個容器。
  - `Ch4 §4.5–4.8 Mistake 22–25`：M22 TOCTOU 也會跨行程插隊（可改 `O_CREAT|O_EXCL` 或 C++23 `noreplace`）、`!file` 與 `!is_open()` 重複；M23 `{3, 9, 6, 2 -1, 0, 8}` 同樣漏逗號、C++20 可用 `ranges::sort(v, {}, &S::getGpa)` 投影；M24 `90_deg_in_rad` 缺 `unsigned long long` 版本編不過、`operator"" _x` 空白寫法在 C++23 已棄用；**M25（重要）**：`Listing 4.19` 含 `[CA}+` 筆誤且少 `)` 編不過、`regex_search` 會誤放行 `"hi prof@nu.edu !!"`（應改 `regex_match`）、正文 `"listing 4.17"` 應為 `4.18`、libstdc++ `std::regex` 遇 10 萬字元輸入會 segfault（exit 139）。
  - `Ch1 導論`：正文說「see Mistake 57」講編譯器警告，指的其實是 **Mistake 100**（`Ignoring compiler warnings`）；`Listing 1.1` 的字串用了彎引號 `“…”`（貼上就編不過），而且比較兩個字串字面值的位址結果是 unspecified，g++、clang 實測都是 `true`。
  - `Ch5 §5.1–5.5 Mistake 26–30`：M26 `Listing 5.1` 真正的 bug 是 `pos` 從 1 開始，加上 `max = 0` 遇到全負數會錯；M27 雙精度字面值本身就有型別，`SQUARE(++n)` 是 UB（g++ 印 `25`、clang 印 `20`）；M28 `((void*)0)` 是 C 的 `NULL` 定義，`Listing 5.5` 在 C++ 編不過，`-m32` 下呼叫變成 ambiguous；M29 `fgets` 一次只讀得到 98 個字元，不是 99；M30 `Listing 5.11` 的 `++` 一個 `bool` 在 C++17 編譯失敗，`truth = 42` 不是 UB（轉成 `true`）。
  - `Ch5 §5.6–5.10 Mistake 31–35`：M31 透過 `const_cast` 寫入原本是 `const` 的物件仍是 UB；M32 `std::stoi` 的 `out_of_range` 沒有被 catch，程式直接 terminate；**M33（重要）**：`Listing 5.18` 對字串字面值 `delete[]`，實測 abort；M34 `catch(...) { throw; }` 一樣 abort，全域物件和 `atexit` 的清理被跳過；M35 `Listing 5.22` 的預設建構子寫成 `name("", 0)`（呼叫 `std::string(const char*, size_t)`），`age` 完全沒初始化，而且 `others` 沒有 `delete[]`。
  - `Ch6 §6.1–6.8 Mistake 36–43`：多數 listing 省略標頭檔、`int i < size()` 觸發 `-Wsign-compare`；M38 `Listing 6.6` 標題誤植為 `"new and free"`（應為 `new and delete`），而且自己 `new double` 卻忘了 `delete`；M39 `"conversation code"` 應為 `conversion`；M41 `Listing 6.11`–`6.13` 的 `first + ' ' + ' ' + middle` 多一個空白；M42 `vector<Person*>` 解構時不會 `delete` 裡面的指標（原書說法易誤解）；M43 `"the do not allow"` 應為 `they`，`Listing 6.16` 只示範一個陣列而非 `"a few containers"`。
  - `Ch7 §7.1–7.3 理論篇／Mistake 44`：7.1 建議 `age` 改 `unsigned` 有風險（`-1` 會變成 4294967295，擋不住錯誤）；**M44（重要）**：原書說編譯器產生的預設建構子會把成員設成 0，實際上只有 value-initialization（`Person p{};`）才會，`Person p1;` 的 `age` 是垃圾值（`-O2` 實測 `-587030944`，零警告）；`name(...)、age(...)` 和成員宣告順序不同觸發 `-Wreorder`；`Listing 7.2` 是 public 欄位的 struct，守不住不變式；See also 的 Mistake 70 應為 **Mistake 74**。
  - `Ch7 §7.4–7.6 Mistake 45–47`：**M45（重要）**：`Listing 7.3`／`7.4` 的 `reduce()` 遇負數分子時 `gcd` 回傳負數，`Rational(-2, 4)` 印出 `1/-2`（改用 `std::gcd`），成員 `operator+` 讓 `2 + r` 編不過；M46 `const double PI` 非 static 成員讓物件多 8 bytes 且不能複製指定，`Listing 7.6` 的 `basearea()`／`volume()` 漏 `const`；**M47（重要）**：`Listing 7.8` 的 `operator=` 少了結尾 `}` 編不過，三個 listing 的 `main` 都洩漏 `headers`（ASan 實測），`Listing 7.8` 先 `delete` 再 `new` 不具例外安全，`Listing 7.9` 複製被搬空的物件會解參考空指標（UBSan 實測），且缺 `#include <memory>`。
  - `Ch7 §7.7–7.9 Mistake 48–50`：M48 `Listing 7.11`／`7.13` 的多型基底（`Square`、`Moveable`）沒有 `virtual` 解構子，補上 `delete` 就是 UB（ASan `new-delete-type-mismatch`），`Listing 7.12`／`7.13` 也只 `new` 不 `delete`，`"Barbra Liskov"` 應為 Barbara；M49 `"the vector requires elements to be copyable"` 是 C++98 規則（C++11 起只能搬移的型別也行），`std::vector<T> v(n)` 一樣需要預設建構子；M50 `Listing 7.16`／`7.17` 的基底沒有 `virtual` 解構子且洩漏，不變式只靠 `assert`，`-DNDEBUG` 時 3×2 的「正方形」安靜通過，`Shape` 被說成「polygon」卻包含 `Circle`。
  - `Ch8 導論／§8.2–8.3 Mistake 51–52`：導論有 `"After the finishing"`、`"class invariantly"` 小筆誤；`Listing 8.1`／`8.3`–`8.5` 省略 `#include <iostream>`／`<stdexcept>`，`Listing 8.3` 的 `getRadius()` 漏標 `const`，`Listing 8.4`／`8.5` 的 `main()` 未包 `try/catch`；§8.3 Solution 正文寫建構子呼叫 mutator，與緊接在後的 `Listing 8.5`（共同呼叫 `validateRadius()`）略有出入。
  - `Ch8 §8.4 Mistake 53`：`Listing 8.6`／`8.7` 省略 `<iostream>`／`<stdexcept>`／`<string>`，`Listing 8.7` 的 `main()` 未包 `try/catch`。
  - `Ch8 §8.5 Mistake 54`：`Listing 8.8`（callout ❸）與 `Listing 8.9`（callout ❹）將 `InputReader ir3 = ir2;` 誤稱為呼叫 copy assignment operator（實為 copy-initialization，呼叫 copy constructor），致使 `Listing 8.9` 的 `operator=` 從未被呼叫；`Analysis` 將 `"second and third readers"` 誤拼為 `"second- and third-grade readers"`；`Listing 8.10` 先 `delete[]` 再 `new[]` 缺乏例外安全，move 片段未標 `noexcept`。
  - `Ch8 §8.6 Mistake 55`：`Listing 8.11`／`8.12` 省略標頭檔且 `Listing 8.12` 的 `main()` 漏印結尾 `}`；`for (int i = 0; i < o.messages.size(); ++i)` 迴圈內同時 `pop()` 只會搬移一半訊息；`Analysis` 誤稱 `queue<Message*>::pop()` 會解構指標指向物，實為漏 `delete` 導致記憶體洩漏（LSan 實測確認）。
  - `Ch8 §8.7 Mistake 56`：`Listing 8.13`／`8.14` 省略標頭檔且 `Person::getName()` 漏標 `const`；`Analysis` 首句筆誤 `"isassigned"` 且把 `louise = thelma;` 主受詞寫反。
  - `Ch8 §8.8 Mistake 57`：`Listing 8.15`／`8.16` 省略 `#include <iostream>`；文末 *See also* 將「解構子拋出例外」誤植為 Mistake 74（建構子拋例外），正確應為 **Mistake 75**（`Throwing exceptions from destructors`）。
  - `Ch8 §8.9 Mistake 58`：`Listing 8.17`／`8.18` 省略 `<iostream>`／`<string>`，`Listing 8.17` 殘留未刪的 callout 標記 `#A`，且含虛擬函式的 `Person` 漏了 `virtual` 解構子。
  - `Ch8 §8.10 Mistake 59`：`Listing 8.19`／`8.20` 省略 `<iostream>`；`Analysis` 誤稱 `ds` 第一個元素印出 `1`（實為 `0`），並將 `const B*` 指標運算誤寫成 `*(ptr+sizeof(B))`（應為 `*(ptr+1)`）。
  - `Ch8 §8.11 Mistake 60`：`Listing 8.21`–`8.23` 省略 `<iostream>`／`<string>`（`Listing 8.23` 亦漏 `<stdexcept>`）。
  - `Ch9 §9.1–9.3 Mistake 61–63`：多數 listing 省略標頭檔；M61 `Listing 9.3` `namespace global { ... };` 多分號、`Analysis` 把 `sum()` 誤寫成 `setRadius`、常數 `e` 誤植為 `2.7182828283`；M62 `Listing 9.5` 誤稱 `ArtPiece a = *this;` 呼叫 `operator=`（實為 copy ctor，連結期報缺 `ArtPiece(const ArtPiece&)`）、標題筆誤 `"defaulted operations"`／`"delete="`、*See also* 誤植為 Mistake 20（應為 Mistake 1）；M63 `Listing 9.7` 結尾多印孤立字元 `q` 無法編譯。
  - `Ch9 §9.4–9.6 Mistake 64–66`：M64 `Listing 9.13` 殘留除錯輸出 `{std::cout<<"x\n";}`；M65 `Auto` 漏寫 `~Auto()` 與複製建構子造成洩漏、`Listing 9.15` 未檢查空指標且缺強例外安全；M66 **`Listing 9.17` 將 `return` 誤打為大寫 `Return *this += 1;` 導致無法編譯**，`Listing 9.16` callout 誤稱回傳「物件本身」（實為傳值副本）。
  - `Ch9 §9.7–9.9 Mistake 67–69`：M67 `operator double()`／`toDouble()` 漏標 `const`、*See also* 將浮點比較誤植為 Mistake 99（應為 **Mistake 98**）；M68 誤稱 `Complex c2 = c1 + 3.14159;` 為 assignment 且稱 RVO "copies in place"；**M69（重要）**：`Solution` 宣稱 `Listing 9.23`（`return Complex(lhs) += rhs;`）執行 `c1 + c2 + c3` 僅 3 次建構且 0 暫時物件，實則 `+=` 回傳 `Complex&` 阻斷 NRVO，本機 `g++ 11.4`（`-O0`/`-O2`）實測高達 **7 次建構**（比原本 `Listing 9.22` 的 5 次更差），須改為具名變數 `Complex result(lhs); result += rhs; return result;` 才恢復 NRVO。
  - `Ch9 §9.10–9.13 Mistake 70–73`：M70 `Listing 9.26` 標題誤把 `const` 寫成 `static`、正文稱會編譯失敗實則已刪 `++age;`；**M71（重要）**：`Listing 9.29` 把 `static int gcd(...)` 寫在類別外變成內部連結自由函式而非 `public static` 類別方法；**M72（重要）**：`Listing 9.31` 的 `getDay()` 將 `%` 誤寫成 `/`（`seconds/sec_in_year/sec_in_mon`），導致除 `1970/1/1` 外幾乎所有日期皆回傳 `1`；M73 `Listing 9.32` 的 `getAge()` 漏標 `const`。
  - `Ch10 導論／§10.2–10.3 Mistake 74–75`：導論將 RAII 寫成 `"resource allocation is initialization"`（標準為 Acquisition）；M74 `Listing 10.2` 的 `main()` 未包 `try/catch` 且殘留恆為 `true` 的 `isValid()`、`Solution` 將 `"against overusing default constructors"` 誤寫為 `"for"`；**M75（重要）**：`Listing 10.3` 漏提 **C++11 起解構子隱含 `noexcept(true)`**，本機 `-std=c++20` 實測第一段即觸發 `-Wterminate` 並直接 `std::terminate()`（僅 `-std=c++98` 或 `noexcept(false)` 才重現原書第一段捕獲、第二段中止的輸出）；`Analysis` 並將 `gdb` 誤植為 `dbg`。
  - `Ch10 §10.4–10.6 Mistake 76–78`：M76 `Listing 10.5`／`10.6` 將區域物件 `head.getText()` 存入 `Page::header`，離開 `try` 即成懸置指標；**M77（重要）**：`Solution` 誤寫 `"using defaulted operators"`（實應為 `= delete` 禁止淺複製），且 `Listing 10.9` 的 `getAverage()` 總和計 `next` 筆卻除以 `size`；**M78（重要）**：`Listing 10.10`–`10.12` 建構子皆寫 `gpa(0)` 丟棄參數，`Listing 10.12` 標題誤植為 `auto_ptr`（實為 `boost::scoped_ptr`），`Solution` 誤稱 `std::unique_ptr<int> ptr2 = std::move(ptr1);` 呼叫 `copy assignment operator`（實為 move constructor，copy assignment 為 deleted）。
  - `Ch10 §10.7–10.9 Mistake 79–81`：M79 首句筆誤 `"new and deleted forms"`；M80 `Listing 10.15` 的 `main()` 塞入 2 筆資料走正常路徑不會觸發所稱空向量崩潰，且 `Analysis` 誤將 `std::unexpected()` 函式稱作「拋出 `std::unexpected` 例外」；M81 `Listing 10.17`／`10.18` 剛寫完 M80 卻仍用 C++20 已移除的空 `throw()`（應改 `noexcept override`），另有 `"DerviedException’s"` 等筆誤。
  - `Ch11 §11.1–11.4 Mistake 82–84`：§11.1 稱區域變數初始化使用 assignment operator（實為 copy-initialization）；M83 `Listing 11.4` 漏 `#include <cassert>`；M84 `Listing 11.5` 註解版殘留排版標記 `[SA]`。
  - `Ch11 §11.5–11.7 Mistake 85–87`：M86 `Listing 11.9`／`11.10` 按值回傳 `const std::string`（C++11 起會抑制 move assignment），`Listing 11.10` 重複標記 callout ❶ 且錯標在下一行，正文 `"effecting"` 應為 `"affecting"`；**M87（重要）**：`Listing 11.11` 定義 `isIncreasing` 為 `a <= b` 且輸入 `{1..10}`，但 `Analysis` 誤稱會在第一輪失敗——實測 `g++ 11.4` 右到左求值時每次皆比對同一元素（`2 <= 2`…）為 `true`，反而靜默輸出 `success`（連遞減序列 `{5,4,3,2,1}` 亦誤判為 `success`；改用 `clang++ 14` 左到右才輸出 `failure`）。
  - `Ch11 §11.8–11.10 Mistake 88–90`：M88 `Listing 11.14` 將含 `std::string` 的 `personPOD` 稱作 POD（實屬聚合型別 aggregate，非 trivial，且 C++20 已棄用 `std::is_pod`）；M89 Recommendations 第 4 條殘留前一篇 M88 的 parameter object 建議（本篇應為 Extract Function），且未處理 `< 2` 筆元素除以零／下溢；M90 正文稱旗標決定「which values are eliminated」，實則 `less_than == true` 是保留 `< 0`。
  - `Ch12 §12.1–12.3 Mistake 91–93`：M91 `Listing 12.2` 傳值捕獲 `std::invalid_argument`（違背 M81），且 `Solution` 混淆整數除零 `SIGFPE` 與 IEEE 754 浮點例外（預設傳回 `±inf`/`NaN` 不會觸發 `SIGFPE`）；**M92（技術勘誤）**：正文誤稱 `do-while` 內 `continue` 會跳回頂端 `do`，依標準 `[stmt.cont]/1` 係跳至**底部 `while (cond)` 條件判斷**；M93 `Listing 12.5`／`12.6` 漏標 `const` 並沿用 `NULL` 巨集，且多篇有雙句點筆誤（`..`）。
  - `Ch12 §12.4–12.6 Mistake 94–96`：M95 稱運算式必有回傳值略忽略 `void`；**M96（重要）**：`Listing 12.11`（`else if (size() == 1)`）與 `Listing 12.12`（`if (size() == 1)`）皆誤把區域變數 `unsigned int size` 寫成函式呼叫 `size()`，實測直接編譯失敗。
  - `Ch12 §12.7–12.10 Mistake 97–100`：**M97（重要）**：`Listing 12.13`／`12.14` 的 `bin_search` 遞迴誤寫 `start+1`/`end-1` 致退化為 $O(n)$、**漏寫 `start > end` 終止條件**查無目標時觸發 ASan `heap-buffer-overflow`、空向量 `size()-1` 下溢，且 `Listing 12.13` 殘留草稿註解 `// mention previous 'else' issue`；M98 `Listing 12.16` 純絕對誤差 `1e-14` 於大數／極小數／`+inf` 失準；M99 正文稱 `round` 遇 `.5` 朝較大值進位（實為遠離 0，如 `-1.5 -> -2`）；**M100（重要）**：`Listing 12.19` 程式碼與書中編譯輸出不同步（程式印 `std::cout`，警告卻對單冒號 `std:cout` 報 `-Wunused-label`）。
