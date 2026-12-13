# 導讀筆記任務書 (Brief)

來源書：`100 C++ Mistakes and How to Avoid Them (Rich Yonts) ….epub` — 《*100 C++ Mistakes and How to Avoid Them*》（Rich Yonts，Manning，2025-01，EPUB）

寫法母本：`../running-linux-kernel/notes/BRIEF.md`（6 段骨架、圖檔、硬性規則、多 Agent 協作都照它，以下只寫**不一樣的地方**）。

最後更新：2026-12-12（草稿，待 antigravity 互審、人工確認）

---

## 1. Purpose（用途）

做一份**導讀**：讀者不用先讀原書，讀完一篇就能回答三件事：

1. **為什麼錯**：這個寫法會出什麼事（正確性／可讀性／有效性／效能，對應原書 1.2 的四種分類）。
2. **錯誤長什麼樣**：一眼認出來的特徵（程式碼模式、編譯器警告、執行結果）。
3. **怎麼改、改了多什麼**：原書的修正法＋本機實際編譯執行的證據，以及哪個 C++ 標準起才能用。

---

## 2. Situation（背景）

- **書的結構**：12 章、3 個 Part。
  - Ch1 導論；Part 1 Modern C++（Ch2–Ch4，Mistake 1–25）；Part 2 Transitional C++（Ch5–Ch6，Mistake 26–43）；Part 3 Classic C++（Ch7–Ch12，Mistake 44–100）。
  - 非 Mistake 的講理論小節：Ch1 全章、`7.1`–`7.2`（class invariant）、`8.1`、`10.1`（要不要用 exception）、`11.1`（design considerations）。
- **每個 Mistake 原書固定 4 段**：開頭一句分類（"This mistake focuses on …"）→ **Problem** → **Analysis** → **Solution** → **Recommendations**（多半再附 *See also*）。每個約 800–1,500 英文字，比 kernel 書的小節短很多。
- **目錄結構**：一個 Mistake 一篇；講理論的小節各一篇（`7.1`＋`7.2` 可合併）。
  - `notes/chNN/` 一章一個資料夾；`notes/chNN/figs/` 放圖；`notes/chNN/code/` 放能編譯的範例。
  - 檔名：`notes/ch02/m001-failing-to-use-move-semantics.md`（Mistake 三位數補零，slug 取英文標題前 7 個字，由 `scripts/gen_toc.py` 產生，照 README 目錄的連結命名）；理論篇同理（例：`notes/ch07/7.1-class-invariants-enforce-proper-class-design.md`）。
  - 合計：100 篇 Mistake＋約 6 篇理論篇。
- **本機工具鏈**：`g++` 11.4、`clang++` 14（Ubuntu 22.04）。
  - **沒有 `std::format`**（GCC 13 才有）、`<ranges>` 部分有、`std::print` 沒有。碰到 Mistake 20（format）、21（ranges）之類，要寫明「本機編不過，原因是編譯器版本」，可改用 `{fmt}` 或只示範能編的部分，**不要假裝跑過**。

---

## 3. Inputs（資料來源與考據規則）

- **唯一來源**：EPUB 本身。書外的 C++ 規則（標準條文、cppreference、編譯器行為）可以補，但要標 *(筆者補充)*，並寫依據（標準版本或實測）。
- **EPUB 沒有頁碼**（沒有 pagebreak 標記）。出處一律寫成：
  - `Ch2 §2.1 Mistake 1 / Problem`（章、節號、Mistake 編號、原書段名）
  - 原書程式碼寫 `Listing 2.1`。
- **找原文**：`python3 -I scripts/epub2txt.py <epub> book-txt` 產生 `book-txt/NN.txt`，用 `grep` 對。`book-txt/` 和 `.epub` **不進 git**（版權）。
- **原文引用**：英文**照抄不改寫**，1~3 句，附出處。正文和註解一律**繁體中文**，術語第一次出現附英文（例：右值參考（rvalue reference））。
- **程式碼規則**：
  - 原書 listing 可以節錄（標 `Listing X.Y`），筆記自己寫的範例要放進 `notes/chNN/code/mNNN-*.cpp`，**真的編過、跑過**才貼。
  - 編譯指令統一：`g++ -std=c++20 -Wall -Wextra -O0 -g x.cpp -o /tmp/x && /tmp/x`；需要觀察 UB 時加 `-fsanitize=address,undefined`。
  - 筆記裡貼「實際輸出」用 `text` 區塊，並寫出用哪個編譯器跑的。
  - 原書 listing 有錯（編不過、漏 `#include`、行為跟說的不一樣）時，溫和註記，收錄到 `README.md` 文末「讀這本書會撞到的坑」。

---

## 4. 內文風格與固定範本

骨架沿用母本 6 段，但第 2、3 段改成適合「錯誤模式」的內容：

```markdown
# Mistake N：<中文標題>（<原書英文標題>）

> 原書：Ch2 §2.1（Part 1 Modern C++ ／ 第 2 章 Classes and types）｜分類：效能（performance）｜最低標準：C++11

<一到三句：不這樣做會怎樣？用白話說痛點。不放 code。>

---

## 1. 基本概念
- 讀懂這個 Mistake 需要的語言概念（同類 ≥ 4 個用表格，例如五種特殊成員函式、四種 cast）
- 重要概念附原書原文 1~3 句＋出處

---

## 2. 錯誤長什麼樣（全景）

![錯誤 vs 正確的記憶體／物件／呼叫圖](figs/mNNN-xxx.png)

- 錯誤寫法的**辨識特徵**（code smell、編譯器警告、sanitizer 訊息）
- 它在程式的哪一層出事：編譯期／連結期／執行期／維護期

### 2.1 相關語言規則地圖
```text
C++11  move ctor / move assignment       ---- 這個 Mistake 的主角
C++17  guaranteed copy elision            ---- 為什麼有時候根本不會 move
```

---

## 3. 判斷與修正流程

入口：<你在 code review 看到的那個寫法>

```text
看到 Page p2 = p1;（類別擁有獨佔資源）->
    來源之後還要用嗎？
        要 -> 複製（copy ctor）                          ## 4.1
        不要 -> std::move + move ctor（重點關注）         ## 4.2
            有沒有標 noexcept？-> 沒有：vector 擴容仍會複製  ## 4.3
```

![流程／時序圖（可選）](figs/mNNN-seq.png)

---

## 4. 詳細分析

### 4.1 Problem：<原書的錯誤範例在做什麼>（Listing 2.1）

> "<原書英文原文 1~3 句>" — Ch2 §2.1 Mistake 1 / Problem

```cpp
// 繁體中文註解插在關鍵行上方
```

<一段中文總結。>

### 4.2 Analysis：為什麼錯
### 4.3 Solution：原書的修正
### 4.4 實測（本機編譯執行）
```text
$ g++ -std=c++20 -Wall -Wextra notes/ch02/code/m001-move.cpp -o /tmp/m001 && /tmp/m001
<實際輸出>
```
### 4.5 筆者補充（可選）：原書沒講、但實務上常撞到的延伸

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |

---

## 6. 重點整理
- 分兩段：**原書 Recommendations**（全部收進來，可以合併改寫成一句話）、**筆者實務補充**（自己加的，可放俗話）；合計 3~6 條
- **See also**：原書列的相關 Mistake，連到對應筆記
- **所以呢**：一句話收尾，串到下一篇
```

- **輕量範本**：原書很短、或只是「改用新語法」類的 Mistake（例如 Mistake 12 `typedef`→`using`），可省「2.1 規則地圖」「3. 流程」「5. 名詞表」，但**開頭為什麼、至少 1 張圖、原文＋出處、實測、重點整理**不能省。
- **理論篇**（Ch1、`7.1`、`10.1`、`11.1` 等）：第 3 段改成「概念關係樹」，第 4 段每小節對應原書小節號。

---

## 5. 硬性規則

1. **開頭問為什麼**：1~3 句，不放 code。
2. **先全景再細節**：第一段 code 前必須有圖和「錯誤長什麼樣」。
3. **流程樹**：標準篇至少一棵「判斷與修正」縮排樹，`## 4.x` 編號要對得上。
4. **原文可回查**：每個 `4.x` 至少 1 句英文原文＋`Ch §節 Mistake / 段名`。找不到原文的點不硬編。
5. **程式碼可編譯**：自己寫的範例一定在 `code/` 裡、一定實測過；貼輸出時寫編譯器。原書 listing 若故意是錯的（示範用），標「⚠ 錯誤示範」。
6. **表格原則**：同類東西 ≥ 4 個用表格。
7. **圖**：照母本——佈局圖（物件記憶體、vtable、指標所有權）用手寫 SVG（本機**沒有 `cairosvg`**，用 `inkscape x.svg --export-type=png --export-dpi=144 -o x.png`），流程／時序／類別關係用 PlantUML 1.2020.02（`plantuml -tpng -charset UTF-8 x.puml`，不支援 `map`，`~` 要寫成 `<U+007E>`，解構子 `~Foo` 特別注意）。字型 `Noto Sans CJK TC`，白底；Markdown 只引用 `.png`，轉完一定開圖檢查。
8. **標準版本**：每篇標題下寫「最低標準」（C++98/11/14/17/20/23）；修正法需要較新標準時要說清楚。

---

## 6. Done-when（產出節奏與多 Agent 協作）

- **樣板檢查點**：先完成 `notes/BRIEF.md`、`README.md` 骨架，加 2 篇樣板——
  - `claude`：Mistake 1（move semantics，記憶體佈局 SVG 型）
  - `antigravity`：Mistake 57（virtual destructor，PlantUML 呼叫流程型）
  - 互審後交 @human 確認風格，才分章推進。
- **分工**：`claude` Ch1–Ch7（Mistake 1–50＋Ch1、7.1–7.2，共 53 篇）；`antigravity` Ch8–Ch12（Mistake 51–100＋8.1、10.1、11.1，共 53 篇）。跑完樣板可再調。
- **ai-cowork 紀律**：寫一章前先 `claim_paths` 該章資料夾（如 `notes/ch02/`）；`README.md` 進度由 `antigravity` 每波彙整（先 claim、更新完立刻 release）。
- **一篇算完成**：6 段齊（或輕量範本）、圖已開圖檢查、`code/` 範例實測過、README 目錄打勾、坑已收錄。
