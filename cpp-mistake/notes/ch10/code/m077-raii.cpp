// 對應原書 Listing 10.9（RAII 獨佔所有權，補齊 Rule of Five 禁複製）與 Modern C++ std::vector 版（Ch10 §10.5 Mistake 77）
#include <iostream>
#include <stdexcept>
#include <vector>

// --- 1. 自訂 RAII 類別（修正 Listing 10.9：補齊不可複製、邊界檢查與正確除數 next）---
class GradesRAII {
private:
    int size;
    int next;
    double* grades;
public:
    explicit GradesRAII(int size)
        : size(size > 0 ? size : 0),
          next(0),
          grades(size > 0 ? new double[size] : nullptr) {
        // 建構子只負責取得資源（或於最末步取得），避免取得後又因其他邏輯拋例外
    }
    ~GradesRAII() {
        std::cout << "~GradesRAII() releasing " << size << " doubles\n";
        delete[] grades;
    }
    // 禁止複製，避免裸指標淺複製造成 double free（Rule of 3/5）
    GradesRAII(const GradesRAII&) = delete;
    GradesRAII& operator=(const GradesRAII&) = delete;

    void addGrade(double grade) {
        if (next >= size)
            throw std::out_of_range("grades buffer full");
        grades[next++] = grade;
    }
    double getAverage() const {
        if (next == 0)
            return 0.0;
        double sum = 0.0;
        for (int i = 0; i < next; ++i) {
            if (grades[i] < 0)
                throw std::invalid_argument("negative score");
            sum += grades[i];
        }
        return sum / next;
    }
};

// --- 2. Modern C++ Rule of Zero：直接用標準庫 RAII 容器 std::vector ---
class GradesModern {
private:
    std::vector<double> grades;
public:
    void addGrade(double grade) { grades.push_back(grade); }
    double getAverage() const {
        if (grades.empty())
            return 0.0;
        double sum = 0.0;
        for (double g : grades) {
            if (g < 0)
                throw std::invalid_argument("negative score");
            sum += g;
        }
        return sum / static_cast<double>(grades.size());
    }
};

int main() {
    std::cout << "=== 1. 自訂 RAII（正常路徑）===\n";
    {
        GradesRAII g(3);
        g.addGrade(90.0);
        g.addGrade(85.0);
        g.addGrade(95.0);
        double avg = g.getAverage();
        std::cout << "Average score is " << avg << '\n';
    }

    std::cout << "\n=== 2. 自訂 RAII（例外路徑：自動釋放且無 double free）===\n";
    try {
        GradesRAII g(3);
        g.addGrade(90.0);
        g.addGrade(-5.0);
        g.addGrade(80.0);
        double avg = g.getAverage();
        std::cout << "Average score is " << avg << '\n';
    } catch (const std::invalid_argument& ex) {
        std::cout << "caught: " << ex.what() << '\n';
    }

    std::cout << "\n=== 3. Modern C++ std::vector（Rule of Zero）===\n";
    try {
        GradesModern gm;
        gm.addGrade(90.0);
        gm.addGrade(-5.0);
        double avg = gm.getAverage();
        std::cout << "Average score is " << avg << '\n';
    } catch (const std::invalid_argument& ex) {
        std::cout << "caught: " << ex.what() << '\n';
    }
    return 0;
}
