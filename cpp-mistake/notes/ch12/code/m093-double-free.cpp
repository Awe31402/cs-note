// ⚠ 錯誤示範：delete 後未置空，導致第二次 delete 觸發 double-free (UB)
#include <iostream>

int main() {
    int* count = new int(42);
    std::cout << "count = " << *count << '\n';

    delete count;
    // ⚠ 忘記 count = nullptr;，後續清理路徑再次 delete 同一位址 -> double-free
    delete count;
    return 0;
}
