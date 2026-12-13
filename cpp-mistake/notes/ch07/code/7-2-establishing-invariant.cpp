#include <iostream>
#include <stdexcept>
#include <string>

// ⚠ 錯誤示範（對應原書 §7.2.2 批評的反模式）：
// 允許建構子與修改器把非法值寫進物件，再指望存取器（accessor）讀出時「幫忙修正」
class LazyValidatedPerson {
private:
    std::string name;
    int age; // 可能長期存放負數，類別不變式其實已經破裂

public:
    LazyValidatedPerson(std::string n, int a) : name(std::move(n)), age(a) {}

    // ⚠ 未做任何驗證就直接覆寫狀態
    void setAge(int a) { age = a; }

    // ⚠ 企圖在 accessor 裡把負數夾回 0，掩蓋內部已經損毀的事實
    int getAge() const { return age < 0 ? 0 : age; }

    // 其他成員函式若直接讀取內部欄位 age，就會算出荒謬結果
    int ageInYears(int delta) const { return age + delta; }

    const std::string& getName() const { return name; }
};

// 正確示範：建構子負責「建立」不變式，修改器負責「維護」不變式
class ValidPerson {
private:
    std::string name;
    int age;

    // 單一驗證來源：集中管理姓名與年齡的合法值域
    static std::string validateName(std::string n) {
        if (n.empty()) {
            throw std::invalid_argument("name must not be empty");
        }
        return n;
    }

    static int validateAge(int a) {
        if (a < 0) {
            throw std::out_of_range("age must be non-negative");
        }
        return a;
    }

public:
    // Ch7 核心：建構子建立不變式；參數非法時直接拋出例外，不產出殘缺物件
    ValidPerson(std::string n, int a)
        : name(validateName(std::move(n))), age(validateAge(a)) {}

    // Ch8 核心：修改器維護不變式；失敗時原狀態絲毫不受影響
    void setAge(int a) { age = validateAge(a); }

    // 不變式已由入口守門保證，accessor 與業務方法都能放心信賴內部狀態
    int getAge() const { return age; }
    int ageInYears(int delta) const { return age + delta; }
    const std::string& getName() const { return name; }
};

int main() {
    std::cout << "=== 1. 反模式：在 accessor 裡才補救（不變式早已破壞）===\n";
    LazyValidatedPerson broken("Alex", -10);
    std::cout << broken.getName() << " 的 getAge() 表面顯示：" << broken.getAge()
              << '\n';
    std::cout << "但 5 年後的 ageInYears(5) 卻算出：" << broken.ageInYears(5)
              << "（內部仍藏著非法值 -10！）\n";

    std::cout << "\n=== 2. 正確設計：建構子建立、修改器維護不變式 ===\n";
    try {
        ValidPerson invalid("Floyd", -10);
        std::cout << invalid.getName() << '\n';
    } catch (const std::exception& e) {
        std::cout << "建構期攔截非法物件：" << e.what() << '\n';
    }

    ValidPerson annie("Annette", 25);
    std::cout << "合法建立：" << annie.getName() << ", age=" << annie.getAge()
              << ", 5 年後=" << annie.ageInYears(5) << '\n';

    try {
        annie.setAge(-3);
    } catch (const std::exception& e) {
        std::cout << "修改期攔截非法更新：" << e.what() << '\n';
    }
    std::cout << "攔截後狀態仍維持合法：age=" << annie.getAge() << '\n';
    return 0;
}
