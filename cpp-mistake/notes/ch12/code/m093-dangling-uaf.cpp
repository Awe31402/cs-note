// ⚠ 錯誤示範（改寫自原書 Listing 12.5，補上標頭檔並先讀取 age 方便 ASan 直接標記 heap-use-after-free）
// delete 後未將指標設為 nullptr，導致後續 if (anne) 仍為真並觸發 heap-use-after-free (UB)
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

int main() {
    Person* anne = new Person("Annette", 28);
    if (anne)
        std::cout << anne->getName() << " is " << anne->getAge() << " years old\n";

    delete anne; // 物件已釋放，但 anne 仍保留舊位址（懸置指標）

    if (anne) { // ⚠ 仍為非零位址，條件判斷成立！
        int age = anne->getAge(); // 讀取已釋放堆積記憶體 -> heap-use-after-free (UB)
        std::cout << anne->getName() << " is " << age << " years old\n";
    }
    return 0;
}
