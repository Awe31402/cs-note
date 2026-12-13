// ⚠ 錯誤示範：對應原書 Listing 10.8（Ch10 §10.5 Mistake 77）
// 呼叫端把動態陣列交給 Grades 接管，卻在 catch 區塊又手動 delete[] 一次 -> Double Free (UB)。
#include <iostream>
#include <stdexcept>

class Grades {
private:
    int size;
    double* grades;
public:
    // 接收外部配置的裸指標並宣稱接管所有權
    Grades(int size, double* grades) : size(size), grades(grades) {}
    ~Grades() {
        std::cout << "~Grades() deleting grades\n";
        delete[] grades;
    }
    double getAverage() const {
        if (size == 0)
            return 0.0;
        double sum = 0.0;
        for (int i = 0; i < size; ++i) {
            if (grades[i] < 0)
                throw std::invalid_argument("negative score");
            sum += grades[i];
        }
        return sum / size;
    }
};

int main() {
    const int count = 3;
    double* scores = new double[count]{90.0, -5.0, 80.0};

    try {
        Grades g(count, scores);
        std::cout << "Average score is " << g.getAverage() << '\n';
    } catch (const std::invalid_argument& ex) {
        std::cout << "caught: " << ex.what() << '\n';
        // ⚠ 錯誤：離開 try 時 ~Grades() 已經 delete[] scores，此處觸發 Double Free (UB)
        delete[] scores;
    }
    return 0;
}
