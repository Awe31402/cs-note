# 雙書逐章導讀筆記製作 Brief

> 這份 brief 定義 `reading-notes/` 的製作規格。先產出兩份樣本章（`thareja/ch12-heaps.md` 與 `clrs/ch06-heapsort.md`）供確認，確認後再依相同模子分批完成其餘章節與 `reading-notes/README.md` 總地圖。

## 1. Purpose（目的）

這套筆記用於**總複習與建立資料結構／演算法的完整知識樹**，目標是**代替逐頁翻讀原書**。

讀者讀完每一章的獨立導讀後，應該能說出：
- 這章在解決什麼問題、為什麼需要它（知識演進動機）
- 本章的核心觀念、資料結構設計、演算法思想與重要定理
- 書中各結構／演算法的取捨、複雜度與適用場景
- 這章在整棵知識樹中的前後位置，以及對應到本專案哪份 C 實作

不是用來貼上編譯的教學程式碼大全（本專案 `01`–`34` 已有完整可編譯測試的 C 實作與 LeetCode 題解），因此這裡重點放在**吸收兩本書的精華框架與理論脈絡**。

## 2. Situation（背景與讀者設定）

- **書一（Thareja）**：*Data Structures Using C*, 2nd ed.，Reema Thareja，Oxford University Press（`Data Structures - Reema Thareja.pdf`，557 頁，16 章 + 7 附錄）
  - 定位：偏 C 語言資料結構實作、記憶體配置圖解、逐步範例與教學導向。
- **書二（CLRS）**：*Introduction to Algorithms*, 4th ed.，Cormen / Leiserson / Rivest / Stein，MIT Press，2022（`Algorithms2022.pdf`，1,677 頁，7 篇 35 章 + 4 附錄）
  - 定位：偏演算法設計典範、漸近與攤還分析、正確性證明（Loop Invariant）、數學定理推導，使用偽代碼。
- **讀者設定**：
  - **C 語言已熟**：基本語法、指標、`struct`、`malloc`/`free`、陣列索引等不用從頭教學，帶過即可。
  - **演算法理論與數學證明需要白話直覺**：遞迴式求解、Master Theorem、機率分析、攤還分析（勢能法）、圖論正確性證明、NP 歸約等，第一次出現時用白話講清直覺與「證明最關鍵的那一步」。
- **筆記語言**：繁體中文，關鍵術語首次出現附英文原名。
- **引用語言**：英文原文逐字照抄，附頁碼。
- **輸出格式**：純 Markdown（**不產出 HTML**）。

## 3. Inputs（來源與查核規則）

- **唯一正文來源**：
  - `thareja/*.md` 正文只取自 `Data Structures - Reema Thareja.pdf`
  - `clrs/*.md` 正文只取自 `Algorithms2022.pdf`
  - 撰寫前以 `pdftotext` / `pypdf` 抽取對應章節純文字，逐字核對每段英文引用與頁碼。
- **忠於原書**：正文中不引入外部資料。書中沒寫的，標註「書中未提」，不推測、不用外部知識偷渡補完。
- **引用逐字**：英文引用必須與 PDF 原文一致，不改寫、不翻譯後再回譯（僅修明顯斷行連字號）。
- **頁碼規範**：
  - **Thareja**：採**書本印刷頁碼**（`p.XX`）；每章開頭標註換算關係 `PDF 頁 = 書頁 + 14`。
  - **CLRS 4e**：本份 PDF（Calibre 轉出）無印刷頁碼，統一標註 `PDF p.XXX`。
- **跨書與本專案對照**：正文保持單書純淨，統一放在章末獨立區塊 `### 知識樹定位與對應`，連結另一本書對應章節與本專案 `../../NN-topic/`。

## 4. Limits（界線與詳略分級）

### 內容界線
- **程式碼與偽代碼**：只留關鍵演算法骨架（約 5–25 行），不貼完整百行 C 程式；長程式用條列文字描述核心步驟。
- **數學證明**：保留「定理陳述 + 證明核心思路／關鍵一步」，不逐行抄滿繁瑣代數展開。
- **習題**：教科書每章動輒 30–60 題，不全文照抄，改為**精選 3–5 題最具代表性的 Exercises / CLRS Problems**（列題號、核心問法與頁碼，不附詳解）。
- **附錄處理**：
  - Thareja 附錄 A–F 濃縮為一份 `thareja/appendices.md`；**跳過附錄 G（Answers）**。
  - CLRS 附錄 A–D（數學基礎）濃縮為一份 `clrs/appendices.md` 作為數學工具速查表。
- 不評論書寫得好不好，不做主觀書評。

### 詳略兩檔分級（共 51 章 + 2 份附錄摘要）
- **完整版（約 250–400 行，8–14 個重點）**：核心資料結構與演算法章節
  - Thareja：Ch.2–4、Ch.6–15（13 章）
  - CLRS：Ch.1–24（Part I–VI 主幹）、Ch.32（String Matching）、Ch.34（NP-Completeness）（26 章）
- **精簡版（約 120–180 行，4–7 個重點）**：C 語言基礎複習與進階選讀專題
  - Thareja：Ch.1（Intro to C）、Ch.5（Structures & Unions）、Ch.16（Files）（3 章）
  - CLRS：Ch.25（Bipartite Matchings）、Ch.26–31（Parallel / Online / Matrix / LP / FFT / Number Theory）、Ch.33（ML）、Ch.35（Approximation）（9 章）
  - 兩份 `appendices.md`

## 5. Done-when（每章完成定義）

每章為獨立 `.md` 檔，包含以下固定區塊（順序不變）：

1. `# 第 N 章：英文原標題（中文標題）` + 頁碼範圍與詳略標記（`完整版` / `精簡版`）
2. `## 這章在幹嘛` — 3–5 句，講清本章動機、解決的核心問題與整章骨架
3. `## 重點 N：<標題>` — 完整版 8–14 個、精簡版 4–7 個，每個重點包含：
   - 白話中文說明（短句、重點粗體）
   - `> **原文引用（p.XX）**` 或 `> **原文引用（PDF p.XXX）**` 區塊，1–3 句英文原文
   - 必要時附：演算法骨架（fenced code block）、PNG 圖示（見下方圖示規則）、書中表格（欄位保留英文並附中文）、白話名詞解釋或定理證明直覺
   - `**要記住的觀點**：` 一句話收尾（用於關鍵重點）
4. `## 本章總結（原書收尾）`
   - Thareja：整理書末 *Points to Remember* 精華並附代表原文引用
   - CLRS：整理書末 *Chapter Notes*（演算法起源、歷史演進與文獻脈絡）並附代表原文引用
5. `## 精選習題／思考題` — 精選書中 3–5 題代表性 Exercises / Problems（附題號與頁碼）
6. `## 我的整理：本章帶走的 N 句話` — 3–5 句高度濃縮的核心心法
7. `## 知識樹定位與對應`
   - **前置依賴 → 本章 → 後續延伸**
   - **另一本書對應章節**（若有差異點，一句話點出，例如建 heap 複雜度不同）
   - **本專案實作對應**：相對連結至 `../../NN-topic/README.md`（若本專案未實作則標註「本專案未實作」）

### 格式規則
- 各重點之間用 `---` 分隔。
- 原文引用一律使用 blockquote，第一行固定為 `**原文引用（p.XX）**`（Thareja）或 `**原文引用（PDF p.XXX）**`（CLRS）。
- 程式碼／偽代碼一律使用 fenced code block 並標語言（`c` / `text`）。
- 複雜度記號使用 LaTeX 行內公式（如 `$O(n \log n)$`）或與原書一致的清晰記法。

### 製圖原則（Diagram Guidelines）

1. **禁止 ASCII Art**：所有結構圖、演算法流程圖、狀態轉換圖與知識樹圖一律以 **SVG** 或 **PlantUML** 渲染成 PNG 後，在 Markdown 中以相對路徑 `![圖說](images/chXX-slug.png)` 嵌入。
2. **工具選型**：
   - **SVG + Inkscape**（`inkscape src.svg --export-type=png --export-dpi=192 --export-filename=out.png`）：優先用於**資料結構與記憶體視覺化**（陣列切分、鏈結串列、堆積、二元樹／平衡樹、迴圈不變量等），確保左右子節點順序、索引對齊與標註位置精準可控。
   - **PlantUML**（`plantuml -tpng`）：適合**流程圖、狀態機、演算法決策樹、跨章知識樹依賴圖**等以節點連線邏輯為主的圖表。
3. **檔案位置與命名**：
   - 成品 PNG：`reading-notes/{thareja|clrs}/images/chXX-<slug>.png`（總地圖用 `reading-notes/images/`）
   - 原始碼：`reading-notes/{thareja|clrs}/images/src/chXX-<slug>.{svg|puml}`（一律保留源檔以便日後修改重繪）
4. **視覺一致性**：
   - **畫布與解析度**：純白底色 `#ffffff`，SVG 預設寬度 `960px`（192 DPI 輸出為 `1920px` 高解析度），四周留白至少 `30px`；結構標配「上方主標題（18px 粗體）+ 一行副標題（13px）」與淡灰圓角分區卡片（`#f8fafc` / `#cbd5e1`）。
   - **字型**：中文與一般文字指定 `'Noto Sans CJK TC', 'Noto Sans CJK HK', 'DejaVu Sans', sans-serif`；程式碼與陣列索引指定 `'DejaVu Sans Mono', monospace`，避免渲染出缺字方塊。
   - **統一色盤**：
     - 主結構／根節點：藍（`#2563eb` / `#eff6ff`）
     - 次結構／葉節點：灰（`#64748b` / `#f1f5f9`）
     - 目標／最小／已完成區：綠（`#16a34a` / `#dcfce7`）
     - 標記／暫存／條件分支：琥珀黃（`#d97706` / `#fef3c7`）
     - 交換／剪枝／衝突操作：紅（`#dc2626` / `#fee2e2`）
5. **張數原則**：
   - **完整版章節**：1–3 張高價值圖表，挑最能幫助「一眼看懂結構或不變量」的關鍵概念繪製，不為畫而畫。
   - **精簡版章節**：0–1 張，僅在核心概念高度仰賴視覺直覺時繪製。
6. **渲染後必做驗收（Visual QA）**：
   - 每張 PNG 產出後**必須實際開圖檢視**，確認無文字截斷、線條／箭頭壓字、文字貼邊超出卡片或中文字型缺字；發現瑕疵即修源檔重繪。
   - 確認 Markdown 內所有圖片相對連結均指向實際存在的 PNG。

## 6. 目錄結構與全部章節清單

```text
reading-notes/
  NOTES-BRIEF.md              # 本規格書
  README.md                   # 雙書知識樹總地圖 + 全章節進度與對照表
  images/                     # 總地圖 PNG（src/ 放原始 .svg / .puml）
  thareja/
    images/                   # Thareja 各章 PNG（images/src/ 放原始檔）
    ch01-introduction-to-c.md
    ...
    ch16-files.md
    appendices.md
  clrs/
    images/                   # CLRS 各章 PNG（images/src/ 放原始檔）
    ch01-role-of-algorithms.md
    ...
    ch35-approximation.md
    appendices.md
```

### Thareja 2nd ed.（16 章 + 附錄）— PDF 頁 = 書頁 + 14

| 章 | 檔名 | 書頁範圍 | 檔級 | 本專案對應 |
|---|---|---|---|---|
| 01 | `ch01-introduction-to-c.md` | p.1–42 | 精簡 | — |
| 02 | `ch02-intro-ds-algo.md` | p.43–65 | 完整 | `01-complexity` |
| 03 | `ch03-arrays.md` | p.66–114 | 完整 | `03-array` |
| 04 | `ch04-strings.md` | p.115–137 | 完整 | `04-string` |
| 05 | `ch05-structures-and-unions.md` | p.138–161 | 精簡 | — |
| 06 | `ch06-linked-lists.md` | p.162–218 | 完整 | `05-linked-list` |
| 07 | `ch07-stacks.md` | p.219–252 | 完整 | `06-stack`, `02-recursion` |
| 08 | `ch08-queues.md` | p.253–278 | 完整 | `07-queue` |
| 09 | `ch09-trees.md` | p.279–297 | 完整 | `15-binary-tree` |
| 10 | `ch10-efficient-binary-trees.md` | p.298–343 | 完整 | `16-bst`, `17-avl-tree`, `18-red-black-tree` |
| 11 | `ch11-multiway-search-trees.md` | p.344–360 | 完整 | `31-b-tree`, `19-trie` |
| 12 | `ch12-heaps.md` | p.361–382 | 完整（**樣本**） | `13-heap` |
| 13 | `ch13-graphs.md` | p.383–423 | 完整 | `20-bfs-dfs` ~ `26-floyd-warshall` |
| 14 | `ch14-searching-and-sorting.md` | p.424–463 | 完整 | `09`–`14` |
| 15 | `ch15-hashing-and-collision.md` | p.464–488 | 完整 | `08-hash-table` |
| 16 | `ch16-files.md` | p.489–504 | 精簡 | — |
| App | `appendices.md` | p.505–521 (A–F) | 精簡 | — |

### CLRS 4th ed.（35 章 + 附錄）— 全採 PDF 頁碼

| Part | 章 | 檔名 | PDF 頁碼 | 檔級 | 本專案對應 |
|---|---|---|---|---|---|
| I | 01 | `ch01-role-of-algorithms.md` | p.28–43 | 完整 | — |
| I | 02 | `ch02-getting-started.md` | p.44–84 | 完整 | `10-insertion-sort`, `11-merge-sort`, `09-binary-search` |
| I | 03 | `ch03-characterizing-running-times.md` | p.85–118 | 完整 | `01-complexity` |
| I | 04 | `ch04-divide-and-conquer.md` | p.119–183 | 完整 | `02-recursion`, `27-divide-and-conquer` |
| I | 05 | `ch05-probabilistic-analysis.md` | p.184–222 | 完整 | — |
| II | 06 | `ch06-heapsort.md` | p.229–254 | 完整（**樣本**） | `13-heap` |
| II | 07 | `ch07-quicksort.md` | p.255–283 | 完整 | `12-quick-sort` |
| II | 08 | `ch08-sorting-in-linear-time.md` | p.284–311 | 完整 | `14-linear-sort` |
| II | 09 | `ch09-medians-and-order-statistics.md` | p.312–338 | 完整 | — |
| III | 10 | `ch10-elementary-data-structures.md` | p.344–367 | 完整 | `03`, `05`, `06`, `07`, `15` |
| III | 11 | `ch11-hash-tables.md` | p.368–417 | 完整 | `08-hash-table` |
| III | 12 | `ch12-binary-search-trees.md` | p.418–441 | 完整 | `16-bst`, `19-trie` |
| III | 13 | `ch13-red-black-trees.md` | p.442–477 | 完整 | `17-avl-tree`, `18-red-black-tree` |
| IV | 14 | `ch14-dynamic-programming.md` | p.481–551 | 完整 | `28-dynamic-programming` |
| IV | 15 | `ch15-greedy-algorithms.md` | p.552–592 | 完整 | `29-greedy` |
| IV | 16 | `ch16-amortized-analysis.md` | p.593–628 | 完整 | — |
| V | 17 | `ch17-augmenting-data-structures.md` | p.633–654 | 完整 | `32-segment-tree`（相關） |
| V | 18 | `ch18-b-trees.md` | p.655–682 | 完整 | `31-b-tree` |
| V | 19 | `ch19-disjoint-sets.md` | p.683–714 | 完整 | `22-union-find` |
| VI | 20 | `ch20-elementary-graph-algorithms.md` | p.718–761 | 完整 | `20-bfs-dfs`, `21-topological-sort` |
| VI | 21 | `ch21-minimum-spanning-trees.md` | p.762–784 | 完整 | `23-mst` |
| VI | 22 | `ch22-single-source-shortest-paths.md` | p.785–837 | 完整 | `24-dijkstra`, `25-bellman-ford` |
| VI | 23 | `ch23-all-pairs-shortest-paths.md` | p.838–868 | 完整 | `26-floyd-warshall` |
| VI | 24 | `ch24-maximum-flow.md` | p.869–910 | 完整 | `33-max-flow` |
| VI | 25 | `ch25-bipartite-matchings.md` | p.911–963 | 精簡 | — |
| VII | 26 | `ch26-parallel-algorithms.md` | p.969–1024 | 精簡 | — |
| VII | 27 | `ch27-online-algorithms.md` | p.1025–1059 | 精簡 | — |
| VII | 28 | `ch28-matrix-operations.md` | p.1060–1097 | 精簡 | — |
| VII | 29 | `ch29-linear-programming.md` | p.1098–1131 | 精簡 | — |
| VII | 30 | `ch30-polynomials-and-fft.md` | p.1132–1163 | 精簡 | — |
| VII | 31 | `ch31-number-theoretic-algorithms.md` | p.1164–1233 | 精簡 | — |
| VII | 32 | `ch32-string-matching.md` | p.1234–1292 | 完整 | `30-kmp` |
| VII | 33 | `ch33-machine-learning-algorithms.md` | p.1293–1342 | 精簡 | — |
| VII | 34 | `ch34-np-completeness.md` | p.1343–1422 | 完整 | `34-np` |
| VII | 35 | `ch35-approximation-algorithms.md` | p.1423–1465 | 精簡 | — |
| VIII | App | `appendices.md` | p.1469–1572 (A–D) | 精簡 | — |

## 7. 製作批次規劃

| 批次 | 內容 | 份數 |
|---|---|---|
| **0（樣本）** | `thareja/ch12-heaps.md` + `clrs/ch06-heapsort.md` → 確認風格與篇幅 | 2 |
| **1（Thareja 基礎與線性）** | Thareja Ch.1–8 | 8 |
| **2（Thareja 樹、圖、排序、雜湊與附錄）** | Thareja Ch.9–11, 13–16 + Appendices | 8 |
| **3（CLRS Part I–II 基礎與排序）** | CLRS Ch.1–5, 7–9 | 8 |
| **4（CLRS Part III–IV 資料結構與設計典範）** | CLRS Ch.10–16 | 7 |
| **5（CLRS Part V–VI 進階資料結構與圖論）** | CLRS Ch.17–25 | 9 |
| **6（CLRS Part VII–VIII 選讀專題與附錄）** | CLRS Ch.26–35 + Appendices | 11 |
| **7（總地圖收尾）** | `reading-notes/README.md`（完整知識樹 + 閱讀路線 + 全連結檢查） | 1 |
