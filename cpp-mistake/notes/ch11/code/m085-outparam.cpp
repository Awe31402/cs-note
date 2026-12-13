// ⚠ 錯誤示範（節錄改寫自原書 Listing 11.7，補上標頭檔並補充指標版對照）
#include <iostream>

// 原書 Listing 11.7：透過非 const 參考當作輸出參數（output parameter）
int divide_ref(int value, int divisor, int& remainder) {
    remainder = value % divisor;
    return value / divisor;
}

// 指標版本：同樣是輸出參數，語法更囉嗦且還得提防空指標
int divide_ptr(int value, int divisor, int* remainder) {
    if (remainder != nullptr) {
        *remainder = value % divisor;
    }
    return value / divisor;
}

int main() {
    int x = 42;
    int y = 4;

    // 呼叫端必須先宣告未初始化的變數 r，從呼叫行很難一眼看出 r 會被寫入
    int r;
    int q = divide_ref(x, y, r);
    std::cout << "[ref out-param] " << x << " divided by " << y
              << " is " << q << " with remainder " << r << '\n';

    int r2 = 0;
    int q2 = divide_ptr(x, y, &r2);
    std::cout << "[ptr out-param] " << x << " divided by " << y
              << " is " << q2 << " with remainder " << r2 << '\n';
    return 0;
}
