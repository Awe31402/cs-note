// 對應原書 Listing 10.6（手動清理）與 Modern C++ RAII 修正版（Ch10 §10.4 Mistake 76）
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

// --- 1. 原書 Listing 10.6：拋例外前手動 delete[] text ---
namespace manual_fix {

class OneLiner {
private:
    std::string filename;
    char* text;
public:
    OneLiner(const std::string& filename) : filename(filename), text(nullptr) {
        text = new char[64];
        std::cout << filename << " allocated\n";
        std::ifstream file(filename.c_str());
        if (file.fail()) {
            // 拋出例外前先手動釋放已配置的動態資源
            std::cout << filename << " deallocated dynamic memory\n";
            delete[] text;
            throw std::string("file " + filename + " inaccessible");
        }
        file.getline(text, 64);
    }
    ~OneLiner() {
        std::cout << filename << " ~deallocated\n";
        delete[] text;
    }
    char* getText() const { return text; }
};

class Page {
private:
    std::string title;
    char* header;
    char* footer;
public:
    Page(const std::string& title,
         const std::string& headerfile,
         const std::string& footerfile)
        : title(title), header(nullptr), footer(nullptr) {
        try {
            OneLiner head(headerfile);
            header = head.getText();
            OneLiner foot(footerfile);
            footer = foot.getText();
        } catch (const std::string& ex) {
            std::cout << ex << '\n';
        }
    }
};

} // namespace manual_fix

// --- 2. Modern C++ RAII 解法：std::unique_ptr<char[]> + std::string ---
namespace raii_fix {

class OneLiner {
private:
    std::string filename;
    // 以 RAII 智慧指標持有動態陣列：即使建構子拋例外，已建構完成的成員仍會自動解構
    std::unique_ptr<char[]> text;
public:
    OneLiner(const std::string& filename)
        : filename(filename), text(std::make_unique<char[]>(64)) {
        std::cout << filename << " allocated (unique_ptr)\n";
        std::ifstream file(filename);
        if (!file) {
            // 不必手動 delete[]：堆疊展開會自動呼叫 text 的解構子釋放 64 bytes
            throw std::runtime_error("file " + filename + " inaccessible");
        }
        file.getline(text.get(), 64);
    }
    // Rule of Zero：無須自訂解構子
    std::string getText() const { return std::string(text.get()); }
};

class Page {
private:
    std::string title;
    std::string header;
    std::string footer;
public:
    Page(const std::string& title,
         const std::string& headerfile,
         const std::string& footerfile)
        : title(title) {
        try {
            OneLiner head(headerfile);
            // 複製內容為獨立 std::string，不再留下懸置指標
            header = head.getText();
            OneLiner foot(footerfile);
            footer = foot.getText();
        } catch (const std::exception& ex) {
            std::cout << ex.what() << '\n';
        }
    }
    const std::string& getHeader() const { return header; }
};

} // namespace raii_fix

int main() {
    const std::string headerPath = "/tmp/m076_header.txt";
    const std::string footerPath = "/tmp/m076_footer_missing.txt";

    {
        std::ofstream out(headerPath);
        out << "Chapter 10 Header\n";
    }
    std::remove(footerPath.c_str());

    std::cout << "=== 1. 原書 Listing 10.6：拋例外前手動 delete[] ===\n";
    manual_fix::Page p1("Introduction to C++", headerPath, footerPath);

    std::cout << "\n=== 2. Modern C++ RAII：unique_ptr 自動釋放且無懸置指標 ===\n";
    raii_fix::Page p2("Introduction to C++", headerPath, footerPath);
    std::cout << "saved header: " << p2.getHeader() << '\n';

    std::remove(headerPath.c_str());
    return 0;
}
