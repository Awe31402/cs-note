# 第 1 章：The Role of Algorithms in Computing（演算法在計算中的角色）

> 對應原書 PDF p.28–43｜**完整版**

## 這章在幹嘛

第 1 章是整本 CLRS 的總導覽，先不寫任何程式碼或數學證明，而是直接回答三個根本問題：**什麼是演算法？為什麼值得學演算法？演算法相對於其他電腦技術（硬體、GUI、網路、機器學習）扮演什麼角色？**

整章分成兩大節，由概念定義一路推進到工程價值：

1. **Algorithms（1.1 節）**：嚴格區分「計算問題」與「問題實例」、定義正確性與可控錯誤率、展開全書要處理的經典問題光譜、介紹資料結構與設計技術的定位，並提前預告 **NP-Complete 難題** 與 **平行／線上計算模型**。
2. **Algorithms as a technology（1.2 節）**：用「慢 1,000 倍電腦跑 Merge Sort 完勝超快電腦跑 Insertion Sort」的震撼實例，證明**演算法成長率遠勝硬體算力與常數優化**，並釐清演算法與現代技術（包含第 4 版新增的機器學習與資料科學）之間的深層關係。

---

## 重點 1：演算法定義、計算問題與問題實例（Instance）

CLRS 先從非正式但精準的角度界定 **演算法（algorithm）**：任何明確定義的計算程序，在**有限時間內**接受某個值（或一組值）作為輸入，並產出某個值（或一組值）作為輸出。

> **原文引用（PDF p.28）**
> "Informally, an algorithm is any well-defined computational procedure that takes some value, or set of values, as input and produces some value, or set of values, as output in a finite amount of time. An algorithm is thus a sequence of computational steps that transform the input into the output."

書中緊接著區分兩個極易混淆的層次（PDF p.28–29）：
- **計算問題（computational problem）**：用一般性的規格定義「輸入與輸出之間期望的關係」，通常涵蓋**任意大規模**的輸入。
- **問題實例（instance of a problem）**：滿足問題規格限制的一組**具體輸入**（註腳 1 補充：當語境已清楚時，人們常直接把 instance 簡稱為 problem）。

以全書最常用的入門範例——**排序問題（sorting problem）**——作正式定義（PDF p.28–29）：
- **Input**：一個含 $n$ 個數字的序列 $\langle a_1, a_2, \dots, a_n \rangle$。
- **Output**：輸入序列的一個重排（permutation）$\langle a'_1, a'_2, \dots, a'_n \rangle$，滿足單調遞增 $a'_1 \le a'_2 \le \dots \le a'_n$。
- **實例範例**：輸入 $\langle 31, 41, 59, 26, 41, 58 \rangle$，正確輸出為 $\langle 26, 31, 41, 41, 58, 59 \rangle$。

作者同時點出一個實務原則：**沒有「唯一最好」的排序演算法**。最適合特定應用的排序法取決於五個因素（PDF p.29）：
1. 待排序的元素個數
2. 元素原本已大致排序的程度
3. 元素數值上可能的限制（例如整數範圍有限）
4. 電腦的硬體架構
5. 所使用的儲存裝置類型：主記憶體、磁碟，甚至古早的磁帶（tapes）

**要記住的觀點**：問題定義「要做什麼（Input/Output 關係）」，實例是「單筆具體輸入」，演算法則是「對所有合法實例都成立的有限步驟解法」。

---

## 重點 2：演算法的「正確性（Correctness）」與可控錯誤率

什麼時候我們能說一個演算法「解決（solves）」了一個計算問題？CLRS 給出雙重條件：**必須對每一個合法輸入實例都在有限時間內終止（halts）**，且**輸出正確解答**。

> **原文引用（PDF p.29）**
> "An algorithm for a computational problem is correct if, for every problem instance provided as input, it halts—finishes its computing in finite time—and outputs the correct solution to the problem instance. A correct algorithm solves the given computational problem."

相對地，**不正確演算法（incorrect algorithm）**有兩種失敗形態：
- 在某些輸入實例上**永遠不會終止**（無窮迴圈）
- 雖然終止了，但**給出錯誤答案**

書中給出一個很有趣的反直覺補充——不正確演算法並非毫無用處，前提是你能**控制它的錯誤率**：

> **原文引用（PDF p.29）**
> "Contrary to what you might expect, incorrect algorithms can sometimes be useful, if you can control their error rate."

具體例子會在第 31 章（尋找大質數的機率性演算法）看到；除此之外，本書絕大多數時候只關注正確演算法。另外，演算法的載體不限於程式碼——它可以用**英文自然語言、電腦程式，甚至硬體電路設計**來描述，唯一要求是必須提供**精確無歧義的計算步驟規格**（PDF p.29）。

**要記住的觀點**：正確性＝「必定終止」＋「全部實例都答對」；唯有在錯誤率可被數學嚴格控制時，才會破例採用可能出錯的演算法。

---

## 重點 3：演算法解決哪些現實問題？兩大共通特徵與例外

為了讓讀者建立全書鳥瞰，1.1 節一口氣列舉了四大產業領域與四個具體問題，串起整本 CLRS 的章節版圖（PDF p.30–33）：

| 應用領域／具體問題 | 核心需求與場景 | 本書對應技術與章節 |
|---|---|---|
| **人類基因體計畫** | 辨識約 30,000 個人類基因、定序約 30 億鹼基對、比對 DNA 序列相似度 | Dynamic Programming（Ch.14） |
| **網際網路** | 尋找資料傳輸好路徑、搜尋引擎快速檢索網頁資訊 | Shortest Paths（Ch.22）、Hash Tables & String Matching（Ch.11, Ch.32） |
| **電子商務** | 保護信用卡號、密碼、對帳單隱私的公鑰密碼學與數位簽章 | Number-Theoretic Algorithms（Ch.31） |
| **製造與商業資源分配** | 油井選址最大化利潤、競選廣告投放、航空機組排班、ISP 資源配置 | Linear Programming（Ch.29） |
| **道路地圖最短路徑** | 把路網建模成圖（Graph），避開龐大候選路線找出起訖點最短距離 | Shortest Paths（Ch.22）、Part VI & Appendix B |
| **機械零件相依排序** | 依使用關係列出 $n$ 個零件的組裝順序，避免窮舉比指數更快的 $n!$ 種排列 | Topological Sorting（Ch.20） |
| **腫瘤醫學影像判讀** | 依已知良性／惡性影像相似度判斷新影像歸類 | Clustering Algorithms（Ch.33） |
| **大型文字檔壓縮** | 比較找重複字串的 LZW 壓縮與高頻字元配短位元碼的編碼法 | Huffman Coding（Ch.15） |

作者歸納出許多有趣演算法問題的**兩大共通特徵**（PDF p.32–33）：
1. **候選解極多，且絕大多數都無效**：要在不逐一暴力枚舉全部可能解的情況下找出有效解或「最佳解」，充滿挑戰。
2. **具備明確實用價值**：例如物流／鐵路公司省下人力與油錢、網路路由器加速封包轉送、導航軟體規劃行車路線。

> **原文引用（PDF p.32）**
> "They have many candidate solutions, the overwhelming majority of which do not solve the problem at hand. Finding one that does, or one that is 'best,' without explicitly examining each possible solution, can present quite a challenge."

**但這並非全部**——作者特地補上一個**例外案例**（PDF p.33）：有些演算法問題並沒有明顯的「候選解集合」，例如 **離散傅立葉轉換（discrete Fourier transform, DFT）**，將等間隔取樣的時域訊號轉成頻域（以加權正弦波總和逼近原訊號），廣泛用於訊號處理、資料壓縮，以及大整數與多項式乘法；第 30 章會介紹高效的 **快速傅立葉轉換（FFT）**，並勾勒硬體 FFT 電路設計。

![CLRS 第 1 章導覽地圖：演算法基礎、問題光譜與計算模型](images/ch01-book-problem-map.png)

**要記住的觀點**：演算法的價值在於「不用暴力掃完天文數字般的候選解，也能精準算出最佳答案」；而像 FFT 這類轉換問題，則是另一種不靠搜尋候選空間的數學加速典範。

---

## 重點 4：資料結構與設計技術——為什麼不能只把本書當食譜

演算法離不開資料組織方式。CLRS 簡潔定義了 **資料結構（data structure）** 的角色，並強調「權衡（trade-off）」思維：

> **原文引用（PDF p.33）**
> "A data structure is a way to store and organize data in order to facilitate access and modifications. Using the appropriate data structure or structures is an important part of algorithm design. No single data structure works well for all purposes, and so you should know the strengths and limitations of several of them."

接著作者指出讀這本書的正確姿勢（PDF p.33–34）：雖然可以把 CLRS 當「演算法食譜（cookbook）」查表套用，但實務上總會碰到查不到現成發表解法的問題（就像本書大量習題一樣）。因此，本書同時安排兩類章節，教你**自己設計、證明正確性並分析效率**：
- **特定問題導向章節**：例如求中位數與順序統計量（Ch.9）、最小生成樹（Ch.21）、網路最大流（Ch.24）。
- **通用設計與分析技術章節**：例如分治法 Divide-and-Conquer（Ch.2、Ch.4）、動態規劃 Dynamic Programming（Ch.14）、攤還分析 Amortized Analysis（Ch.16）。

> **原文引用（PDF p.33）**
> "Although you can use this book as a 'cookbook' for algorithms, you might someday encounter a problem for which you cannot readily find a published algorithm (many of the exercises and problems in this book, for example). This book will teach you techniques of algorithm design and analysis so that you can develop algorithms on your own, show that they give the correct answer, and analyze their efficiency."

**要記住的觀點**：資料結構沒有銀彈，演算法也不能只背現成公式；真正帶得走的能力是「挑對結構 + 掌握設計典範 + 證明正確與分析複雜度」。

---

## 重點 5：難題（Hard Problems）與 NP-Complete 的三大看點

本書大部分篇幅都在追求「高效演算法」（通常以**速度**衡量效率），但有一類現實中屢見不鮮的問題——**NP-complete 問題（Ch.34）**——至今沒有人找到能在合理時間內解完的演算法（PDF p.34–35）。

CLRS 總結了 NP-complete 問題最耐人尋味的**三大性質**：
1. **未解之謎**：從來沒人找到任一個 NP-complete 問題的高效演算法，但**也從來沒人證明過高效演算法不可能存在**。
2. **牽一髮動全身**：只要這群問題之中**任何一個**找到高效演算法，**全部** NP-complete 問題都會同時擁有高效演算法。
3. **一線之隔**：許多 NP-complete 問題與已知有高效解的問題長得極為相似，題目敘述只改一小步，已知最佳演算法的效率就天差地遠（例如最短路徑 vs. 旅行推銷員問題）。

> **原文引用（PDF p.34）**
> "First, although no efficient algorithm for an NP-complete problem has ever been found, nobody has ever proven that an efficient algorithm for one cannot exist. In other words, no one knows whether efficient algorithms exist for NP-complete problems. Second, the set of NP-complete problems has the remarkable property that if an efficient algorithm exists for any one of them, then efficient algorithms exist for all of them."

**為什麼工程師非懂不可？** 因為如果你接到一個實際上是 NP-complete 的需求，盲目硬寫精確高效解只會白費功夫；若能**證明它屬於 NP-complete**，就能果斷轉向開發高效的 **近似演算法（approximation algorithm，Ch.35）**，算出接近最優但足夠實用的解。

書中舉的具體範例是物流配送的 **旅行推銷員問題（traveling-salesperson problem, TSP）**：貨車從中央倉庫出發，送貨到多個地址後回到倉庫，要求總行駛距離最短。這問題是 NP-complete，但在特定假設下可用近似演算法高效求出接近最短的路線（PDF p.35）。

> **原書註腳補充（PDF p.43 Footnote 2）**：嚴格定義下，只有回答「是／否（yes/no）」的**決策問題（decision problem）**才能稱為 NP-complete。TSP 的決策版本問的是：「是否存在一種停靠順序，使總距離不超過給定上限？」

**要記住的觀點**：學 NP-Completeness 不是為了當數學家，而是當你撞上算不動的難題時，能辨識出問題本質，及早轉向近似演算法而非徒勞無功。

---

## 重點 6：替代計算模型——多核心平行與線上演算法

傳統演算法課程大多預設「單核循序執行」且「輸入在一開始就全部給齊」。CLRS 4e 在第 1 章特別點出兩種打破預設的現代計算模型（PDF p.35–36）：

### 1. 多核心與任務平行模型（Task-Parallel Algorithms，Ch.26）
過去我們可以指望處理器時脈年年穩定飆高，但物理極限擋住了這條路——**功率密度隨頻率呈超線性上升**，時脈拉得太高晶片就會過熱熔毀。因此現代晶片改採單晶片放多個處理「核心（cores）」，形同把多台循序電腦塞進同一顆晶片，也就是一種平行電腦。想榨出多核心效能，演算法設計階段就必須考慮平行性。

> **原文引用（PDF p.35）**
> "Physical limitations present a fundamental roadblock to ever-increasing clock speeds, however: because power density increases superlinearly with clock speed, chips run the risk of melting once their clock speeds become high enough. In order to perform more computations per second, therefore, chips are being designed to contain not just one but several processing 'cores.'"

### 2. 線上演算法（Online Algorithms，Ch.27）
許多真實系統無法等全部輸入到齊才開始算，輸入是**隨時間陸續抵達**的，演算法必須在**不知道未來會收到什麼資料**的前提下立刻做決策：
- **資料中心排程**：任務持續抵達與離開，排程器必須立刻決定何時、在哪台機器跑，卻不知道未來會有什麼工作進來。
- **網際網路路由**：路由器只能根據當下網路狀態轉送流量，無法預知後續流量從何而來。
- **醫院急診檢傷分類（triage）**：醫護人員必須當下決定先救哪位病患，無法預知稍後還會送來哪些病人與需要什麼治療。

> **原文引用（PDF p.36）**
> "Algorithms that receive their input over time, rather than having all the input present at the start, are online algorithms, which Chapter 27 examines."

**要記住的觀點**：硬體遇上散熱牆催生了多核心平行演算法（Ch.26），而資訊隨時間流動的現實則催生了未知未來下的線上演算法（Ch.27）。

---

## 重點 7：為什麼電腦夠快了還要學演算法？有限資源與效率對決

1.2 節一開頭先拋出思想實驗（PDF p.37）：**如果電腦無限快、記憶體完全免費，還需要學演算法嗎？** 答案仍是肯定的——至少你還是要確保解法會**終止且給出正確答案**（只是那時你可以挑最好寫、最符合軟體工程規範的正確做法即可）。

但現實中，電腦很快卻不是無限快，記憶體很便宜卻也不是免費或無限的；時間尤其珍貴：

> **原文引用（PDF p.37）**
> "Of course, computers may be fast, but they are not infinitely fast. Computing time is therefore a bounded resource, which makes it precious. Although the saying goes, 'Time is money,' time is even more valuable than money: you can get back money after you spend it, but once time is spent, you can never get it back. Memory may be inexpensive, but it is neither infinite nor free. You should choose algorithms that use the resources of time and space efficiently."

接著 CLRS 端出全書最經典的效率對比——第 2 章將登場的 **Insertion Sort（約 $c_1 n^2$）** 對決 **Merge Sort（約 $c_2 n \lg n$，其中 $\lg n = \log_2 n$）**（PDF p.37–39）：
- 雖然 Insertion Sort 的常數因子通常較小（$c_1 < c_2$），小規模輸入下跑得比較快；
- 但把兩者拆寫成 $c_1 n \cdot n$ 與 $c_2 n \cdot \lg n$ 就一目了然：一個多乘 $n$，一個只多乘 $\lg n$。當 $n = 1{,}000$ 時 $\lg n \approx 10$；當 $n = 1{,}000{,}000$ 時 $\lg n \approx 20$！

> **原文引用（PDF p.38）**
> "No matter how much smaller c1 is than c2, there is always a crossover point beyond which merge sort is faster."

為了讓差距更有體感，作者設計了一場極端不公平的硬體對決（排序 1,000 萬筆 8-byte 整數，約 80 MB，普通筆電記憶體都輕鬆裝下）：
- **電腦 A**：每秒執行 $10^{10}$ 條指令（比書寫當下任何單一循序電腦還快），由世界最頂尖程式設計師用機器語言手寫 Insertion Sort，只需 $2n^2$ 條指令。
- **電腦 B**：每秒只執行 $10^7$ 條指令（原始算力**慢了 1,000 倍**），由普通工程師用高階語言配低效編譯器寫 Merge Sort，要花 $50 n \lg n$ 條指令。

實際計算 $n = 10^7$ 的耗時（PDF p.38）：
- 電腦 A：$\dfrac{2 \cdot (10^7)^2\text{ instructions}}{10^{10}\text{ instructions/second}} = 20{,}000\text{ 秒}$（**超過 5.5 小時**）
- 電腦 B：$\dfrac{50 \cdot 10^7 \lg 10^7\text{ instructions}}{10^7\text{ instructions/second}} \approx 1{,}163\text{ 秒}$（**不到 20 分鐘**）

結果慢了 1,000 倍的電腦 B 反而**快了超過 17 倍**！規模拉到 **1 億筆（$10^8$）** 時更誇張：Insertion Sort 要跑**超過 23 天**，Merge Sort 卻**不到 4 小時**（作者提醒：1 億並不罕見——每半小時的網路搜尋、每分鐘寄出的電子郵件都超過 1 億筆，連最小的超緻密矮星系都約有 1 億顆恆星）。

> **原文引用（PDF p.39）**
> "By using an algorithm whose running time grows more slowly, even with a poor compiler, computer B runs more than 17 times faster than computer A! The advantage of merge sort is even more pronounced when sorting 100 million numbers: where insertion sort takes more than 23 days, merge sort takes under four hours."

![演算法效率 vs. 硬體算力：快電腦 A 與慢電腦 B 的對決](images/ch01-algo-vs-hardware.png)

**要記住的觀點**：演算法的漸近成長率差距遠遠蓋過硬體速度與編譯器常數；隨著問題規模放大，劣質演算法再怎麼堆硬體都會被壓垮。

---

## 重點 8：把演算法視為一種「技術（Technology）」

從上述對決出發，CLRS 提出本章最核心的主張：**演算法就跟電腦硬體一樣，本身就是一種「技術」**。

> **原文引用（PDF p.39）**
> "The example above shows that you should consider algorithms, like computer hardware, as a technology. Total system performance depends on choosing efficient algorithms as much as on choosing fast hardware. Just as rapid advances are being made in other computer technologies, they are being made in algorithms as well."

在現代先進技術林立的環境下——包括先進電腦架構與晶片製程、直覺圖形介面（GUI）、物件導向系統、整合式 Web 技術、高速有線／無線網路、機器學習與行動裝置——演算法依然不可或缺，原因有兩層（PDF p.39–40）：
1. **應用層直接需要**：例如一個提供兩地交通路線規劃的 Web 服務，除了靠硬體、GUI、廣域網路與 OOP，還直接需要**最短路徑演算法、地圖渲染（rendering maps）與地址內插（interpolating addresses）**。
2. **底層基礎設施全面依賴**：就算某個簡單網頁應用在應用層幾乎沒寫演算法，它仍重度依賴演算法——
   - 依賴快硬體？**硬體設計本身**就用了演算法。
   - 依賴 GUI？**GUI 設計**本身依賴演算法。
   - 依賴網路？**網路路由**高度依賴演算法。
   - 不是直接手寫機器碼？程式經過的**編譯器、直譯器、組譯器**都大量使用演算法。

**要記住的觀點**：演算法不是只存在於競賽或面試的偏門技巧，而是滲透在從晶片設計、編譯器、作業系統網路堆疊到應用層服務的底層核心技術。

---

## 重點 9：機器學習、資料科學與演算法的定位

這是 CLRS 第 4 版對現代軟體生態的正面回應（PDF p.40–41）：很多人乍看會以為「機器學習能從資料自動歸納出解法，學傳統演算法是不是過時了？」作者斬釘截鐵地指出**恰好相反**：

> **原文引用（PDF p.40）**
> "Machine learning is itself a collection of algorithms, just under a different name. Furthermore, it currently seems that the successes of machine learning are mainly for problems for which we, as humans, do not really understand what the right algorithm is. Prominent examples include computer vision and automatic language translation. For algorithmic problems that humans understand well, such as most of the problems in this book, efficient algorithms designed to solve a specific problem are typically more successful than machine-learning approaches."

兩大新興領域與演算法的關係可以這樣定位（PDF p.40–41）：
- **機器學習（Machine Learning）**：本質上就是換個名字的演算法集合。它的強項在於**人類還搞不清楚明確演算法規則**的問題（如電腦視覺、自動語言翻譯）；但對**人類已透徹理解**的問題（本書大多數章節），專門設計的高效演算法通常遠比 ML 方法更成功。
- **資料科學（Data Science）**：結合統計、電腦科學與最佳化的跨學科領域，目標是從結構化與非結構化資料中萃取知識與洞見；其核心技術與機器學習高度重疊，也大量直接建立在本書介紹的演算法之上。

而且隨著電腦容量不斷成長，人們處理的問題規模空前龐大——正如 1.2 節排序對決所示，**問題規模越大，演算法效率差異越顯著**。最後作者給出本章的收尾勉勵：

> **原文引用（PDF p.41）**
> "Having a solid base of algorithmic knowledge and technique is one characteristic that defines the truly skilled programmer. With modern computing technology, you can accomplish some tasks without knowing much about algorithms, but with a good background in algorithms, you can do much, much more."

**要記住的觀點**：機器學習負責攻克「人類說不清規則」的邊疆，傳統演算法則穩守「規則明確且講求效率與正確性」的根基；電腦越強、資料越大，演算法素養越決定工程師的上限。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 1 章末的 *Chapter notes*（PDF p.42）沒有長篇歷史考據，而是整理了一份**演算法延伸閱讀書單**，分成五大類供讀者依興趣深造：
- **經典綜合演算法教科書**：包括 Aho / Hopcroft / Ullman、Dasgupta / Papadimitriou / Vazirani、Edmonds、Erickson、Goodrich & Tamassia、Kleinberg & Tardos、Knuth（《電腦程式設計藝術》多卷）、Levitin、Mehlhorn & Sanders、Mitzenmacher & Upfal、Roughgarden、Sedgewick & Wayne、Skiena、Williamson & Shmoys 等。
- **偏實務與工程設計面向**：Bentley（《Programming Pearls》系列作者）、Bhargava、Kochenderfer & Wheeler、McGeoch。
- **領域綜述手冊（Surveys）**：Atallah & Blanton、Mehta & Sahni（原書 PDF 印刷作 `Sahhi`）。
- **較低技術門檻的科普讀物**：Christian & Griffiths、Cormen、Erwig、MacCormick、Vöcking 等。
- **計算生物學演算法專書**：Jones & Pevzner、Elloumi & Zomaya、Marchisio。

> **原文引用（PDF p.42）**
> "There are many excellent texts on the general topic of algorithms, including those by Aho, Hopcroft, and Ullman [5, 6], Dasgupta, Papadimitriou, and Vazirani [107], Edmonds [133], Erickson [135], Goodrich and Tamassia [195, 196], Kleinberg and Tardos [257], Knuth [259, 260, 261, 262, 263]... Some of the more practical aspects of algorithm design are discussed by Bentley [49, 50, 51], Bhargava [54], Kochenderfer and Wheeler [268], and McGeoch [321]."

---

## 精選習題／思考題

- **Exercise 1.1-2**（PDF p.36）：除了執行速度以外，在真實系統中你可能還需要考量哪些「效率衡量指標」？（引導思考記憶體空間、能源／耗電、網路頻寬、開發維護成本等維度。）
- **Exercise 1.1-4**（PDF p.36）：本章介紹的最短路徑問題（shortest-path）與旅行推銷員問題（traveling-salesperson）有哪些相似點？又有哪些本質差異導致效率天壤之別？
- **Exercise 1.2-2**（PDF p.41）：假設某台電腦上 Insertion Sort 需 $8n^2$ 步、Merge Sort 需 $64 n \lg n$ 步，求哪些輸入規模 $n$ 下 Insertion Sort 會勝過 Merge Sort？（實際動手算一次 crossover point。）
- **Exercise 1.2-3**（PDF p.41）：在同一台機器上，執行時間為 $100n^2$ 的演算法從哪個最小正整數 $n$ 開始會比執行時間為 $2^n$ 的演算法更快？（建立多項式成長 vs. 指數爆炸的數字直覺。）
- **Problem 1-1（Comparison of running times）**（PDF p.41–42）：假設演算法耗時為 $f(n)$ 微秒，針對 8 種函數（$\lg n, \sqrt{n}, n, n \lg n, n^2, n^3, 2^n, n!$）與 7 種時間上限（1 秒、1 分、1 小時、1 天、1 月、1 年、1 世紀），填出各自能解的最大問題規模 $n$。

---

## 我的整理：本章帶走的 5 句話

1. **問題、實例、演算法要分清**：問題定義 Input/Output 關係，實例是單筆具體輸入，正確演算法則保證對**每一個**合法實例都在有限時間終止並給出正解。
2. **成長率碾壓硬體與常數**：慢 1,000 倍的硬體跑 $O(n \lg n)$ 仍可輕鬆打爆快電腦手寫機器碼的 $O(n^2)$；無論常數差多少，只要資料夠大就必過交叉點。
3. **演算法是跟硬體同級的核心技術**：不只應用層（路由、壓縮、定序）靠它，硬體設計、GUI、網路協定與編譯器底層全都建立在演算法之上。
4. **認出難題與模型假設同樣重要**：撞上 NP-Complete（如 TSP）該果斷轉向近似演算法；而多核心散熱牆與資料串流現實則分別引出 Task-Parallel 與 Online 計算模型。
5. **機器學習不會取代演算法**：ML 本身也是演算法集合，擅長人類說不清規則的任務（視覺、翻譯）；凡是規則清楚的問題，專用高效演算法依然無可取代。

---

## 知識樹定位與對應

- **知識樹位置**：`本書起點（Part I Foundations 開篇）` → **本章 `Ch.1 The Role of Algorithms in Computing`** → [Ch.2 Getting Started（Insertion Sort / Merge Sort 實戰與迴圈不變量）](ch02-getting-started.md) → [Ch.3 Characterizing Running Times（漸近記號）](ch03-characterizing-running-times.md) → 全書各專題（Ch.14 DP、Ch.15 Greedy、Ch.20–24 Graph、Ch.26 Parallel、Ch.27 Online、Ch.29–33 應用專題、Ch.34–35 NP-Complete & Approximation）
- **另一本書對應**：[Thareja 第 2 章 Introduction to Data Structures and Algorithms](../thareja/ch02-intro-ds-algo.md)
  - **關鍵差異**：CLRS 第 1 章聚焦宏觀視野——定義正確性、以硬體對決論證演算法為核心技術、預告 NP-Complete／平行／線上模型與 ML 定位，尚未引入任何漸近符號（$O/\Theta/\Omega$）或資料結構細節；Thareja 第 2 章則偏實作基礎導論，直接在同章內一次介紹 ADT、基本資料結構分類（陣列／鏈結串列／堆疊／佇列／樹／圖）與時間空間複雜度（Big-O）入門。
- **本專案實作對應**：本專案未實作（觀念導論；本章作為全書導覽，具體複雜度直覺與排序對決將於 [01-complexity/README.md](../../01-complexity/README.md)、[10-insertion-sort/README.md](../../10-insertion-sort/README.md) 與 [11-merge-sort/README.md](../../11-merge-sort/README.md) 對應展開）
