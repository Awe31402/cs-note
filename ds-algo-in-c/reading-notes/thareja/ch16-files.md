# 第 16 章：Files and Their Organization（檔案與檔案組織）

> 對應原書 p.489–504（PDF p.503–518，換算：`PDF 頁 = 書頁 + 14`）｜**精簡版**

## 這章在幹嘛

前面各章的資料結構大多駐留在主記憶體；當資料量龐大且必須長期保存於硬碟等**永久性輔助儲存媒體（persistent storage medium）**時，核心問題轉為：**檔案在輔助記憶體中該如何邏輯組織，以及如何設計索引（Indexing）來壓低昂貴的磁碟存取次數？**

全章循序展開三層脈絡：先建立檔案基本概念、資料階層、檔案屬性位元組、文字／二進位檔與四大操作（16.1–16.5）；再比較 **Sequential、Relative、Indexed Sequential** 三種檔案邏輯組織的取捨（16.6）；最後進入全章重點，總覽 **Ordered（Primary/Secondary、Dense/Sparse、Multi-level）、ISAM（Cylinder Surface）、Inverted、B-Tree 與 Hashed** 等六類索引策略（16.7）。

---

## 重點 1：資料階層、檔案屬性、Text vs. Binary 與基本操作（16.1–16.5）

書中將儲存資料由小到大定義為四層 **Data Hierarchy（資料階層）**（p.489–490、p.500）：**Data Field（欄位，儲存單一事實，具型別與大小）→ Record（紀錄，應用程式眼中的單一邏輯單元）→ File（檔案，相關紀錄集合）→ Directory／Database（目錄管理相關檔案；資料庫則將資料有系統地組織以利更新、檢索與管理）**。

每個檔案在目錄項中記錄四項基本屬性：**File name**、**File position**（指向下一次讀寫位置的指標）、**File structure**（文字或二進位）、**File Access Method**（循序或隨機存取），以及由單一位元組（6 個旗標位元）組成的 **Attributes Flag**（Table 16.1，p.491；目錄視為特殊檔案故同樣適用）：

| Attribute（屬性） | Attribute Byte | 核心用途 |
|---|---|---|
| Read-Only | `00000001` | 禁止修改或刪除，嘗試寫入會回報 `access denied` |
| Hidden | `00000010` | 目錄列表（如 DOS `DIR`）預設不顯示 |
| System | `00000100` | 系統重要檔案，可視為更嚴格的唯讀旗標 |
| Volume Label | `00001000` | 磁碟區識別標籤 |
| Directory | `00010000` | 區分一般檔案與子目錄 |
| Archive | `00100000` | **增量備份（incremental backup）**溝通信號：備份程式歸檔後清為 `0`，任何程式修改檔案時再設為 `1` |

檔案內容分為 **Text File（純文字／ASCII 檔）** 與 **Binary File（二進位檔）**（16.4，p.491–492）：前者將數字與文字一律編成 ASCII 行序列並以 EOF 標記結尾，人眼可讀、任何文字編輯器皆可開；後者直接以近似主記憶體的二進位格式存放，必須由對應應用程式或處理器解讀。

> **原文引用（p.492）**
> "Although text files can be manipulated by any text editor, they do not provide efficient storage. In contrast, binary files provide efficient storage of data, but they can be read only through an appropriate program."

基本檔案操作（16.5，Fig. 16.2，p.492–493）分為四類：**Creation**（指定檔名與模式寫入後關閉）、**Updation**（Insertion／Modification／Deletion）、**Retrieval**（少量資料的 **Inquiry** 與大量資料的 **Report generation**）、**Maintenance**（保留組織方式僅改欄位寬度或增減欄位的 **Restructuring**，相對於改變整體檔案組織的 **Reorganization**）。

**要記住的觀點**：二進位檔用可讀性換取儲存效率；而 `Archive` 位元是檔案修改程式與增量備份工具之間極簡的 1-bit 同步協定。

---

## 重點 2：三種檔案組織方式——Sequential、Relative、Indexed Sequential（16.6）

書中特別釐清：**File Organization（檔案組織）指的是紀錄在檔案中的「邏輯排列」，而非儲存媒體上的實體配置**。設計時需在四個往往互相衝突的目標間折衷：快速存取、方便增刪改且不拖慢存取、高空間效率、適度冗餘確保資料完整性（p.493）。

> **原文引用（p.493）**
> "Organization of records means the logical arrangement of records in the file and not the physical layout of the file as stored on a storage media. ... Although one may find that these requirements are in contradiction with each other, it is the designer’s job to find a good compromise among them to get an adequate solution for the problem at hand."

三種基本檔案組織的核心比較（綜合 Table 16.2–16.4，p.493–496）：

| 組織方式 | 運作機制與定址方式 | 存取模式與更新 | 適用裝置與場景 | 主要限制 |
|---|---|---|---|---|
| **Sequential（循序，16.6.1）** | 定長紀錄依輸入順序存放於尾端並依鍵值排序 | 僅支援循序讀取（讀第 $i$ 筆須先讀前 $i-1$ 筆）；**不可就地改刪**，須建新檔取代 | 磁碟與磁帶皆可；薪資計算、批次報表 | 無法用於互動式應用 |
| **Relative（相對，16.6.2）** | 如磁碟上的一維定長表（編號 `0` 至 `n-1`），空位標 `FREE`；直跳公式：`base_address + (i-1) * record_length` | 兼支援隨機與循序存取；可就地更新刪除與填入 `FREE` 槽 | 僅限磁碟；互動式應用 | 僅支援單一數值相對鍵、須預先知道相對編號並預配置空間 |
| **Indexed Sequential（索引循序，16.6.3）** | 維護 **Index Table** 記錄 `(紀錄編號, 位址)`，實體紀錄由空間管理員分散配置 | 循序查索引表得位址，再直接隨機讀取實體紀錄；可就地更新 | 僅限隨機存取磁碟；同時需要批次報表與互動查詢（如學籍系統） | 額外索引空間與管理複雜度、僅限定長紀錄 |

**要記住的觀點**：從 Sequential 到 Relative 再到 Indexed Sequential，本質上是逐步引入「位址計算」與「索引間接層」，在批次吞吐與互動隨機存取之間取得平衡。

---

## 重點 3：有序索引——Primary/Secondary、Dense/Sparse 與 Multi-level Indices（16.7.1–16.7.2, 16.7.4）

當單一檔案成長到數百萬筆紀錄時，需要更細緻的 **Indexing（索引）** 技術（如同圖書館的卡片目錄），分成 **Ordered Indices（有序索引）** 與 **Hash Indices（雜湊索引）** 兩大陣營（p.496）。

有序索引可先按與主檔案排序的關係區分（16.7.1，p.496–497）：
- **Primary Index（主索引）**：搜尋鍵決定了主檔案本身的循序排列（例如依 `roll_no` 排序的學生檔）。
- **Secondary Index（次索引）**：搜尋鍵與主檔案排序不同（例如以學生姓名查檔），用來加速非主鍵查詢。

再按覆蓋密度區分為 **Dense Index（稠密索引）** 與 **Sparse Index（稀疏索引）**（16.7.2，Fig. 16.6，p.497）：
- **稠密索引**：索引表存**每一筆**紀錄的位址；看索引即可直接斷定紀錄存不存在，只要放得進主記憶體就最快。
- **稀疏索引**：索引表只存**部分**紀錄位址；查找目標鍵 $k$ 時，先在索引表找「$\le k$ 的最大搜尋鍵」，跳到該紀錄後沿檔案內的循序指標往後找。空間與增刪維護成本低，但查詢較慢。

> **原文引用（p.497）**
> "In a dense index, the index table stores the address of every record in the file. However, in a sparse index, the index table stores the address of only some of the records in the file. ... Dense indices are faster to use, while sparse indices require less space and impose less maintenance for insertions and deletions."

![檔案組織與索引結構總覽](images/ch16-file-org-and-indexing.png)

當檔案過大導致索引表本身難以找到連續空間配置時（書中舉例：10,000 筆 × 4 bytes = 40,000 bytes），就對索引表再建一層索引，稱為 **Multi-level Indices（多層索引，16.7.4，p.498–499）**。實務上最常見為兩層索引，且有一條硬規定：

> **原文引用（p.499）**
> "Note that two and higher-level indexing must always be sparse, otherwise multi-level indexing will lose its effectiveness."

> **原書圖示勘誤提醒**：原書 Fig. 16.8（p.499）中第二、三個內層稀疏索引表的範例鍵值誤排成非單調遞增順序（`250, 175, 200` 與 `475, 625, 500`）；依正文定義，多層有序索引的各層鍵值應維持遞增排序。

**要記住的觀點**：Dense 換速度、Sparse 省空間與維護；當索引本身大到裝不下時，往上加蓋的「第二層以上索引」必須永遠是稀疏的。

---

## 重點 4：Cylinder Surface Indexing（ISAM）——貼合磁碟幾何的三次 I/O 查詢（16.7.3）

**Cylinder Surface Indexing** 是專為循序排序檔案的**主鍵索引**設計的硬體導向技術，統稱為 **ISAM（Indexed Sequential Access Method）**（p.497–498）。若檔案佔用 $m$ 個磁柱（cylinders）且磁碟有 $n$ 個可用磁面（surfaces）：

1. **Cylinder Index（磁柱索引）**：共 $m$ 筆，每筆存該磁柱中的**最大鍵值**；因磁碟磁柱數僅數百個，整個磁柱索引只佔一個磁軌（track）。
2. **Surface Index（磁面索引）**：每個磁柱各有 $n$ 筆（總計 $m \cdot n$ 筆），磁柱 $j$ 的第 $i$ 筆記錄「磁面 $i$ 第 $j$ 磁軌上的最大鍵值」。
3. **三步驟查詢流程**：將磁柱索引讀入記憶體並以二分搜尋定位磁柱（$O(\log m)$）→ 讀出該磁柱的磁面索引並線性掃描定位磁面（磁面數很少）→ 讀取對應磁軌找出目標紀錄。

> **原文引用（p.498）**
> "Hence, the total number of disk accesses is three—first, for accessing the cylinder index, second for accessing the surface index, and third for getting the track address. ... The cylinder surface indexing method of maintaining a file and index is referred to as Indexed Sequential Access Method (ISAM). This technique is the most popular and simplest file organization in use for single key values. But with files that contain multiple keys, it is not possible to use this index organization for the remaining keys."

若磁軌過大而加上磁區（sector）索引，磁碟存取增為 4 次；若跨多顆磁碟則再加一層 disk index。

**要記住的觀點**：ISAM 把兩層稀疏索引直接對齊磁碟的「磁柱 → 磁面 → 磁軌」物理階層，固定 3 次磁碟存取即可定位，但天生只適用單一主鍵。

---

## 重點 5：Inverted Indices 與 B-Tree Indices——文字檢索與資料庫預設索引（16.7.5–16.7.6）

**Inverted Indices（倒排索引，16.7.5，p.499–500）** 廣泛用於大型全文資料庫與文獻檢索系統：系統額外維護一份依字母排序的關鍵字索引檔，每個關鍵字對應一條 **inverted list**，記錄該詞在文件檔中所有出現位置的指標（數量無上限）。分成兩種變體：
- **Record-level inverted index（inverted file）**：每個詞只記出現過的文件參考清單。
- **Word-level inverted index（full inverted index）**：額外記錄詞在文件內的精確位置，雖更耗時空，但支援**片語搜尋（phrase searches）**。

倒排索引的致命傷是動態更新困難，書中藉此自然引出 **B-Tree Indices（16.7.6，p.500–501）**：

> **原文引用（p.500）**
> "However, the main drawback of this structure is that when new words are added to the documents or text files, the whole file must be reorganized. Therefore, a better alternative is to use B-trees. ... Majority of the database management systems use the B-tree index technique as the default indexing method. This technique supersedes other techniques of creating indices, mainly due to its data retrieval speed, ease of maintenance, and simplicity."

大型資料庫動輒數百萬筆、數 GB，不可能常駐主記憶體；**B-Tree 索引**將未排序無索引時的最壞 $O(n)$ 搜尋降為 $O(\log n)$（原書 p.500 誤印為 `0(n)`）。樹的上層區塊存放導引索引，最底層 **leaf blocks（葉區塊）** 存放指向資料列的指標，且具備五大優勢（p.501）：所有葉節點同深使查詢耗時一致、同時加速**精確比對（exact match）**與**範圍查詢（range query）**、維持鍵值有序的高效增刪改、隨資料表成長效能不退化、大幅最佳化昂貴磁碟存取。書中亦提醒：B-Tree 最適合**高選擇性（highly selective，唯一值多）**的欄位，若串接多欄位建索引會導致索引體積急遽膨脹。

**要記住的觀點**：倒排索引擅長靜態全文檢索但怕頻繁加詞重組；B-Tree 以平衡多路結構同時兼顧動態更新、點查、範圍查與磁碟 I/O，成為多數 DBMS 的預設索引。

---

## 重點 6：Hashed Indices 與雜湊檔案組織（16.7.7）

延續第 15 章的雜湊觀念，**Hashed File Organization** 以雜湊函數 $H: K \to B$ 將搜尋鍵集合 $K$ 映射到 **Bucket（桶，通常為一個磁碟區塊）** 位址集合 $B$（p.501–502）。

> **原文引用（p.501）**
> "By a good hash function, we mean two things. First, a good hash function, irrespective of the number of search keys, gives an average-case lookup that is a small constant. Second, the function distributes records uniformly and randomly among the buckets, where a bucket is defined as a unit of one or more records (typically a disk block)."

實務取捨在於**桶數固定但檔案會成長**：桶太多浪費空間、桶太少則碰撞激增；書中建議將桶數設為**搜尋鍵總數的兩倍**作為空間與效能的經驗折衷點（p.501）。三個基本操作皆以 `h(ki)` 定位桶位並搭配第 15 章的 **Chaining（鏈結法）** 處理碰撞（p.501–502）：
- **Insertion**：算 `h(ki)`，桶空則直接寫入，否則鏈結串接。
- **Search**：算 `h(ki)`，逐一比對該桶內紀錄鍵值直到找到目標。
- **Deletion**：算 `h(ki)` 找到目標後，比照單向鏈結串列刪除節點。且在雜湊檔案組織中，次索引（secondary indices）同樣須以雜湊方式組織。

**要記住的觀點**：雜湊索引靠 $h(k_i)$ 把等值查詢壓成常數時間，但桶數規劃直接決定空間浪費與碰撞成本（書中經驗值：桶數 $= 2 \times$ 鍵值數）。

---

## 本章總結（原書收尾）

原書 *Points to Remember*（p.502–503）涵蓋四大主軸：資料階層與文字／二進位檔差異、檔案屬性 6 位元旗標（特別是 `archive` 與 `directory` 位元）、三種檔案邏輯組織（Sequential／Relative／Indexed Sequential），以及六種索引技術（Dense/Sparse、Cylinder Surface、Multi-level、Inverted、B-Tree、Hashed）的定義與適用場景。

> **原文引用（p.502）**
> "File organization means the logical arrangement of records in the file. Files can be organized as sequential, relative, or index sequential."

---

## 精選習題／思考題

- **Review Question 4 & 5**（p.503）：說明 `archive` 屬性在增量備份中的運作機制，並比較 binary file 與 text file 的核心差異。
- **Review Question 7**（p.503）：定義 file organization，並總結 Sequential、Relative、Indexed Sequential 三種組織的適用場景與限制。
- **Review Question 9 & 10**（p.503）：比較 sparse index 與 dense index 的取捨，並舉例說明為何多層索引（multi-level indexing）的第二層以上必須是稀疏索引。
- **Review Question 11 & 12**（p.503）：說明 inverted files 的用途與主要缺點，並整理 B-tree index 的優點與多欄位索引的空間代價。
- **True or False 1, 6, 7, 8**（p.503）：快速檢核四個易混觀念——備份時 `archive` 位元是被清為 0 而非設為 1、稀疏索引只存部分位址、高層索引必為稀疏、B-tree 最適合高選擇性欄位。

---

## 我的整理：本章帶走的 4 句話

1. **檔案組織談的是「邏輯存取策略」而非磁碟實體排法**：Sequential 適合批次掃描、Relative 用算術偏移直跳、Indexed Sequential 用索引表兼顧批次與互動。
2. **索引的本質是用空間換磁碟 I/O**：Dense 查最快但佔空間、Sparse 靠「找 $\le k$ 最大鍵 + 循序掃描」省空間、多層索引則對索引再建稀疏索引以突破連續空間限制。
3. **沒有萬能索引，只有場景匹配**：單一主鍵固定 3 次 I/O 用 ISAM、靜態全文檢索用 Inverted Index、等值常數查詢用 Hashed Index、動態更新兼顧點查與範圍查則由 B-Tree 勝出。
4. **記憶體演算法落地到磁碟時，瓶頸從 CPU 比較次數轉為磁碟存取次數**：這正是為何本書先教完第 11 章 Multi-way Search Trees 與第 15 章 Hashing，最後在第 16 章收束回檔案與資料庫索引。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.5 Structures and Unions](ch05-structures-and-unions.md)（紀錄概念） + [Ch.11 Multi-way Search Trees](ch11-multiway-search-trees.md)（B-Tree 結構） + [Ch.15 Hashing and Collision](ch15-hashing-and-collision.md)（雜湊與鏈結法） → **本章 `Ch.16 Files and Their Organization`** → [Appendices](appendices.md)（本書壓軸收尾章）
- **另一本書對應**：[CLRS 第 18 章 B-Trees](../clrs/ch18-b-trees.md)（磁碟導向資料結構）
  - **關鍵差異**：Thareja 第 16 章以概念廣度鳥瞰檔案屬性、三種檔案組織與六種索引技術（對 B-Tree 僅概述用途與優點，不含磁碟讀寫演算法）；CLRS 第 18 章則專精於磁碟 I/O 模型下的 B-Tree 形式定義、樹高上界證明、以及 `DISK-READ`/`DISK-WRITE` 級別的搜尋、分裂與刪除演算法。
- **本專案實作對應**：本專案未實作（本章提及的底層索引結構可對照 [31-b-tree/README.md](../../31-b-tree/README.md) 與 [08-hash-table/README.md](../../08-hash-table/README.md)）。
