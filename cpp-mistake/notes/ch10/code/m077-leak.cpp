// ⚠ 錯誤示範：對應原書 Listing 10.7（Ch10 §10.5 Mistake 77）
// 建構子配置動態陣列後，遇到負分拋出例外卻未釋放 grades -> 記憶體洩漏。
#include <iostream>
#include <stdexcept>

class Grades {
private:
    int size;
    double* grades;
    double average;
public:
    Grades(int size, const double* grades)
        : size(size), grades(nullptr), average(0.0) {
        if (size == 0)
            return;
        // 先配置動態陣列
        this->grades = new double[size];
        for (int i = 0; i < size; ++i) {
            if (grades[i] < 0)
                // ⚠ 拋出例外前未 delete[] this->grades，建構失敗也不會執行 ~Grades()
                throw std::invalid_argument("negative score");
            this->grades[i] = grades[i];
        }
        double sum = 0.0;
        for (int i = 0; i < size; ++i)
            sum += this->grades[i];
        average = sum / size;
    }
    ~Grades() { delete[] grades; }
    double getAverage() const { return average; }
};

int main() {
    const int count = 3;
    double* scores = new double[count]{90.0, -5.0, 80.0};

    try {
        Grades g(count, scores);
        std::cout << "Average score is " << g.getAverage() << '\n';
    } catch (const std::invalid_argument& ex) {
        std::cout << "caught: " << ex.what() << '\n';
    }
    delete[] scores;
    return 0;
}
