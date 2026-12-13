// 正確寫法（改寫自原書 Listing 10.2，補上標頭檔與 try/catch 恢復點，另加成員自動清理示範）
#include <iostream>
#include <stdexcept>
#include <string>

class Person {
private:
    std::string name;
    int age;

    // 單一驗證點：名稱不可為空
    static const std::string& validateName(const std::string& name) {
        if (name.empty())
            throw std::invalid_argument("name must not be empty");
        return name;
    }

    // 單一驗證點：年齡不可為負
    static int validateAge(int age) {
        if (age < 0)
            throw std::out_of_range("age must be non-negative");
        return age;
    }

public:
    // 移除部分初始化建構子；所有必要參數於建構時一次驗證並建立類別不變式
    Person(const std::string& name, int age)
        : name(validateName(name)), age(validateAge(age)) {}

    int getAge() const { return age; }
    const std::string& getName() const { return name; }
};

// 額外示範：建構子中途拋出例外時，已建構完成的成員會自動解構，但物件本身的解構子不會呼叫
struct TrackedName {
    std::string value;
    explicit TrackedName(const std::string& s) : value(s) {
        if (s.empty())
            throw std::invalid_argument("name must not be empty");
        std::cout << "  [TrackedName] 已建構: " << value << "\n";
    }
    ~TrackedName() {
        std::cout << "  [TrackedName] 自動解構: " << value << "\n";
    }
};

class AuditedPerson {
private:
    TrackedName name;
    int age;
    static int validateAge(int a) {
        if (a < 0)
            throw std::out_of_range("age must be non-negative");
        return a;
    }
public:
    AuditedPerson(const std::string& n, int a)
        : name(n), age(validateAge(a)) {
        std::cout << "  [AuditedPerson] 建構完成\n";
    }
    ~AuditedPerson() {
        std::cout << "  [AuditedPerson] 解構子執行\n";
    }
};

int main() {
    std::cout << "=== 1. 合法資料：建構成功，物件必符合類別不變式 ===\n";
    // Person sally("Sally"); // 已無法編譯：禁止部分初始化
    Person sally("Sally", 27);
    std::cout << sally.getName() << " is " << sally.getAge() << " years old\n";

    std::cout << "\n=== 2. 非法資料：建構子拋出例外，由恢復點捕獲 ===\n";
    try {
        Person brian("Brian", -1);
        std::cout << brian.getName() << " is " << brian.getAge() << " years old\n";
    } catch (const std::out_of_range& ex) {
        std::cout << "捕獲建構失敗（out_of_range）：" << ex.what() << "\n";
    }

    try {
        Person unnamed("", 20);
        std::cout << unnamed.getName() << "\n";
    } catch (const std::invalid_argument& ex) {
        std::cout << "捕獲建構失敗（invalid_argument）：" << ex.what() << "\n";
    }

    std::cout << "\n=== 3. 驗證中途拋出例外時的子物件清理順序 ===\n";
    try {
        AuditedPerson ghost("Ghost", -5);
    } catch (const std::out_of_range& ex) {
        std::cout << "捕獲例外：" << ex.what()
                  << "（注意：TrackedName 已自動解構，AuditedPerson 解構子未呼叫）\n";
    }
    return 0;
}
