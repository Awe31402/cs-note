# Mistake 53：濫用 protected 實例變數（Overusing protected instance variables）

> 原書：Ch8 §8.4（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness；附帶可讀性、有效性）｜最低標準：C++98

把基底類別的資料成員設為 `protected`，看似能省去衍生類別呼叫 getter／setter 的麻煩，但實際上等同於對整個繼承體系敞開後門——任何衍生類別都能直接繞過基底類別的驗證邏輯，把非法數值塞進實例變數裡。編譯器與 sanitizer 都無法抓出這種錯誤，直到程式在執行期悄悄帶著被破壞的類別不變式繼續運作，或在多個衍生類別之間被迫複製同一份驗證規則。

---

## 1. 基本概念

- **類別不變式（class invariant）**：一個類別在其整個生命週期內（從建構完成後到解構開始前）都必須恆成立的條件，例如 `Person` 的 `age >= 0`。維護不變式是擁有該資料成員之類別的專屬責任。
- **封裝（encapsulation）**：將物件內部狀態隱藏為 `private`，強制所有狀態變更都經過受控的成員函式（驗證閘門），避免外部或衍生程式碼把物件改壞。
- **DRY 原則（Don't Repeat Yourself）**：系統中的每項業務規則或驗證邏輯都應該只有單一權威來源（single source of truth）。若衍生類別必須自行檢查基底類別欄位的合法範圍，就是重複知識並違反 DRY。
- **里氏替換原則（Liskov substitution principle, LSP）**：衍生類別必須能無縫取代基底類別使用。原書特別提醒：若既有的基底類別 mutator 不會拋出例外，而衍生類別自行覆寫或新增的 mutator 卻拋出例外，就可能違反 LSP 的替換契約。
- **C++ 類別資料成員的四種存取設計比較** *(筆者補充：整合原書原則與 C++ Core Guidelines C.133)*：

| 存取設計方式 | 外部呼叫端能否直接修改？ | 衍生類別能否直接修改？ | 基底類別不變式安全性 | 建議用途 |
| --- | --- | --- | --- | --- |
| `public` 資料成員 | 可以（毫無防護） | 可以 | 極低（任何地方都能寫壞） | 僅適用於無不變式之純資料聚合（POD／`struct`） |
| `protected` 資料成員（本篇主角） | 不可 | **可以（可繞過驗證）** | **低**（任一衍生類別都能破壞不變式） | 幾乎應全面避免 |
| `private` 資料成員＋`public` 驗證 mutator | 透過驗證函式修改 | 透過驗證函式修改 | **高**（單一驗證閘門） | 需要對外開放受控修改的標準做法 |
| `private` 資料成員＋`protected` 驗證 mutator | 不可修改 | 透過基底驗證函式修改 | **高**（外部禁止、衍生受控） | 不對外暴露、僅供衍生類別受控修改基底狀態 |

> "C++ provides the protected keyword for base classes to permit direct access to these instance variables by derived classes—external code is still prohibited from accessing or mutating these variables. As nice as this relaxation seems, it introduces the possibility (probability?) of violating the class invariant." — Ch8 §8.4 Mistake 53 / 導言

---

## 2. 錯誤長什麼樣（全景）

![protected 實例變數破壞基底類別不變式與 private 驗證閘門對比](figs/m053-access-boundary.png)

- **辨識特徵（code smell）**：
  - 基底類別中出現 `protected:` 區塊且裡面放的是**資料成員（instance variables）**，而不是 `protected` 輔助方法（helper methods）或 `protected` 解構子。
  - 基底類別建構子裡有針對某成員的範圍檢查（如 `if (age < 0) throw ...;`），衍生類別卻直接寫 `this->age = age;` 或 `age = ...;` 進行修改。
  - 編譯器警告與 sanitizer 訊息：**完全沒有任何編譯器警告，ASan／UBSan 也不會回報錯誤**——因為從語言層面看，衍生類別存取 `protected` 成員是完全合法的語法；它破壞的是**設計與領域邏輯層面的類別不變式**。
- **出事層級**：**執行期／維護期（runtime / maintenance）**（執行期出現非法物件狀態如負數年齡，維護期則因基底內部欄位與所有衍生類別強耦合，連重構欄位型別或調整不變式規則都牽一髮動全身）。

### 2.1 相關語言規則地圖

```text
C++98  private / protected / public 存取控制   ---- 本篇主角：資料成員應為 private，僅方法可考慮 protected
C++98  非虛擬 mutator（non-virtual mutator）   ---- 避免衍生類別覆寫驗證邏輯或破壞 LSP（原書 Recommendations）
C++11  override / final                        ---- 進一步鎖定繼承邊界，防止衍生類別意外改寫基底行為
```

---

## 3. 判斷與修正流程

入口：在 code review 看到基底類別把資料成員放進 `protected:`，或衍生類別需要讀取／修改基底類別的狀態。

```text
看到基底類別的資料成員宣告在 protected: 區塊 ->
    這個基底類別的程式碼你能修改嗎？
        可以修改 ->
            立刻將所有資料成員移回 private:（消除 protected 變數）           ## 4.1 / 4.3
            外部呼叫端是否也應該能修改此狀態？
                是 -> 在基底類別提供 public 非虛擬驗證 mutator（建構子共用） ## 4.3 / 4.4
                否 -> 僅衍生類別需要修改？
                    是 -> 在基底類別提供 protected 非虛擬驗證 mutator        ## 4.3 / 4.4
                    否 -> 不提供任何 mutator（保持唯讀不變式）               ## 4.2
        無法修改（既有第三方／遺留基底類別）->
            基底類別有提供驗證 mutator 嗎？
                有 -> 衍生類別一律改呼叫基底 mutator，禁止直接改變數         ## 4.3
                沒有 -> 在衍生類別封裝驗證邏輯並加註理由，同時檢查是否違反 LSP ## 4.3 / 4.5
```

![jane.setAge(-26) 呼叫流程比較](figs/m053-invariant-flow.png)

---

## 4. 詳細分析

### 4.1 Problem：衍生類別透過 `protected` 變數繞過驗證（Listing 8.6）

> "The derived class should maintain its class invariant and take pains to honor its base class invariant. Unfortunately, the compiler cannot enforce honoring either invariant; the programmer must make the effort." — Ch8 §8.4 Mistake 53 / Problem

原書 `Listing 8.6` 中，`Person` 基底類別把 `name` 和 `age` 宣告為 `protected`，並在建構子中小心檢查 `age < 0`；然而衍生類別 `Student` 為了因應「學生在學期中會過生日」的需求，圖方便直接寫了一個 `setAge(int age)` 去寫入繼承來的 `protected` 成員 `age`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.6，補齊標頭檔以便編譯）
#include <iostream>
#include <stdexcept>
#include <string>

class Person {
protected:
    std::string name;
    int age;                                               // ⚠ 暴露給衍生類別的脆弱成員
public:
    Person(const std::string& name, int age) : name(name) {
        if (age < 0)                                       // 建構子正確維護不變式（age >= 0）
            throw std::invalid_argument("negative age");
        this->age = age;
    }
    std::string getName() const { return name; }
    int getAge() const { return age; }
};

class Student : public Person {
private:
    double gpa;
public:
    Student(const std::string& name, int age, double gpa)
        : Person(name, age), gpa(gpa) {}
    double getGpa() const { return gpa; }
    // ⚠ 為了圖方便直接寫入基底的 protected 成員，完全繞過驗證！
    void setAge(int age) { this->age = age; }
};

int main() {
    Student jane("Jane", 26, 3.85);
    jane.setAge(-26); // 靜默破壞 Person 的類別不變式
    std::cout << "Jane is " << jane.getAge() << " years old\n";
    return 0;
}
```

這段程式不僅編譯時零警告，執行還會理直氣壯地印出 `Jane is -26 years old`——基底類別建構子費盡心思守住的 `age >= 0` 不變式形同虛設。

### 4.2 Analysis：為什麼 `protected` 變數違反封裝與 DRY 原則

> "For derived classes that do not understand or adequately maintain the base class invariant, one or more protected base class variables can be forced into an out-of-range condition without warning. Rejecting invalid values becomes impossible." — Ch8 §8.4 Mistake 53 / Analysis

這個問題不只是「`Student` 的開發者一時疏忽忘了寫 `if (age < 0)`」而已，而是**架構權責錯置**：
1. **知識重複（違反 DRY）**：`age` 的有效範圍屬於 `Person` 的領域知識。即便 `Student` 的作者記得在 `Student::setAge` 補上 `if (age < 0)`，如果未來多出 `Teacher`、`Alumni`、`Staff` 等衍生類別，或者 `Person` 的規則改成 `age < 0 || age > 150`，每一處重複的檢查都會迅速失步。
2. **封裝破口會隨繼承樹無限擴散**：`private` 的影響範圍永遠被鎖死在單一類別內；但 `protected` 變數等同於**對未來所有未知的衍生類別公開（effectively public to an open set of subclasses）**。基底類別一旦把變數設成 `protected`，就再也無法保證自己能攔截非法狀態，也無法在不破壞衍生類別編譯的前提下重構內部資料結構（例如把 `age` 改成 `birthDate`）。

### 4.3 Solution：將實例變數改為 `private` 並由基底類別統一驗證（Listing 8.7）

> "The Person base class is responsible for maintaining its class invariant. Part of this responsibility is handled by the refusal to allow other classes to directly access its instance variables without the protection of some validating logic, as shown in the following listing." — Ch8 §8.4 Mistake 53 / Solution

修正方式非常明確：把 `Person` 的 `name` 與 `age` 改回 `private`，並由 `Person` 自己提供具驗證邏輯的 `setAge(int age)`（連建構子都直接呼叫 `setAge(age)`，徹底落實 DRY）：

```cpp
// 正確寫法（節錄自原書 Listing 8.7，補齊標頭檔）
class Person {
private:
    std::string name;
    int age;                                               // 鎖在 private，衍生類別無法直接竄改
public:
    Person(std::string name, int age) : name(name) { setAge(age); }
    std::string getName() const { return name; }
    int getAge() const { return age; }
    void setAge(int age) {
        if (age < 0)                                       // 單一驗證閘門，維護類別不變式
            throw std::invalid_argument("negative age");
        this->age = age;
    }
};

class Student : public Person {
private:
    double gpa;
public:
    Student(std::string name, int age, double gpa)
        : Person(name, age), gpa(gpa) {}                   // 必須經由基底類別建構與驗證
    double getGpa() const { return gpa; }
};
```

現在不管是建構子、外部呼叫端還是任何衍生類別，修改 `age` 都必須經過 `Person::setAge()`；`Student` 完全不需要知道年齡的合法條件是什麼，只需把責任交還給 `Person`。

> "If the base class does not intend to expose some of its instance variables to client code, it can provide protected methods for derived classes to use for mutation. These methods ensure the base class remains in control of any changes to its state yet provides an interface for derived classes to mutate state in ways client code cannot." — Ch8 §8.4 Mistake 53 / Solution

原書也補充了兩個實務上的重要例外與進階技巧：
- **只想讓衍生類別改、不想讓外部呼叫端改**：把資料成員維持 `private`，改為提供 **`protected` 驗證方法**（accessor／mutator）。如此外部無法呼叫，而衍生類別即使能修改也依然必須通過基底類別的驗證閘門。
- **無法修改的既有基底類別**：若實務上遇到第三方或遺留基底類別已經把變數寫成 `protected` 且不能動，衍生類別仍應優先呼叫基底的 mutator；若基底連 mutator 都沒有，才在衍生類別自行補上驗證並加註清楚說明——同時務必注意 **LSP**：如果基底類別原本的 mutator 不會拋出例外，衍生類別的對應方法卻拋出例外，就會破壞替換性。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m053-protected-var.cpp`](code/m053-protected-var.cpp) 與 [`notes/ch08/code/m053-private-var.cpp`](code/m053-private-var.cpp)）。

**1. 錯誤版（`protected int age`）：0 警告，靜默印出非法負數年齡**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m053-protected-var.cpp -o /tmp/m053-bad && /tmp/m053-bad
Jane is -26 years old
```

**2. 修正版（`private int age` + `public`／`protected` 驗證 mutator）：非法修改立即被基底攔截**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m053-private-var.cpp -o /tmp/m053-good && /tmp/m053-good
=== 1. Listing 8.7：private 成員 + public 驗證 mutator ===
攔截非法修改：negative age（目前年齡仍維持 26）
=== 2. private 成員 + protected 驗證 mutator ===
Bob 生日後年齡：21
衍生類別嘗試寫入負值亦被攔截：negative age（年齡維持 21）
```

### 4.5 筆者補充：C++ Core Guidelines C.133、非虛擬 Mutator 與原書註記

*(筆者補充)* 以下三點延伸與原書小註記在實務上特別值得留意：

1. **C++ Core Guidelines C.133（Avoid `protected` data）**：與本篇立場完全一致——`protected` 資料會讓程式碼變得難以推理、難以維護，而且幾乎總會破壞封裝。若基底類別確實需要讓衍生類別擴充行為，應透過 `protected` 函式（例如 NVI，Non-Virtual Interface 模式）暴露受控的擴充點，而非直接裸露資料欄位。
2. **為何原書強調「不要把 mutator 宣告為 `virtual`」**：在原書 Recommendations 最後一條指出 `Do not make mutators virtual; they must be implemented only in the owning class.`。原因是擁有該欄位的基底類別才是其不變式的唯一守門人；一旦允許衍生類別用 `virtual` 覆寫 mutator，衍生類別就可能放寬檢查（破壞基底不變式）或改拋未預期例外（破壞 LSP）。此外，在建構子裡呼叫虛擬函式還會有額外陷阱（詳見 Mistake 58），而 `Listing 8.7` 的建構子正好呼叫了 `setAge(age)`——保持 `setAge` 為非虛擬函式可徹底避開這個坑。
3. **原書小註記／勘誤**：
   - 原書 `Listing 8.6` 與 `Listing 8.7` 皆省略了 `#include <iostream>`、`#include <stdexcept>`、`#include <string>`（本機範例已補齊）。
   - 原書 `Listing 8.7` 的 `main()` 直接呼叫 `jane.setAge(-26);` 且沒有 `try`/`catch`，實際編譯執行會因未捕獲的 `std::invalid_argument` 觸發 `std::terminate()` 而中止（這正是驗證生效的證明；本機示範程式 `m053-private-var.cpp` 加上了 `try`/`catch` 以便同時驗證 `jane.getAge()` 維持原值 26）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 類別不變式（class invariant） | 物件於整個合法生命週期中必須始終成立的狀態限制條件 |
| 封裝（encapsulation） | 隱藏類別內部資料實作，僅透過受控介面操作狀態的物件導向原則 |
| `protected` 成員（protected member） | 對外部程式碼不可見，但對該類別自身與所有衍生類別皆可直接存取的成員 |
| 變更子（mutator / setter） | 用來修改物件內部狀態的成員函式，應負責驗證輸入參數以維護類別不變式 |
| 存取子（accessor / getter） | 用來讀取物件狀態（不改變可觀測狀態、通常標記 `const`）的成員函式 |
| DRY 原則（Don't Repeat Yourself） | 避免在多處重複同一份邏輯或知識，讓每項規則只有單一權威實作 |
| 里氏替換原則（Liskov substitution principle, LSP） | 任何使用基底類別的地方都應能安全替換為衍生類別，不破壞既有契約與預期行為 |

---

## 6. 重點整理

**原書 Recommendations**
- 盡可能消除所有 `protected` 實例變數，將資料成員維持為 `private`。
- 所有 mutator（變更子）都必須驗證傳入參數，絕不讓非法值破壞類別不變式。
- 衍生類別透過 accessor／mutator 存取基底資料看似稍微囉嗦，但與「由基底類別穩固守住類別不變式」的收益相比完全值得。
- 若不想對外部呼叫端開放修改權限、只允許衍生類別操作，可改用 **`protected` 的 accessor 與 mutator 方法**（資料成員仍保持 `private`）。
- **不要把 mutator 宣告為 `virtual`**；mutator 必須只由擁有該資料成員的類別實作。

**筆者實務補充**
- 在 C++ 中看到 `protected:` 後面跟著變數名稱（而非函式），幾乎可以直接當作 code review 的紅旗；記住口訣：「**資料永遠 `private`，受控通道才開 `protected` 函式**」。

- **See also**：*(原書本節未列 See also；以下為相關延伸筆記)*
  - [Mistake 44：Failing to maintain the class invariant](../ch07/m044-failing-to-maintain-the-class-invariant.md)（建立與維護類別不變式的基礎）
  - [Mistake 50：Failing to maintain the is-a relationship](../ch07/m050-failing-to-maintain-the-is-a-relationship.md)（繼承關係與里氏替換原則 LSP）
  - [Mistake 52：Providing trivial mutators](m052-providing-trivial-mutators.md)（缺乏驗證的平庸 setter 為何同樣破壞封裝）
  - [Mistake 58：Calling virtual functions in constructors and destructors](m058-calling-virtual-functions-in-constructors-and-destructors.md)（為何建構子呼叫的 `setAge` 絕不能是 `virtual`）
- **所以呢**：守住 `private` 資料與驗證 mutator 之後，單一物件的欄位修改已不再有後門；下一篇 Mistake 54 要面對的是物件**被複製或指派時**如何維持不變式——**為什麼 `operator=` 與複製建構子看似都在做複製，語意卻截然不同？**
