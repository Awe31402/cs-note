// ⚠ 錯誤示範：對應原書 Listing 9.14（補上 #include <string> 與解構子，展示自我指派觸發 UAF）
#include <iostream>
#include <string>

class Engine {
private:
    std::string vin;
public:
    Engine(std::string vin) : vin(std::move(vin)) {}
    std::string getVin() const { return vin; }
};

class Auto {
private:
    Engine* engine;
public:
    Auto(Engine* engine) : engine(engine) {}
    ~Auto() { delete engine; }

    // ⚠ 錯誤：未檢查自我指派就先 delete engine，接著讀取已釋放的 car.engine->getVin()
    Auto& operator=(const Auto& car) {
        if (engine)
            delete engine;                             // 自我指派時，連 car.engine 一起被釋放！
        engine = new Engine(car.engine->getVin());     // ⚠ heap-use-after-free（UB）
        return *this;
    }

    std::string getEngineVin() const {
        return engine ? engine->getVin() : "<none>";
    }
};

int main() {
    Engine* e1 = new Engine("12345678901234567"); // 足夠長以避開 SSO，方便清楚觀察 heap 損毀
    Auto mustang(e1);
    std::cout << "指派前 VIN: " << mustang.getEngineVin() << '\n';

    // ⚠ 透過參考別名觸發自我指派（繞過直接寫 mustang = mustang 的編譯期警告）
    Auto& alias = mustang;
    mustang = alias;

    std::cout << "指派後 VIN: " << mustang.getEngineVin() << '\n';
    return 0;
}
