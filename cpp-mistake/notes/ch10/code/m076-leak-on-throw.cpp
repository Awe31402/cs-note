// ⚠ 錯誤示範：對應原書 Listing 10.5（Ch10 §10.4 Mistake 76）
// 示範建構子配置動態記憶體後拋出例外，因物件尚未完全建構，解構子不會被呼叫而洩漏記憶體。
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

class OneLiner {
private:
    std::string filename;
    char* text;
public:
    OneLiner(const std::string& filename) : filename(filename), text(nullptr) {
        // 先配置 64 bytes 動態記憶體
        text = new char[64];
        std::cout << filename << " allocated\n";
        std::ifstream file(filename.c_str());
        if (file.fail()) {
            // ⚠ 直接拋出例外：此時物件尚未建構完成，~OneLiner() 不會執行，text 永遠洩漏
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
            // head 成功建構完成，離開 try 區塊時 ~OneLiner() 會釋放它的 text
            OneLiner head(headerfile);
            header = head.getText(); // ⚠ 離開 try 後 header 也將成為懸置指標
            // foot 在建構子內開檔失敗並拋例外，~OneLiner() 不會被呼叫 -> 洩漏 64 bytes
            OneLiner foot(footerfile);
            footer = foot.getText();
        } catch (const std::string& ex) {
            std::cout << ex << '\n';
        }
    }
};

int main() {
    const std::string headerPath = "/tmp/m076_header.txt";
    const std::string footerPath = "/tmp/m076_footer_missing.txt";

    // 建立暫存 header 檔，並確保 footer 檔不存在以重現開檔失敗
    {
        std::ofstream out(headerPath);
        out << "Chapter 10 Header\n";
    }
    std::remove(footerPath.c_str());

    Page chapter("Introduction to C++", headerPath, footerPath);

    std::remove(headerPath.c_str());
    return 0;
}
