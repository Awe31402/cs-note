// 正確寫法：對應原書 Ch10 §10.9 Mistake 81（Listing 10.18）與 Modern C++ 寫法
#include <exception>
#include <iostream>
#include <string>

struct DerivedException : public std::exception {
    static inline int ctor_count = 0;
    static inline int copy_count = 0;
    static inline int move_count = 0;
    static inline int dtor_count = 0;

    std::string message;
    explicit DerivedException(std::string msg = "DerivedException")
        : message(std::move(msg)) {
        ++ctor_count;
    }
    DerivedException(const DerivedException& other)
        : std::exception(other), message(other.message) {
        ++copy_count;
    }
    DerivedException(DerivedException&& other) noexcept
        : std::exception(other), message(std::move(other.message)) {
        ++move_count;
    }
    ~DerivedException() noexcept override { ++dtor_count; }
    const char* what() const noexcept override { return message.c_str(); }

    static void reset_counts() { ctor_count = copy_count = move_count = dtor_count = 0; }
    static void print_counts(const char* tag) {
        std::cout << "  [" << tag << "] ctor=" << ctor_count
                  << ", copy=" << copy_count
                  << ", move=" << move_count
                  << ", dtor=" << dtor_count << '\n';
    }
};

void throw_named_local() {
    DerivedException de("DerivedException (named local)");
    // 傳值拋出區域變數：編譯器優先套用移動建構或複製省略至例外物件
    throw de;
}

void throw_temporary() {
    // 更佳：直接拋出匿名暫時物件，直接在例外緩衝區原位建構（零額外複製）
    throw DerivedException("DerivedException (temporary)");
}

void middleware_rethrow() {
    try {
        throw_temporary();
    } catch (const std::exception& ex) {
        std::cout << "  [middleware] logging: " << ex.what() << '\n';
        // 使用空 throw; 原封不動重新拋出原始衍生例外（不可寫 throw ex; 否則會切片！）
        throw;
    }
}

int main() {
    std::cout << "=== 1. 原書 Listing 10.18：傳值拋出 + const reference 捕捉 ===\n";
    DerivedException::reset_counts();
    try {
        throw_named_local();
    } catch (const std::exception& ex) {
        std::cout << "  what() = " << ex.what() << '\n';
    }
    DerivedException::print_counts("named_local + const&");

    std::cout << "=== 2. 直接拋出暫時物件 + const reference 捕捉 ===\n";
    DerivedException::reset_counts();
    try {
        throw_temporary();
    } catch (const std::exception& ex) {
        std::cout << "  what() = " << ex.what() << '\n';
    }
    DerivedException::print_counts("temporary + const&");

    std::cout << "=== 3. 中繼層記錄後以 throw; 重新拋出（保留多型型別）===\n";
    DerivedException::reset_counts();
    try {
        middleware_rethrow();
    } catch (const std::exception& ex) {
        std::cout << "  [main] what() = " << ex.what() << '\n';
    }
    DerivedException::print_counts("rethrow + const&");

    return 0;
}
