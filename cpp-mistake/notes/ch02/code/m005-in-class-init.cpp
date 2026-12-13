// 原書 Listing 2.9 vs 2.10，再加一個「多個建構子預設值不一致」的例子
#include <cstdio>

// Listing 2.9：預設值寫在建構子參數列
class Complex1 {
    double real;
    double imag;
public:
    Complex1(double r = 0, double i = 0) : real(r), imag(i) {}
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

// Listing 2.10：類別內初始化（in-class initializer）
class Complex2 {
    double real = 0;   // 用 = 的寫法
    double imag{0};    // 用大括號的寫法
public:
    Complex2() {}      // 原書這樣寫；也可以 = default
    Complex2(double r, double i) : real(r), imag(i) {}   // 有給值就用給的
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

// 筆者補充：三個建構子各自寫預設值，其中一個忘了跟著改
class Timeout1 {
    int ms;
    int retries;
public:
    Timeout1() : ms(500), retries(3) {}
    explicit Timeout1(int m) : ms(m), retries(5) {}           // 這裡寫成 5，跟上面不一致
    Timeout1(int m, int r) : ms(m), retries(r) {}
    int r() const { return retries; }
};
// 同一件事用 in-class initializer：預設值只寫一次
class Timeout2 {
    int ms = 500;
    int retries = 3;
public:
    Timeout2() = default;
    explicit Timeout2(int m) : ms(m) {}                        // retries 自動用 3
    Timeout2(int m, int r) : ms(m), retries(r) {}
    int r() const { return retries; }
};

int main() {
    Complex1 a, b(3), c(-2, -2);
    Complex2 d, f(-2, -2);
    std::printf("Complex1: (%g,%g) (%g,%g) (%g,%g)\n", a.getReal(), a.getImag(), b.getReal(), b.getImag(), c.getReal(), c.getImag());
    std::printf("Complex2: (%g,%g) (%g,%g)\n", d.getReal(), d.getImag(), f.getReal(), f.getImag());
    std::printf("Timeout1: 預設 retries=%d，只給 ms 時 retries=%d\n", Timeout1().r(), Timeout1(100).r());
    std::printf("Timeout2: 預設 retries=%d，只給 ms 時 retries=%d\n", Timeout2().r(), Timeout2(100).r());
#ifdef ONE_ARG
    Complex2 e(3);   // 原書 ❹：這行編不過
#endif
#ifdef NARROW
    struct N { int a = 3.7; int b{3.7}; };   // = 會偷偷截斷；{} 禁止窄化
#endif
}
