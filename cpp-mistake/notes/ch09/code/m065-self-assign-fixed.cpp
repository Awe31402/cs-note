// 正確寫法：原書 Listing 9.15（自我指派檢查）＋ 進階 copy-and-swap 慣用法（強例外安全）
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Engine {
private:
    std::string vin;
public:
    Engine(std::string vin) : vin(std::move(vin)) {}
    std::string getVin() const { return vin; }
};

// === 做法一：原書 Listing 9.15 的自我指派檢查（補齊解構子、複製建構子與 nullptr 防護）===
class AutoChecked {
private:
    Engine* engine;
public:
    explicit AutoChecked(Engine* e) : engine(e) {}
    AutoChecked(const AutoChecked& other)
        : engine(other.engine ? new Engine(other.engine->getVin()) : nullptr) {}
    ~AutoChecked() { delete engine; }

    AutoChecked& operator=(const AutoChecked& car) {
        // 先檢查來源與目標是否為同一個物件（泛型程式碼可用 std::addressof）
        if (this == std::addressof(car))
            return *this;

        delete engine;      // delete nullptr 在 C++ 保證安全，無須外層 if
        engine = nullptr;   // 釋放後立刻歸零，避免懸空指標
        if (car.engine)
            engine = new Engine(car.engine->getVin());
        return *this;
    }

    std::string getEngineVin() const {
        return engine ? engine->getVin() : "<none>";
    }
};

// === 做法二（推薦）：Copy-and-swap 慣用法（自然處理自我指派＋強例外安全保證）===
class AutoCopySwap {
private:
    Engine* engine;
public:
    explicit AutoCopySwap(Engine* e) : engine(e) {}
    AutoCopySwap(const AutoCopySwap& other)
        : engine(other.engine ? new Engine(other.engine->getVin()) : nullptr) {}
    ~AutoCopySwap() { delete engine; }

    friend void swap(AutoCopySwap& a, AutoCopySwap& b) noexcept {
        using std::swap;
        swap(a.engine, b.engine);
    }

    // 參數傳值：若配置失敗會在進函式前就拋例外，原物件毫髮無傷；自我指派也完全安全
    AutoCopySwap& operator=(AutoCopySwap car) noexcept {
        swap(*this, car);
        return *this;
    }

    std::string getEngineVin() const {
        return engine ? engine->getVin() : "<none>";
    }
};

int main() {
    std::cout << "=== 1. AutoChecked（this == std::addressof(car) 檢查）===\n";
    AutoChecked mustang(new Engine("12345678901234567"));
    AutoChecked* p1 = &mustang;
    AutoChecked* p2 = &mustang;
    *p1 = *p2; // 透過指標別名觸發自我指派
    std::cout << "自我指派後 mustang VIN: " << mustang.getEngineVin() << '\n';

    std::vector<AutoChecked> garage;
    garage.emplace_back(new Engine("VIN-AAA-0001"));
    garage.emplace_back(new Engine("VIN-BBB-0002"));
    std::size_t i = 0, j = 0;
    garage[i] = garage[j]; // 容器索引相同造成的隱晦自我指派
    std::cout << "garage[0] VIN: " << garage[0].getEngineVin() << '\n';

    std::cout << "\n=== 2. AutoCopySwap（copy-and-swap 慣用法）===\n";
    AutoCopySwap camaro(new Engine("98765432109876543"));
    AutoCopySwap& alias = camaro;
    camaro = alias;
    std::cout << "自我指派後 camaro VIN: " << camaro.getEngineVin() << '\n';

    AutoCopySwap civic(new Engine("55555555555555555"));
    camaro = civic;
    std::cout << "一般指派後 camaro VIN: " << camaro.getEngineVin() << '\n';
    return 0;
}
