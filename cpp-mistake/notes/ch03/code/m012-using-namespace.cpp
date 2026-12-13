// using namespace std; 讓你的名字跟標準函式庫撞名
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

int count = 0;          // 自己的全域計數器……std 裡也有 std::count

int main() {
    vector<int> v{1, 2, 3};
    ++count;            // 編譯器：你說的是哪個 count？
    cout << count << '\n';
}
