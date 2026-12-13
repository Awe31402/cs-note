// ⚠ 錯誤示範：將衍生類別陣列傳給接收基底類別陣列的函式（原書 Listing 8.19，補上 #include <iostream>）
#include <iostream>

const int SIZE = 4;

class B {
private:
    int n;
public:
    B(int n = 0) : n(n) {}
    // ⚠ 刻意不設為 virtual 以展示完整問題（就算加上 virtual 仍無法解決陣列步幅錯誤！）
    ~B() { std::cout << "destroying B\n"; }
    int getN() const { return n; }
};

class D : public B {
    int m;
public:
    D() : B(0), m(1) {}
    ~D() { std::cout << "destroying D\n"; }
};

// ⚠ 以 sizeof(B) 為步幅索引陣列，傳入 D[] 會讀到錯位記憶體（UB）
void printArray(const B a[]) {
    for (int i = 0; i < SIZE; ++i)
        std::cout << a[i].getN() << '\n';
}

// ⚠ 以基底類別指標 delete[] 衍生類別陣列屬未定義行為（UB）
void deleteArray(const B a[]) {
    delete[] a;
}

int main() {
    std::cout << "sizeof(B) = " << sizeof(B)
              << ", sizeof(D) = " << sizeof(D) << '\n';

    B* bs = new B[SIZE];
    printArray(bs);
    deleteArray(bs);

    D* ds = new D[SIZE];
    printArray(ds);
    deleteArray(ds);
    return 0;
}
