# 第 15 章：Hashing and Collision（雜湊與碰撞）

> 對應原書 p.464–488（PDF p.478–502，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

第 14 章介紹了 $O(n)$ 的線性搜尋與 $O(\log n)$ 的二元搜尋，本章進一步追問：**有沒有辦法在與陣列大小無關的 $O(1)$ 常數時間內完成搜尋，又不浪費龐大的陣列空間？**

整章順著這個問題展開四個核心環節：

1. **雜湊表動機與定義（15.1–15.2）**：對比直接定址（浪費空間）與雜湊函數映射（把龐大鍵空間壓縮到實際使用的表長）
2. **雜湊函數設計（15.3–15.4）**：好雜湊函數的三項性質，以及除法、乘法、平方取中、折疊四種數值雜湊法
3. **碰撞解決策略（15.5）**：開放定址法（線性探測、二次探測、雙重雜湊、重新雜湊）、鏈結法與桶式雜湊的原理、聚集現象與操作複雜度
4. **優缺點與實務應用（15.6–15.7）**：雜湊的整體取捨，以及在資料庫索引、編譯器符號表、稀疏矩陣、檔案簽章等場景的應用

---

## 重點 1：從直接定址到雜湊表（Hash Table）

假設一間只有 100 名員工的公司想在 $O(1)$ 時間內查出任意員工資料（p.464–465）：

- **方案一（直接以鍵當索引）**：若員工編號 `Emp_ID` 是 `0–99`，直接存進長度 100 的陣列即可；但實務上編號常是 5 位數（`00000–99999`），開長度 100,000 的陣列卻只用 100 格，空間浪費極大（Fig. 15.1–15.2）。
- **方案二（雜湊表 + 雜湊函數）**：用函數把 5 位數鍵值轉換成 2 位數索引（例如只取末兩碼：`79439 → 39`、`12345 → 45`），讓陣列大小維持在實際用到的規模。

當實際使用的鍵集合 $K$ 遠小於所有可能鍵的宇集（Universe of keys）$U$ 時，**Hash Table（雜湊表）** 把鍵 $k$ 存放在位置 $h(k)$ 而非 $k$ 本身；這個映射過程稱為 **hashing（雜湊）**，所需儲存空間降至 $O(k)$（$k$ 為實際使用的鍵數）。

> **原文引用（p.465）**
> "Hash table is a data structure in which keys are mapped to array positions by a hash function. ... A value stored in a hash table can be searched in O(1) time by using a hash function which generates an address from the key (by producing the index of the array where the value is stored)."

> **原文引用（p.465）**
> "However, when the set K of keys that are actually used is smaller than the universe of keys (U), a hash table consumes less storage space. The storage requirement for a hash table is O(k), where k is the number of keys actually used."

但壓縮鍵空間必然付出代價：當兩個以上的不同鍵被 $h$ 映射到同一個記憶體位置時（例如 Fig. 15.4 中的 $k_2$ 與 $k_6$、$k_5$ 與 $k_7$），就會發生 **collision（碰撞）**。

**要記住的觀點**：雜湊表的核心交換是用一個「把 $U$ 壓進 $K$ 的函數 $h(k)$」，同時保住 $O(1)$ 存取速度與 $O(k)$ 空間效率，而代價是必須處理碰撞。

---

## 重點 2：好雜湊函數的三大性質（15.3）

**Hash function（雜湊函數）** 是把鍵值轉成整數索引的數學公式。原書指出：**實務上沒有任何雜湊函數能徹底消滅碰撞**，好的雜湊函數能做的是讓元素盡可能均勻分散，把碰撞降到最低。

> **原文引用（p.466）**
> "The main aim of a hash function is that elements should be relatively, randomly, and uniformly distributed. It produces a unique set of integers within some suitable range in order to reduce the number of collisions. In practice, there is no hash function that eliminates collisions completely. A good hash function can only minimize the number of collisions by spreading the elements uniformly throughout the array."

好的雜湊函數須具備三個性質（p.466–467）：

1. **Low cost（低計算成本）**：計算雜湊值的成本必須夠低，才值得取代其他搜尋法；例如二元搜尋只需 $\log_2 n$ 次鍵比較，雜湊函數的成本必須低於此。
2. **Determinism（決定性）**：相同輸入永遠必須產出相同雜湊值；因此不能依賴外部變動參數（如當天時間），也不能依賴物件的記憶體位址（處理期間位址可能改變）。
3. **Uniformity（均勻性）**：鍵值應盡可能平均分布到輸出範圍的每個槽位（每個雜湊值出現機率大致相等），藉此壓低碰撞數。

**要記住的觀點**：設計雜湊函數時抓三件事——算得比 $\log_2 n$ 便宜、同輸入必得同輸出、結果要盡量鋪平整個表。

---

## 重點 3：四種數值雜湊函數（15.4）

實務上若鍵值是英數字串（alphanumeric keys），原書建議先利用字元的 **ASCII 值** 轉成等價數值鍵，再套用以下四種數值雜湊函數（p.467–469）：

| 方法 | 公式／步驟 | 原書範例 | 參數建議與注意事項 |
|---|---|---|---|
| **Division Method（除法法）** | $h(x) = x \bmod M$ | $M=97$：$h(1234)=70$，$h(5642)=16$（Ex. 15.1） | 只做一次除法極快；$M$ 宜選**質數且勿太靠近 $2^k$**。缺點：連續鍵會映射到連續索引 |
| **Multiplication Method（乘法法）** | $h(k) = \lfloor m(kA \bmod 1) \rfloor$，$0 < A < 1$ | $m=1000, k=12345, A=0.618033 \to 617$（Ex. 15.2） | 幾乎任何 $A$ 都可用；Knuth 建議黃金比例常數 $A \approx (\sqrt{5}-1)/2 \approx 0.6180339887$ |
| **Mid-Square Method（平方取中法）** | 算 $k^2$，取出中間固定位置的 $r$ 位數 | $m=100(r=2)$，取右數第 3、4 位：$1234^2=1522756 \to 27$；$5642^2=31832164 \to 21$（Ex. 15.3） | 所有鍵必須取相同的 $r$ 個數位；因鍵中多數數位都會影響平方的中間位，不易被首尾數位偏態主導 |
| **Folding Method（折疊法）** | 把 $k$ 依表長位數切成等長數段 $k_1, \dots, k_n$（末段可較短），相加後**忽略最高進位** | $m=100$（每段 2 位）：$5678 \to 56+78=134 \to 34$；$321 \to 32+1=33$；$34567 \to 34+56+7=97$（Ex. 15.4） | 分段位數由表長決定（如表長 1000 需 3 位數，每段切 3 位） |

> **原書勘誤備註**：Example 15.1（p.467）題目寫計算鍵 `5462`，但解答行印刷誤植為 `h(5642) = 5642 % 97 = 16`。

為什麼除法法特別強調 $M$ 要選質數、避開偶數與 $2^k$？
- 若 $M$ 為偶數，$x$ 偶則 $h(x)$ 偶、$x$ 奇則 $h(x)$ 奇；一旦輸入偶數鍵偏多，分布就會失衡。
- 若 $M = 2^k$，$x \bmod 2^k$ 等同於只擷取 $x$ 的最低 $k$ 個位元，高位資訊完全浪費。

> **原文引用（p.467）**
> "Generally, it is best to choose M to be a prime number because making M a prime number increases the likelihood that the keys are mapped with a uniformity in the output range of values. M should also be not too close to the exact powers of 2."

**要記住的觀點**：除法法最簡單但挑 $M$ 講究（避偶數與 $2^k$、取質數）；乘法、平方取中與折疊法則透過混入所有數位來打散鍵值規律。

---

## 重點 4：碰撞解決兩大流派與開放定址法模型（15.5, 15.5.1）

兩個不同鍵映射到同一格時無法共存，必須靠 **collision resolution technique（碰撞解決技術）** 處理。原書介紹兩大主流方案：

1. **Open addressing（開放定址法）**，又稱 **closed hashing（封閉雜湊）**：所有元素全部直接存在雜湊表陣列內部。
2. **Chaining（鏈結法）**：陣列每格存指標，碰撞元素掛在各自的鏈結串列中。

在 **Open Addressing** 中，陣列每個槽位只會存兩種值之一：
- **Sentinel value（哨兵值，例如 `-1`）**：表示該槽位目前為空、可存放資料。
- **Data value（資料值）**：已存有實際鍵值。

插入時先看目標槽位是否為哨兵值；若已被佔用，便依**探測序列（probe sequence）**有系統地檢查其他槽位，這個過程稱為 **probing（探測）**。若找遍全表仍無空槽，即發生 **OVERFLOW（溢位）**。

> **原文引用（p.469）**
> "Once a collision takes place, open addressing or closed hashing computes new positions using a probe sequence and the next record is stored in that position. In this technique, all the values are stored in the hash table. The hash table contains two types of values: sentinel values (e.g., –1) and data values."

開放定址法包含四種具體技術：**Linear Probing**、**Quadratic Probing**、**Double Hashing** 與 **Rehashing**。

---

## 重點 5：線性探測（Linear Probing）與主聚集

**Linear Probing（線性探測）** 是最簡單的開放定址法：一旦 $h'(k)$ 被佔用，就往後逐格 `+1` 找空位（到表尾折返開頭）：

$$h(k, i) = [h'(k) + i] \bmod m, \quad h'(k) = k \bmod m,\quad i = 0, 1, \dots, m - 1$$

- **搜尋規則（p.472）**：重算索引比對；若符合即為 $O(1)$ 成功。若不符則沿探測方向往後線性掃描，直到滿足三條件之一：
  1. 找到目標鍵值；
  2. 遇到空槽（哨兵值），表示該鍵不存在；
  3. 掃到表尾結束仍未找到。
- **時間複雜度**：最佳 $O(1)$，最壞需做 $n - 1$ 次比較，退化為 $O(n)$。

> **原書實作勘誤備註**：Programming Example 1（p.479–481）給出線性探測的 C 範例，但有兩處實作瑕疵：其一 `key = (val % 10) - 1` 當 `val % 10 == 0` 時會得出負索引 `-1`；其二 `delete_val()` 直接將刪除位置重設為 `-1`，而 `search_val()` 未於遇到 `-1` 時提早終止、改為掃描全表（若依正文「遇空槽即停」規則，直接寫 `-1` 會截斷後續碰撞鍵的搜尋鏈）。

**優缺點與 Primary Clustering（主聚集）**：
- 優點：連續存取相鄰記憶體，具備極佳的 **locality of reference（區域參考性）** 與快取（cache）效能。
- 缺點：隨著表逐漸填滿，被佔用的格子會形成相鄰的**叢集（clusters）**。一旦新鍵撞入叢集，會被塞到叢集尾端、甚至把兩個中間只隔一格的叢集黏併成更長的叢集，導致後續碰撞機率與探測次數雪球般放大——這就是 **primary clustering（主聚集）**。

> **原文引用（p.472）**
> "Although the algorithm provides good memory caching through good locality of reference, the drawback of this algorithm is that it results in clustering, and thus there is a higher risk of more collisions where one collision has already taken place. The performance of linear probing is sensitive to the distribution of input values."

**要記住的觀點**：線性探測快在 Cache 連續性，死在「主聚集」——叢集越長、越容易吸進新碰撞而變得更長。

---

## 重點 6：二次探測（Quadratic Probing）與次聚集

為了消除線性探測的主聚集，**Quadratic Probing（二次探測）** 改以探測次數 $i$ 的二次多項式跳躍偏移：

$$h(k, i) = [h'(k) + c_1 i + c_2 i^2] \bmod m \quad (c_1, c_2 \neq 0,\; i = 0, \dots, m - 1)$$

在原書 Example 15.6（$m=10, c_1=1, c_2=3$）中，鍵 `101` 在 `[1]` 撞上 `81` 後，$i=1$ 直接跳至 $(1 + 1 + 3) \bmod 10 = 5$ 找到空槽（p.474–475，註：書中 Step 7 該式誤印成 `h(101,0)`，實際為 `h(101,1)`；且 p.475 搜尋敘述誤沿用線性探測的 sequential search 字句，實際應依相同二次序列探測）。

二次探測雖解決了主聚集並保留部分快取區域性（仍不如線性探測），卻引入三個新問題（p.475）：
1. **可能漏探空位**：若 $c_1, c_2, m$ 未妥善約束，探測序列可能只在表內少數槽位循環，即使表未滿也找不到空位——例如在 Example 15.6 再插入鍵 `92`（$h'(92)=2$），探測序列只會落在 $\{2, 6, 4\}$，永遠踩不到空位 `[0], [8], [9]`！
2. **Secondary Clustering（次聚集）**：兩個撞到同一起點的鍵，後續仍會沿著完全相同的二次探測序列前進。
3. **半滿後效能退化**：當雜湊表超過半滿時，多重碰撞機率明顯上升（註：p.475 誤印為 "more than full"，p.484 正文則正確寫作 "more than half full"）。

> **原文引用（p.475）**
> "One of the major drawbacks of quadratic probing is that a sequence of successive probes may only explore a fraction of the table, and this fraction may be quite small. ... Although quadratic probing is free from primary clustering, it is still liable to what is known as secondary clustering. It means that if there is a collision between two keys, then the same probe sequence will be followed for both."

書中也點出一個經典實務案例：**Berkeley Fast File System** 即採用二次探測來配置空閒磁碟區塊（p.475）。

**要記住的觀點**：二次探測把「逐格黏成一坨」拆開了，但沒有改變「同起點走同路」的次聚集，而且對 $c_1, c_2, m$ 與裝填率更挑剔。

---

## 重點 7：雙重雜湊（Double Hashing）與重新雜湊（Rehashing）

### Double Hashing（雙重雜湊，p.475–478）
想連**次聚集**一起消除，關鍵在於讓「撞到同一格的不同鍵，往後跳的步距也不一樣」。雙重雜湊引入第二個獨立雜湊函數 $h_2(k)$ 決定步距：

$$h(k, i) = [h_1(k) + i \cdot h_2(k)] \bmod m$$

其中原書取 $h_1(k) = k \bmod m$、$h_2(k) = k \bmod m'$（$m' < m$，例如 $m-1$ 或 $m-2$）。因為每次碰撞的偏移量隨鍵值而變，其表現非常接近理想的**均勻雜湊（uniform hashing）**，**同時免於主聚集與次聚集**。

> **原文引用（p.476）**
> "Since the offset may vary with every probe depending on the value generated by the second hash function, the performance of double hashing is very close to the performance of the ideal scheme of uniform hashing. ... That is, double hashing is free from problems associated with primary clustering as well as secondary clustering."

但 Example 15.7（p.476–478）也反面示範了一個陷阱：表長取合數 $m=10$、$h_2(k) = k \bmod 8$ 時，插入鍵 `101`（$h_1=1, h_2=5$）會在槽位 `[1]` 與 `[6]` 之間反覆打轉（因為步距 5 與表長 10 不互質）。原書藉此強調：**雙重雜湊要求表長 $m$ 必須是質數**（例如改為 $m=11$），效能對 $m$ 的選取非常敏感。

![開放定址法三種探測策略對照](images/ch15-open-addressing-probing.png)

> **原文引用（p.478）**
> "Although double hashing is a very efficient algorithm, it always requires m to be a prime number. In our case m=10, which is not a prime number, hence, the degradation in performance. Had m been equal to 11, the algorithm would have worked very efficiently."

### Rehashing（重新雜湊，p.478–479）
不管探測法多好，只要雜湊表**接近全滿**，碰撞數就會飆升、插入與搜尋雙雙退化。解法是 **Rehashing**：

1. 配置一張容量為**原表兩倍**的新雜湊表（例如原表大小 5 → 新表大小 10）
2. 逐一取出舊表中的每個鍵，用對應新表長的雜湊函數（如 `x % 5` 換成 `x % 10`）**重新計算索引**並插入新表

原書提醒：Rehashing 雖然概念簡單，但必須搬移並重算全部元素，**成本高昂，因此不可頻繁執行**。

**要記住的觀點**：雙重雜湊靠第二個函數打散步距，徹底終結主／次聚集（前提是 $m$ 選質數）；當表將滿時，則靠倍增擴容的 Rehashing 救回效能。

---

## 重點 8：鏈結法（Chaining）與操作複雜度（15.5.2）

開放定址法把所有鍵塞在同一張表裡，表快滿就寸步難行。**Chaining（鏈結法）** 換個思路：雜湊表每個槽位不直接存資料，而是存一個指標，指向該槽位對應的**單向鏈結串列（singly linked list）**開頭；若該槽位尚無鍵值則存 `NULL`（Fig. 15.5，p.481–482）。

> **原文引用（p.481）**
> "In chaining, each location in a hash table stores a pointer to a linked list that contains all the key values that were hashed to that location. That is, location l in the hash table points to the head of the linked list of all the key values that hashed to l. However, if no key value hashes to l, then location l in the hash table contains NULL."

核心資料結構與操作骨架（整理自 Table 15.1，p.482–483）：

```c
typedef struct node_HT {
    int value;
    struct node_HT *next;
} node;

/* 頭插法：一律插在串列最前端 → O(1) */
void insert_value(node *hash_table[], int val) {
    node *new_node = (node *)malloc(sizeof(node));
    new_node->value = val;
    new_node->next = hash_table[h(val)];
    hash_table[h(val)] = new_node;
}

/* 搜尋／刪除：定位 hash_table[h(val)] 後線性掃描該槽串列 → O(該串列長度) */
node *search_value(node *hash_table[], int val) {
    node *ptr = hash_table[h(val)];
    while (ptr != NULL && ptr->value != val)
        ptr = ptr->next;
    return ptr; /* 找到回傳指標，否則回傳 NULL */
}
```

> **原書程式碼備註**：p.482 正文與 Example 15.8 描述將新鍵附加至串列尾端，而 Table 15.1 的 C 實作採**頭插法**以達 $O(1)$；此外 Table 15.1 範例省略了幾處邊界檢查（如 `initializeHashTable` 迴圈誤寫 `i<=m`、`search_value` 在 `ptr==NULL` 時解參考 `ptr->value`、`delete_value` 未特判刪除頭節點 `save == NULL` 的情況）。

**時間複雜度（p.482）**：
- **初始化**：$O(M)$（$M$ 為雜湊表槽位數）
- **插入（頭插法）**：$O(1)$，與串列及表長無關
- **搜尋與刪除**：$O(m)$，此處 $m$ 指**該槽位串列的元素個數**（刪除需找到前驅節點 `save` 再重接指標並 `free`）
- **最壞情況**：若全部 $n$ 個鍵都撞到同一個槽位，搜尋退化為 $O(n)$，雜湊表形同單向鏈結串列

**優缺點（p.484–485）**：
- **優點**：即使儲存鍵數**遠大於**表長（例如 1,000 格存 10,000 筆鍵），依然有效且只會線性緩慢退化；不像二次探測在過半滿時效能急降；**完全沒有聚集問題**。
- **缺點**：繼承鏈結串列的兩大弱點——每個節點都多出 `next` 指標的額外空間開銷，且走訪分散節點時**快取（cache）效能差**。

> **原文引用（p.484）**
> "The other advantage of using chaining for collision resolution is that its performance, unlike quadratic probing, does not degrade when the table is more than half full. This technique is absolutely free from clustering problems and thus provides an efficient mechanism to handle collisions."

![鏈結法與桶式雜湊結構對照](images/ch15-chaining-and-bucket.png)

**要記住的觀點**：鏈結法徹底擺脫表長上限與聚集問題，但用「額外指標記憶體 + 較差的 Cache 局部性」來換取這份彈性。

---

## 重點 9：桶式雜湊（Bucket Hashing，p.485）

在 15.5.2 末段，原書補充了一種封閉雜湊（closed hashing）的變體——**Bucket Hashing（桶式雜湊）**：

- **結構配置**：將雜湊表的 $M$ 個槽位劃分為 $B$ 個**桶（buckets）**，每桶固定容納 $M / B$ 個槽位；並在表尾配置一個容量無限、由所有桶共用的 **overflow bucket（溢位桶）**。
- **插入規則**：用雜湊函數算出鍵的 **home position（主位置／所屬桶）**；若槽位空就直接放入，否則在該桶內**依序線性尋找空槽**；若整桶已滿，才放入表尾的共用溢位桶。
- **搜尋規則（兩個關鍵終止條件）**：先雜湊定位目標桶並依序搜尋：
  1. 若未找到、但該桶**仍有空槽** → 立刻結束，代表鍵確定不在表中（不必查溢位桶）。
  2. 若該桶**已全滿**且仍未找到 → 必須接著線性搜尋溢位桶，直到找到或檢查完所有溢位紀錄。

> **原文引用（p.485）**
> "One implementation of closed hashing groups the hash table into buckets where M slots of the hash table are divided into B buckets. Therefore, each bucket contains M/B slots. ... In case, the entire bucket is full, the record is inserted into an overflow bucket. The overflow bucket has infinite capacity at the end of the table and is shared by all the buckets."

原書強調：Bucket Hashing 是否高效，取決於雜湊函數能否把紀錄均勻分進各桶；一旦太多紀錄湧入共用溢位桶，搜尋成本就會變得非常昂貴。

**要記住的觀點**：Bucket Hashing 試圖把碰撞鎖在局部連續的「桶」內以保住局部性，並用共用溢位桶兜底，但核心瓶頸是避免溢位桶膨脹。

---

## 重點 10：碰撞解法橫向對照與雜湊整體優缺點（15.5–15.6）

綜合第 15.5 節所有碰撞解決技術的取捨：

| 技術 | 儲存位置 | 主聚集 | 次聚集 | Cache 表現 | 額外指標空間 | 主要風險／限制 |
|---|---|---|---|---|---|---|
| **Linear Probing** | 表內 | 有 | 有 | 最佳 | 無 | 叢集迅速擴大，對輸入分布敏感 |
| **Quadratic Probing** | 表內 | 無 | 有 | 良好 | 無 | 可能只探測部分表；過半滿時碰撞劇增 |
| **Double Hashing** | 表內 | 無 | 無 | 普通 | 無 | 表長 $m$ 必須為質數，對 $m$ 高度敏感 |
| **Chaining** | 表外串列 | 無 | 無 | 差 | 每節點 1 指標 | 指標空間開銷大、跳躍走訪不利快取 |
| **Bucket Hashing** | 桶 + 溢位桶 | 局部限於桶內 | — | 桶內良好 | 無（桶內） | 溢位桶累積過多時搜尋變慢 |

跳出單一解法，15.6 節（p.485）總結**雜湊技術本身的優缺點**：
- **優點**：不像其他資料結構需要額外空間儲存索引結構；具備快速資料存取與快速更新能力。
- **缺點**：
  1. **缺乏資料區域性（locality）與依鍵順序存取（sequential retrieval by key）**：插入與查詢呈現高度隨機分布，無法像排序陣列或 BST 那樣依鍵值順序掃描。
  2. **設計好雜湊函數偏藝術而非純科學**：特別在開放定址表中，很容易寫出表現不佳的雜湊函數。

> **原文引用（p.485）**
> "On the other hand, the primary drawback of using the hashing technique for inserting and retrieving data values is that it usually lacks locality and sequential retrieval by key. This makes insertion and retrieval of data values even more random. All the more, choosing an effective hash function is more of an art than a science."

**要記住的觀點**：雜湊擅長精確點查與快速更新，但天生放棄「順序性」；只要需要範圍查詢或排序走訪，就不該單靠雜湊表。

---

## 重點 11：雜湊的系統與實務應用（15.7）

15.7 節（p.485–487）從核心系統到日常生活列出雜湊的典型應用場景：

- **四大核心系統應用（p.485–486）**：
  1. **Database Indexing（資料庫索引）**：索引檔儲存雜湊化的鍵值，指向資料庫檔案中的精確紀錄位址。
  2. **High-Performance File Systems（高效能檔案系統）**：檔名與目錄雜湊搭配快取（caching）互補——快取把資料留記憶體，雜湊把檔案位址查找加速到極致。
  3. **Compiler Symbol Tables（編譯器符號表）**：例如 C++ 編譯器用雜湊表記錄所有使用者定義變數與屬性，快速查詢符號。
  4. **Internet Search Engines（網際網路搜尋引擎）**：在海量資料中迅速檢索。
- **六大實務與演算法應用（p.486–487）**：
  1. **CD Databases**：CD 本身不存曲目名稱，利用各音軌長度雜湊出 8–10 位十六進位「簽章（signature）」，向全球資料庫比對最接近項目。
  2. **Driver's Licenses / Insurance Cards**：從不變的個人屬性（生日、姓名等）雜湊產生編號。
  3. **Sparse Matrix（稀疏矩陣，Fig. 15.6）**：將 $n \times n$ 矩陣中僅有的 $N$ 個非零元素以 $k = h(i, j)$ 壓縮映射到 $O(N)$ 的一維陣列（例如下三角矩陣可用 $h(i, j) = i(i - 1)/2 + j$）。
  4. **File Signatures（檔案簽章）**：依檔案內容算出精簡雜湊值，只要檔案遭竄改或傳輸漏位元，簽章立刻改變，常用於快速驗證完整性（如學生成績檔）。
  5. **Game Boards（棋盤狀態）**：井字遊戲或西洋棋等盤面位置可用雜湊函數儲存。
  6. **Graphics（電腦圖學網格）**：將場景的 2D 網格映射至 1D 陣列，同一格內的物件點存於同一槽位，大幅加速**最近鄰搜尋（nearest neighbour search）**。

> **原文引用（p.486）**
> "Since a signature depends on the contents of a file, if any change is made to the file, then the signature will change. In this way, the signature of a file can be used as a quick verification to see if anyone has altered the file, or if it has lost a bit during transmission."

**要記住的觀點**：雜湊不只是「存字典」——凡是把大維度空間壓縮成精簡位址或內容指紋（索引、符號表、稀疏矩陣、檔案簽章、空間網格），本質上都是雜湊。

---

## 本章總結（原書收尾）

本書第 15 章末的 *Points to Remember*（p.487–488）將全章收斂為四組記憶錨點：

1. **雜湊表基礎**：雜湊表以 $O(k)$ 空間把鍵 $k$ 存於 $h(k)$，達成 $O(1)$ 搜尋；四大數值雜湊法為除法、乘法、平方取中與折疊法。
2. **開放定址法（Closed Hashing）**：所有元素存於表內（資料值或哨兵值 `-1`），依探測序列解決碰撞——線性探測快取好但有主聚集、二次探測消除主聚集但留次聚集、雙重雜湊同時免除主／次聚集且逼近均勻雜湊。
3. **Rehashing**：表快滿時碰撞激增，需開兩倍大新表並逐一重算搬移。
4. **鏈結法（Chaining）**：每格指向單向鏈結串列，插入為 $O(1)$，搜尋與刪除為 $O(m)$（該槽串列長），最壞退化至 $O(n)$。

> **原文引用（p.487）**
> "When the hash table becomes nearly full, the number of collisions increases, thereby degrading the performance of insertion and search operations. So in rehashing, all the entries in the original hash table are moved to the new hash table which is double the size of the original hash table."

---

## 精選習題／思考題

- **Review Question 3**（p.488）：說明雜湊表相較於直接定址表（direct access table / array）好在哪裡。
- **Review Question 5**（p.488）：分別以本章四種雜湊法計算鍵 `1892, 1921, 2007, 3456` 的雜湊值。
- **Review Question 6**（p.488）：解釋什麼是碰撞與各種碰撞解決技術，並比較你認為哪一種較佳與原因。
- **Review Question 7–9**（p.488）：對同一組鍵 `27, 72, 63, 42, 36, 18, 29, 101` 分別演練線性探測（$m=10$）、二次探測（$m=10, c_1=1, c_2=3$）與雙重雜湊（$m=11, h_1=k\bmod 10, h_2=k\bmod 8$），體會表長改為質數 `11` 後的差異。
- **True or False 1, 5, 6, 8**（p.488）：檢驗四個經典易錯觀念——雜湊表是否基於區域參考性（False）、好雜湊函數能否完全消滅碰撞（False）、$M$ 是否應避開 $2$ 的次方（True）、線性探測是否對輸入分布敏感（True）。

---

## 我的整理：本章帶走的 4 句話

1. **雜湊用「壓縮映射 + 碰撞處理」同時換得 $O(1)$ 查詢與 $O(k)$ 空間**：沒有零碰撞的實用雜湊函數，重點是讓鍵分布夠均勻、算得夠快且具決定性。
2. **開放定址的三級進化就是「一步步打散聚集」**：線性探測快取最好但陷於主聚集 → 二次探測拆掉主聚集卻留次聚集與漏探風險 → 雙重雜湊靠 $h_2(k)$ 讓各鍵步距獨立，終結兩種聚集（務必選質數 $m$）。
3. **開放定址 vs. 鏈結法是「Cache 友善 vs. 高負載彈性」的取捨**：開放定址連續存表、怕表滿（需 Rehash）；鏈結法無聚集、鍵數遠大於表長仍穩健，但多指標空間且傷快取。
4. **雜湊天生無序**：它適合精確查找、快速更新與內容簽章，一旦需要順序走訪或範圍查詢，應改選排序結構或平衡搜尋樹。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.3 Arrays（陣列索引）` + `Ch.6 Linked Lists（單向串列）` + `Ch.14 Searching and Sorting（線性／二元搜尋瓶頸）` → **本章 `Ch.15 Hashing and Collision`** → `Ch.16 Files（檔案索引與雜湊檔組織）`
- **另一本書對應**：[CLRS 第 11 章 Hash Tables](../clrs/ch11-hash-tables.md)
  - **關鍵差異**：Thareja 偏重實務直覺、四種經典數值雜湊法、逐步範例與 Bucket Hashing／應用總覽，未做機率期望值推導亦未討論開放定址刪除所需的墓碑（`DELETED`）標記；CLRS 第 11 章則以嚴格機率分析推導負載因子 $\alpha$ 下的搜尋期望時間（獨立均勻雜湊假設），並深入介紹**全域雜湊（Universal Hashing）**、**完美雜湊（Perfect Hashing）**與開放定址的 `DELETED` 刪除機制。
- **本專案實作對應**：[08-hash-table/README.md](../../08-hash-table/README.md)（實作乘法雜湊函數、分離鏈結 `ChainMap` 含 $\alpha > 1$ 自動擴容、線性探測 `ProbeMap` 含墓碑刪除與重建，並附 5 題 LeetCode 雜湊經典題）
