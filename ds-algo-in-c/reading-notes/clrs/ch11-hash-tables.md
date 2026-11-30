# 第 11 章：Hash Tables（雜湊表）

> 對應原書 PDF p.368–417｜**完整版**

## 這章在幹嘛

許多系統只需要支援字典三大操作——`INSERT`、`SEARCH`、`DELETE`（例如編譯器的符號表、Python 內建 `dict`），不需要排序或範圍查詢。本章展示如何將普通陣列的 $O(1)$ 直接索引推廣成**空間與實際元素數成正比、平均操作只需 $O(1)$** 的 **Hash Table（雜湊表）**。

CLRS 第 4 版徹底現代化了本章脈絡，以五個層次步步推進：

1. **Direct-Address Tables（11.1）**：鍵宇集 $U$ 很小時直接以鍵作陣列索引，三操作皆最壞 $O(1)$，但 $|U|$ 龐大時不可行
2. **Hash Tables 與 Chaining（11.2）**：用雜湊函數壓縮鍵空間、以 **Independent Uniform Hashing** 為理想模型，用鏈結法解決碰撞並證明平均搜尋為 $\Theta(1 + \alpha)$
3. **Hash Functions（11.3）**：對比不推薦的**靜態雜湊**（除法法、乘法法／Multiply-Shift）與推薦的**隨機／全域雜湊（Universal Hashing）**，並處理向量／字串與密碼學雜湊
4. **Open Addressing（11.4）**：無指標、全存表內的探測架構，分析 Double Hashing 與 Linear Probing 的探測次數上界（$\frac{1}{1-\alpha}$ 與 $\frac{1}{\alpha}\ln\frac{1}{1-\alpha}$）
5. **Practical Considerations（11.5，第 4 版全新重心）**：跳脫標準 RAM 模型，剖析現代 CPU **階層式記憶體（Cache）**如何讓 Linear Probing 與無墓碑刪除翻盤，並設計純暫存器執行的 `wee` 雜湊函數

---

## 重點 1：字典問題與直接定址表（Direct-Address Tables, 11.1）

若動態集合只需求字典三操作（`INSERT`、`SEARCH`、`DELETE`），雜湊表是最具威力的工具：雖然最壞情況會退化到和鏈結串列一樣的 $\Theta(n)$，在合理假設下平均查詢只需 $O(1)$。

> **原文引用（PDF p.368）**
> "A hash table is an effective data structure for implementing dictionaries. Although searching for an element in a hash table can take as long as searching for an element in a linked list—Θ(n) time in the worst case—in practice, hashing performs extremely well. Under reasonable assumptions, the average time to search for an element in a hash table is O(1). Indeed, the built-in dictionaries of Python are implemented with hash tables."

雜湊表是普通陣列**直接定址（direct addressing）**的推廣。當所有可能鍵構成的宇集（universe）$U = \{0, 1, \dots, m - 1\}$ 足夠小時，直接配置陣列 `T[0 : m - 1]`，讓槽位（slot）`k` 指向鍵值為 `k` 的元素（無此鍵時存 `NIL`）：

```text
DIRECT-ADDRESS-SEARCH(T, k):  return T[k]
DIRECT-ADDRESS-INSERT(T, x):  T[x.key] = x
DIRECT-ADDRESS-DELETE(T, x):  T[x.key] = NIL
```

三個操作全是**最壞 $O(1)$**（PDF p.369–370）。若不需要外部物件，也可直接把物件塞進陣列槽位裡省去指標空間——甚至連物件裡的 `key` 欄位都能省掉，因為**槽位索引本身就是它的 key**，只需額外機制標示空槽。

**要記住的觀點**：直接定址表在 $|U|$ 小時無懈可擊（最壞 $O(1)$），但一旦 $|U|$ 極大（例如任意字串）且實際儲存的鍵集合 $|K| \ll |U|$，開出大小 $|U|$ 的陣列既不切實際又極度浪費空間。

---

## 重點 2：雜湊映射、碰撞必然性與「獨立均勻雜湊」（11.2）

當 $|K| \ll |U|$ 時，**Hash Table** 把陣列大小壓縮到與實際儲存量成正比的 $m$（空間降至 $\Theta(|K|)$），改由**雜湊函數（hash function）** $h : U \to \{0, 1, \dots, m - 1\}$ 把鍵 $k$ 映射到槽位 $h(k)$。代價是搜尋的 $O(1)$ 保證從「最壞情況」退為「平均情況」（PDF p.371–372）。

因為 $|U| > m$，依鴿籠原理**至少存在兩個不同鍵映射到同一槽位**，這種衝突稱為 **collision（碰撞）**。好的雜湊函數雖然透過「看似隨機」的混合來壓低碰撞（但仍須是**決定性 deterministic** 的：相同 $k$ 永遠產出相同 $h(k)$），卻不可能徹底消滅碰撞，因此必備碰撞解決策略。

> **原文引用（PDF p.372）**
> "(Of course, a hash function h must be deterministic in that a given input k must always produce the same output h(k).) Because |U| > m, however, there must be at least two keys that have the same hash value, and avoiding collisions altogether is impossible. Thus, although a well-designed, 'random'-looking hash function can reduce the number of collisions, we still need a method for resolving the collisions that do occur."

為進行理論分析，CLRS 第 4 版定義了理想模型 **Independent Uniform Hashing（獨立均勻雜湊）**，密碼學上亦稱 **random oracle（隨機預言機）**（PDF p.373）：

> **原文引用（PDF p.373）**
> "An 'ideal' hashing function h would have, for each possible input k in the domain U, an output h(k) that is an element randomly and independently chosen uniformly from the range {0, 1, …, m − 1}. Once a value h(k) is randomly chosen, each subsequent call to h with the same input k yields the same output h(k). We call such an ideal hash function an independent uniform hash function. Such a function is also often called a random oracle [43]."

**要記住的觀點**：獨立均勻雜湊在實務上無法真正實作，但它給出兩條足以支撐整個分析的底線性質——**均勻性**（落入各槽機率皆 $1/m$）與**獨立性**（任意兩不同鍵碰撞機率為 $1/m$）。

---

## 重點 3：鏈結法（Chaining）與負載因子 $\alpha$ 的搜尋分析（11.2）

**Chaining（鏈結法）**可看作「非遞迴版的分治法」：用 $h(k)$ 把 $n$ 個元素隨機切進 $m$ 條獨立的鏈結串列，每條期望長度為 $n/m$（PDF p.374）。

> **原文引用（PDF p.374）**
> "At a high level, you can think of hashing with chaining as a nonrecursive form of divide-and-conquer: the input set of n elements is divided randomly into m subsets, each of approximate size n/m. A hash function determines which subset an element belongs to. Each subset is managed independently as a list."

搭配第 10 章的串列操作，實作只需一行（PDF p.375）：

```text
CHAINED-HASH-INSERT(T, x):  LIST-PREPEND(T[h(x.key)], x)    // 最壞 O(1)（假設 x 不在表中）
CHAINED-HASH-SEARCH(T, k):  return LIST-SEARCH(T[h(k)], k)  // 最壞正比於該串列長度
CHAINED-HASH-DELETE(T, x):  LIST-DELETE(T[h(x.key)], x)     // 雙向串列最壞 O(1)
```

注意兩個實作細節（PDF p.375）：
- `INSERT` 是 $O(1)$ 的前提是**假設 $x$ 尚未在表中**；若需檢查重複，得先多花一次搜尋。
- `DELETE` 吃的是**元素指標 `x`**（不是鍵 `k`），因此串列**應採雙向鏈結（doubly linked）**才能 $O(1)$ 刪除；若用單向串列，刪除仍得線性找前驅，退化到與搜尋同階。

定義**負載因子（load factor）** $\alpha = n/m$（即每條串列的平均元素數，鏈結法中 $\alpha$ 可小於、等於或大於 $1$）。最壞情況全撞在同一格，搜尋退化為 $\Theta(n)$；但在獨立均勻雜湊假設下（設計算 $h(k)$ 為 $O(1)$）：

- **Theorem 11.1（失敗搜尋，PDF p.376–377）**：平均時間為 **$\Theta(1 + \alpha)$**。
  - **證明直覺**：不在表內的鍵 $k$ 等機率落入任一槽，走到串列底端平均檢查 $E[n_{h(k)}] = \alpha$ 個元素，加上算 $h(k)$ 的 $O(1)$ 即得 $\Theta(1 + \alpha)$。
- **Theorem 11.2（成功搜尋，PDF p.377–379）**：平均時間同樣為 **$\Theta(1 + \alpha)$**（精確期望為 $2 + \alpha/2 - \alpha/(2n)$）。
  - **為什麼不能直接套 Theorem 11.1？** 成功搜尋**不可能落入空槽**，串列越長反而越容易被搜到！
  - **證明關鍵一步**：因為新元素採**頭插法（prepend）**，搜到第 $i$ 個插入的元素 $x_i$ 時，排在它前面的必是「比它晚插入（$j > i$）且與它撞到同一槽 $q$」的元素 $x_j$。定義指示隨機變數 $X_{ijq} = I\{\text{搜 } x_i \text{ 且 } h(k_i)=h(k_j)=q\}$，由獨立性得 $E[X_{ijq}] = \frac{1}{nm^2}$；再對所有 $i < j$ 與 $q$ 運用**期望線性性**加總，即得前面平均有 $\frac{\alpha}{2} - \frac{\alpha}{2n}$ 個元素，加上 $x_i$ 本身與雜湊計算為 $\Theta(1 + \alpha)$。

> **原文引用（PDF p.379）**
> "The analysis in the preceding two theorems depends only on two essential properties of independent uniform hashing: uniformity (each key is equally likely to hash to any one of the m slots), and independence (so any two distinct keys collide with probability 1/m)."

**要記住的觀點**：只要維持槽數與元素數同階（$n = O(m) \Rightarrow \alpha = O(1)$），鏈結法就能讓全部字典操作平均 $O(1)$；更棒的是，這套證明只仰賴「成對碰撞機率 $\le 1/m$」，直接為全域雜湊鋪路。

---

## 重點 4：靜態雜湊——除法法、乘法法與 Multiply-Shift（11.3.1）

實務上鍵值分兩大類：可放進單一 $w$-bit 機器字組（如 32/64 位元）的短非負整數，以及變長向量／位元組字串（PDF p.382）。本節先討論單字組整數鍵。

**Static Hashing（靜態雜湊）**在程式中寫死單一固定雜湊函數，只能祈禱輸入資料本身分布夠均勻。CLRS 第 4 版明確指出**已不建議使用靜態雜湊**，但乘法法為後面的隨機雜湊奠定極佳基礎：

> **原文引用（PDF p.382）**
> "Although static hashing is no longer recommended, the multiplication method also provides a good foundation for 'nonstatic' hashing—better known as random hashing—where the hash function is chosen at random from a suitable family of hash functions."

書中整理三種靜態構造（PDF p.382–385）：

| 方法 | 公式 | 核心特徵與限制 |
|---|---|---|
| **除法法（Division）** | $h(k) = k \bmod m$ | 只做一次除法很快，但常要求 $m$ 取**不接近 $2$ 的次方的質數**，限制表長且無平均保證 |
| **一般乘法法（Multiplication）** | $h(k) = \lfloor m(kA \bmod 1) \rfloor$，$0<A<1$ | 表長 $m$ 不再關鍵，可與乘數 $A$ 獨立選擇 |
| **Multiply-Shift 法**（Fig. 11.4） | $h_a(k) = ((ka \bmod 2^w) \ggg (w - \ell))$ | 專為 $m = 2^\ell$ 設計，僅需 **3 道機器指令**（乘法、減法、邏輯右移） |

**Multiply-Shift 運作直覺（PDF p.383–384）**：取 $m = 2^\ell$、固定 $w$-bit 正整數 $a = A \cdot 2^w$（$0 < a < 2^w$）。將 $w$-bit 鍵 $k$ 與 $a$ 相乘得到 $2w$-bit 乘積 $r_1 2^w + r_0$；取 $\bmod\, 2^w$ 等同直接丟掉高字組 $r_1$（剛好就是現代 CPU 無號整數乘法溢位結果！），再將低字組 $r_0$ **邏輯右移 $w - \ell$ 位元**，就抽出 $r_0$ 最高的 $\ell$ 個位元作為雜湊值。
- **書中數值範例（PDF p.384）**：$k = 123456, \ell = 14, m = 2^{14} = 16384, w = 32$，依 Knuth 建議取 $a = 2654435769$，得 $ka = 76300 \cdot 2^{32} + 17612864$，取 $r_0 = 17612864$ 的最高 14 位元即得 $h_a(k) = 67$。

**要記住的觀點**：Multiply-Shift 讓表長可自由取 $2^\ell$、只用三道整數指令就能避開昂貴除法；只要在啟動時把 $a$ 改成「隨機挑選的奇數」，它就立刻升級成極快的實務隨機雜湊。

---

## 重點 5：隨機雜湊與全域雜湊（Random & Universal Hashing, 11.3.2–11.3.3）

任何固定的靜態雜湊函數都有致命弱點：惡意攻擊者（adversary）總能刻意構造 $n$ 個全部撞在同一槽的鍵，把平均查詢打成 $\Theta(n)$。解法與第 7 章隨機化 Quicksort 一脈相承——**把隨機性從「不可控的輸入資料」轉移到「演算法自己」**，在程式啟動時從一個雜湊函數族 $\mathcal{H}$ 中隨機挑出一個 $h$，稱為 **Random Hashing（隨機雜湊）**（PDF p.385）。

> **原文引用（PDF p.385）**
> "Suppose that a malicious adversary chooses the keys to be hashed by some fixed hash function. Then the adversary can choose n keys that all hash to the same slot, yielding an average retrieval time of Θ(n). Any static hash function is vulnerable to such terrible worst-case behavior. The only effective way to improve the situation is to choose the hash function randomly in a way that is independent of the keys that are actually going to be stored. This approach is called random hashing."

**Universal（全域）定義（PDF p.385）**：有限函數族 $\mathcal{H}$（映射 $U \to \{0, \dots, m-1\}$）稱為全域的，若對**任意一對不同鍵** $k_1, k_2 \in U$，使 $h(k_1) = h(k_2)$ 的函數最多佔 $|\mathcal{H}|/m$ 個——亦即隨機抽一個 $h \in \mathcal{H}$ 時，碰撞機率 $\Pr\{h(k_1) = h(k_2)\} \le 1/m$。（註：獨立均勻必全域，但反過來不成立，例如 $U=\{0,\dots,m-1\}$ 上僅含恆等函數的族碰撞機率為 $0$，是全域卻不均勻。）

- **Corollary 11.3（PDF p.386）**：以全域雜湊搭配鏈結法處理任意 $s$ 次操作（內含 $n = O(m)$ 次插入），對**任何輸入序列**（即使由敵手挑選）的期望總時間必為 **$\Theta(s)$**。
  - **證明關鍵一步**：回顧 Theorem 11.2，整個證明只用到成對碰撞機率 $= 1/m$；改用全域族後碰撞機率變為 $\le 1/m$，故每次查詢仍為 $O(1)$，配合期望線性性即得總時間 $\Theta(s)$。

11.3.3 節（PDF p.386–387）也統整了隨機雜湊族可達成的四種強弱性質（機率皆對隨機挑選的 $h \in \mathcal{H}$ 取值）：

| 性質 | 數學條件 | 意義與關係 |
|---|---|---|
| **Uniform（均勻）** | 對任一 $k$ 與任一槽 $q$，$\Pr\{h(k)=q\} = 1/m$ | 單鍵落點完全均勻 |
| **Universal（全域）** | 對任意 $k_1 \neq k_2$，$\Pr\{h(k_1)=h(k_2)\} \le 1/m$ | 支援鏈結法期望 $O(1)$ 的最簡條件 |
| **$\epsilon$-universal** | 對任意 $k_1 \neq k_2$，$\Pr\{h(k_1)=h(k_2)\} \le \epsilon$ | 全域即 $(1/m)$-universal；Multiply-Shift 達成 $(2/m)$-universal |
| **$d$-independent（$d$-獨立）** | 任意 $d$ 個不同鍵同時落在指定 $d$ 槽機率為 $1/m^d$ | 更強的獨立性；第 11.5 節線性探測需要 **5-independent** |

**要記住的觀點**：全域雜湊徹底終結了對輸入分布的盲猜與敵手攻擊——隨機性來自程式啟動時抽 $h$，保證對**每一組**輸入資料都有可證明的期望 $O(1)$ 效能。

---

## 重點 6：構造全域雜湊族（11.3.4）與長輸入／密碼學雜湊（11.3.5）

CLRS 4e 給出兩套可實作的全域族構造（PDF p.387–391）：

### 構造一：數論法（理論乾淨，表長 $m$ 任意）
選一個大於所有可能鍵的質數 $p > m$，令 $\mathbb{Z}_p = \{0,\dots,p-1\}$、$\mathbb{Z}_p^* = \{1,\dots,p-1\}$，定義：

$$h_{ab}(k) = ((ak + b) \bmod p) \bmod m, \qquad \mathcal{H}_{pm} = \{h_{ab} : a \in \mathbb{Z}_p^*,\; b \in \mathbb{Z}_p\}$$

共有 $p(p-1)$ 個函數，且**表長 $m$ 不必是質數**（例：$p=17, m=6 \Rightarrow h_{3,4}(8) = ((3\cdot 8 + 4)\bmod 17)\bmod 6 = 5$）。
- **Theorem 11.4 證明核心直覺（PDF p.388–390）**：對任意不同鍵 $k_1 \neq k_2$，令 $r_1 = (ak_1+b)\bmod p$、$r_2 = (ak_2+b)\bmod p$。因為 $p$ 是質數且 $a \neq 0$，模 $p$ 層級**零碰撞**（$r_1 \neq r_2$），而且從任意不同數對 $(r_1, r_2)$ 可唯一反解出 $(a, b)$，形成 $p(p-1)$ 對 $p(p-1)$ 的**一對一對應**！因此隨機挑 $(a, b)$ 等價於隨機挑相異 $(r_1, r_2) \in \mathbb{Z}_p$；固定 $r_1$ 後，剩下 $p-1$ 個候選 $r_2$ 中最多只有 $\lceil p/m \rceil - 1 \le (p-1)/m$ 個會與 $r_1$ 同餘於 $\bmod\, m$，故碰撞機率 $\le \frac{(p-1)/m}{p-1} = \frac{1}{m}$。

### 構造二：隨機化 Multiply-Shift（實務首選！）
把 11.3.1 的 Multiply-Shift 限制 $a$ 取所有 $w$-bit 正**奇數**：

$$\mathcal{H} = \{h_a : 0 < a < 2^w \text{ 且 } a \text{ 為奇數}\}$$

- **Theorem 11.5（PDF p.390）**：此族為 **$2/m$-universal**（碰撞機率上界 $\le 2/m$）。雖然上界比 $1/m$ 寬兩倍，但僅需三道位元指令的極致速度在實務上遠遠彌補這點差距。

> **原文引用（PDF p.390）**
> "We recommend that in practice you use the following hash-function family based on the multiply-shift method. It is exceptionally efficient and (although we omit the proof) provably 2/m-universal."

### 長輸入（向量／變長字串）與密碼學雜湊（11.3.5）
當輸入超過單一 $w$-bit 字組（例如變長位元組字串），書中點出兩條路線（PDF p.391–392）：
1. **數論推廣**：如 Exercise 11.3-6 的多項式雜湊（對 $d$ 元組做到 $(d-1)/p$-universal）。
2. **Cryptographic Hashing（密碼學雜湊）**：如 NIST 標準 **SHA-256**，或利用現代 CPU 的 **AES-NI** 專用指令實作 CBC-MAC（僅需數十奈秒）。前面加上隨機「鹽值（salt）」字串 $a$ 即可構成雜湊族 $h_a(k) = \text{SHA-256}(a \parallel k) \bmod m$，成為實務上逼近 **random oracle** 的可靠替代品。

> **原文引用（PDF p.392）**
> "Cryptographic hash functions are useful because they provide a way of implementing an approximate version of a random oracle. ... From a practical point of view, constructions of hash function families based on cryptographic hash functions are sensible substitutes for random oracles."

**要記住的觀點**：短整數鍵實務優先選隨機奇數 $a$ 的 Multiply-Shift；變長字串則可用多項式雜湊或加鹽的密碼學雜湊（SHA-256／AES-NI）逼近隨機預言機。

---

## 重點 7：開放定址法（Open Addressing）與刪除陷阱（11.4）

**Open Addressing（開放定址法）**不使用表外串列，所有元素直接住在雜湊表陣列裡（每格要嘛存元素、要嘛是 `NIL`）。因為表會填滿，負載因子必然滿足 **$\alpha \le 1$**。它的最大賣點是**完全免除指標**，省下的記憶體拿來開更大的表長 $m$，反而降低碰撞並加速存取（PDF p.394）。

碰撞時改依鍵 $k$ 專屬的**探測序列（probe sequence）** $\langle h(k, 0), h(k, 1), \dots, h(k, m-1) \rangle$ 依序檢查，其中雜湊函數多帶一個「探測次數 $i$」參數：$h : U \times \{0, \dots, m-1\} \to \{0, \dots, m-1\}$，並要求此序列必須是 $\langle 0, \dots, m-1 \rangle$ 的一個**排列（permutation）**，確保表滿前每格都能被探到。

```text
HASH-INSERT(T, k)                  HASH-SEARCH(T, k)
1  i = 0                           1  i = 0
2  repeat                          2  repeat
3      q = h(k, i)                 3      q = h(k, i)
4      if T[q] == NIL              4      if T[q] == k
5          T[q] = k; return q      5          return q
6      else i = i + 1              6      i = i + 1
7  until i == m                    7  until T[q] == NIL or i == m
8  error "hash table overflow"     8  return NIL
```

**刪除的經典陷阱（PDF p.396）**：不能把被刪的槽位 `q` 直接改回 `NIL`，否則會**截斷**當初插入時曾跳過 `q` 的其他鍵的探測路徑！

> **原文引用（PDF p.396）**
> "Deletion from an open-address hash table is tricky. When you delete a key from slot q, it would be a mistake to mark that slot as empty by simply storing NIL in it. If you did, you might be unable to retrieve any key k for which slot q was probed and found occupied when k was inserted."

一般解法是改寫入特殊標記 **`DELETED`**（插入時可視為空位覆寫，搜尋時不可停步必須跳過）；但一旦累積 `DELETED` 標記，搜尋時間就**不再只取決於負載因子 $\alpha$**——這也是頻繁刪除場景常改用鏈結法的原因（但特例 **Linear Probing** 有無墓碑刪法，見重點 11）。

**要記住的觀點**：開放定址用「算探測序列」取代「存指標」，換得更緊湊的空間與表長；但一般探測法刪除必須留 `DELETED` 墓碑，會讓搜尋效能與真實 $\alpha$ 脫鉤。

---

## 重點 8：雙重雜湊（Double Hashing）與線性探測（Linear Probing, 11.4）

開放定址的理想分析模型是 **Independent Uniform Permutation Hashing（獨立均勻排列雜湊）**：每個鍵的探測序列等機率是 $m!$ 種排列之一。實務難以生成 $m!$ 種排列，CLRS 4e 聚焦兩種保證覆蓋全表的近似法（PDF p.397–399）：

1. **Double Hashing（雙重雜湊）**：使用兩個輔助雜湊函數，同時決定起點與步距：
   $$h(k, i) = (h_1(k) + i \cdot h_2(k)) \bmod m$$
   - **走遍全表的充要條件**：$h_2(k)$ 必須與表長 $m$ **互質**（Exercise 11.4-5）。書中給出兩種最順手的配對：
     - 令 $m = 2^\ell$，並設計 $h_2(k)$ 永遠輸出**奇數**；
     - 令 $m$ 為**質數**，並設計 $h_2(k)$ 永遠輸出 $1 \dots m-1$ 的正整數（例如 $h_1(k) = k \bmod m$、$h_2(k) = 1 + (k \bmod m')$，其中 $m'$ 略小於 $m$ 如 $m-1$）。
   - 在這兩種 $m$ 下，不同 $(h_1(k), h_2(k))$ 組合可產出 **$\Theta(m^2)$** 種探測序列，表現已非常接近理想的 $m!$ 排列雜湊。
2. **Linear Probing（線性探測）**：即雙重雜湊把步距鎖死為 $h_2(k) = 1$ 的特例：
   $$h(k, i) = (h_1(k) + i) \bmod m$$
   - 整條序列全由起點 $h_1(k)$ 決定，因此只有 **$m$** 種不同探測序列。

> **原文引用（PDF p.397）**
> "Double hashing offers one of the best methods available for open addressing because the permutations produced have many of the characteristics of randomly chosen permutations."

![雜湊碰撞兩大解法：Chaining 與 Open Addressing（Double Hashing）](images/ch11-chaining-vs-open-addressing.png)

**要記住的觀點**：從序列多樣性來看，理想模型有 $m!$ 種、Double Hashing 達 $\Theta(m^2)$ 種（切記 $h_2(k)$ 與 $m$ 互質）、Linear Probing 僅 $m$ 種——在標準 RAM 模型下 Double Hashing 顯著勝出。

---

## 重點 9：開放定址法的探測次數分析（Theorem 11.6–11.8, 11.4）

在**獨立均勻排列雜湊、無刪除且 $\alpha = n/m < 1$** 的假設下，CLRS 推導出三個核心期望探測上界（PDF p.399–403）：

- **Theorem 11.6（失敗搜尋，PDF p.400–401）**：期望探測次數至多 **$\dfrac{1}{1 - \alpha}$**。
  - **證明直覺與關鍵一步**：失敗搜尋必先連續撞到 $i-1$ 個已佔槽位，最後一探落空。由條件機率連鎖律，連撞 $i-1$ 次的機率是 $\frac{n}{m} \cdot \frac{n-1}{m-1} \cdots \frac{n-i+2}{m-i+2}$；因為 $n < m$ 時對所有 $j \ge 0$ 恆有 **$\frac{n-j}{m-j} \le \frac{n}{m} = \alpha$**，立刻放縮為 $\Pr\{X \ge i\} \le \alpha^{i-1}$，再套期望尾巴公式 $E[X] = \sum_{i=1}^{\infty} \Pr\{X \ge i\} \le \sum_{i=0}^{\infty} \alpha^i = \frac{1}{1-\alpha}$！

> **原文引用（PDF p.400）**
> "The bound proven, of 1/(1 − α) = 1 + α + α² + α³ + ⋯, has an intuitive interpretation. The first probe always occurs. With probability approximately α, the first probe finds an occupied slot, so that a second probe happens. With probability approximately α², the first two slots are occupied so that a third probe ensues, and so on."

- **Corollary 11.7（插入，PDF p.402）**：期望探測次數同樣至多 **$\dfrac{1}{1 - \alpha}$**（插入本質就是做一次失敗搜尋，把鍵放進第一個空槽）。
- **Theorem 11.8（成功搜尋，PDF p.402–403）**：期望探測次數至多 **$\dfrac{1}{\alpha}\ln\dfrac{1}{1 - \alpha}$**。
  - **證明關鍵一步**：搜鍵 $k$ 會**原封不動重演當初插入 $k$ 的探測序列**！若 $k$ 是第 $i+1$ 個插入的元素，當時負載因子為 $i/m$，由 Corollary 11.7 期望探測至多 $\frac{1}{1 - i/m} = \frac{m}{m - i}$。對全部 $n$ 個鍵取平均 $\frac{1}{n}\sum_{i=0}^{n-1}\frac{m}{m-i}$，再用積分界定調和級數 $\sum_{k=m-n+1}^{m}\frac{1}{k} \le \int_{m-n}^{m}\frac{dx}{x} = \ln\frac{m}{m-n} = \ln\frac{1}{1-\alpha}$，即得結果。

書中給出的直觀對照數字（PDF p.402–403）：

| 負載因子 $\alpha$ | 失敗搜尋／插入期望探測上界 $\frac{1}{1-\alpha}$ | 成功搜尋期望探測上界 $\frac{1}{\alpha}\ln\frac{1}{1-\alpha}$ |
|---|---|---|
| **50%滿（$\alpha = 0.5$）** | $\le 2$ 次 | $< 1.387$ 次 |
| **90%滿（$\alpha = 0.9$）** | $\le 10$ 次 | $< 2.559$ 次 |

**要記住的觀點**：開放定址下只要把 $\alpha$ 壓在常數以下（例如 $\le 0.5$），平均只需不到 2 次探測；但 $\alpha$ 逼近 $1$ 時，失敗搜尋與插入的成本會如 $\frac{1}{1-\alpha}$ 般爆炸。

---

## 重點 10：現代 CPU 的翻盤——階層式記憶體與線性探測（11.5, 11.5.1）

第 11.5 節是 CLRS 第 4 版極具工程深度的重頭戲：常數因子在實務上舉足輕重，而現代 CPU 有兩大現實不在標準 RAM 模型內（PDF p.404–405）：

1. **Memory Hierarchies（階層式記憶體）**：從極快暫存器 → 多層快取（Cache，以如 **64 bytes 的 cache block** 整塊搬運）→ 緩慢的主記憶體。**待在暫存器裡算一個複雜雜湊函數，往往比去主記憶體讀一次隨機槽位還快**；重複存取同一個 cache block 也遠快於跨 block 跳躍。
2. **Advanced Instruction Sets（進階指令集）**：CPU 內建加密／雜湊加速原語（如 AES-NI）。

> **原文引用（PDF p.405）**
> "As a consequence, a complex computation (such as a complicated hash function) that works entirely within the fast registers can take less time than a single read operation from main memory. Furthermore, cache memory is organized in cache blocks of (say) 64 bytes each, which are always fetched together from main memory. There is a substantial benefit for ensuring that memory usage is local: reusing the same cache block is much more efficient than fetching a different cache block from main memory."

這徹底改寫了 **Linear Probing** 與 **Primary Clustering（主聚集）** 的評價（PDF p.407–408）：
- 在 RAM 模型下，連續 $i$ 個已佔槽後方的空槽有 $(i+1)/m$ 機率被下一個鍵填滿，導致長串聚落越滾越大，拖慢探測步數。
- 但在**階層式記憶體模型**下，線性探測連續訪問相鄰記憶體位址，後續多次探測多半命中**同一個 cache block**——主聚集反而成了帶來空間局部性的優勢！

> **原文引用（PDF p.408）**
> "In the standard RAM model, primary clustering is a problem, and general double hashing usually performs better than linear probing. By contrast, in a hierarchical memory model, primary clustering is a beneficial property, as elements are often stored together in the same cache block."

而且理論上只要底層雜湊函數夠隨機，線性探測也能保住常數期望時間：
- **Theorem 11.9（Pagh et al.／Thorup，PDF p.408）**：若 $h_1$ 滿足 **5-independent** 且 $\alpha \le 2/3$，則 Linear Probing 的搜尋、插入與刪除皆為**期望常數時間 $O(1)$**（更一般地，當 $\alpha = 1 - \epsilon$ 時期望時間為 $O(1/\epsilon^2)$）。

**要記住的觀點**：標準 RAM 模型用「探測格數」評分讓 Double Hashing 稱王，但真實硬體是「Cache miss 數」說了算——配上一顆 5-independent 強雜湊函數的 Linear Probing 才是現代 CPU 的首選。

---

## 重點 11：線性探測的無墓碑刪除（`LINEAR-PROBING-HASH-DELETE`, 11.5.1）

許多工程師避開線性探測的另一理由，是以為刪除一定要留 `DELETED` 墓碑。CLRS 4e 展示了不需要任何墓碑的乾淨刪法（PDF p.405–407），關鍵在於定義探測函數 $h(k, i) = (h_1(k)+i)\bmod m$ 的**反函數**：

$$g(k, q) = (q - h_1(k)) \bmod m \quad\text{（鍵 } k \text{ 探測到槽 } q \text{ 所需的步數）}$$

```text
LINEAR-PROBING-HASH-DELETE(T, q)
 1  while TRUE
 2      T[q] = NIL                     // 清空槽 q
 3      q' = q
 4      repeat
 5          q' = (q' + 1) mod m        // 沿 +1 往後找需補位的鍵
 6          k' = T[q']
 7          if k' == NIL
 8              return                 // 遇空槽，代表後面已無可能受影響的鍵
 9      until g(k', q) < g(k', q')     // 關鍵判定：空位 q 在 k' 的探測序中排在 q' 之前？
10      T[q] = k'                      // 把 k' 往前補進 q
11      q = q'                         // 剛空出的 q' 成為下一輪要修補的洞
```

**核心直覺**：若 $g(k', q) < g(k', q')$，表示當初插入 $k'$ 時**一定先經過了槽 $q$（當時被佔）才落腳到槽 $q'$**；現在槽 $q$ 變成了 `NIL`，若不把 $k'$ 搬回 $q$，日後查 $k'$ 就會在 $q$ 撞到 `NIL` 而誤判不存在！搬動後 `q'` 變新洞，繼續往後補，直到撞見真正的 `NIL` 為止。

> **原文引用（PDF p.406）**
> "The deletion procedure works for linear probing, but not for open-address probing in general, because with linear probing keys all follow the same simple cyclic probing sequence (albeit with different starting points)."

![Linear Probing 無墓碑刪除：LINEAR-PROBING-HASH-DELETE（CLRS Fig. 11.6）](images/ch11-linear-probing-delete.png)

**要記住的觀點**：線性探測因為所有鍵共用同一條 $+1$ 循環探測路徑，只需用 $g(k', q) < g(k', q')$ 檢查「補洞需求」就能徹底告別 `DELETED` 墓碑；這招無法推廣到步距各自獨立的 Double Hashing。

---

## 重點 12：為階層式記憶體設計的 `wee` 雜湊函數（★ 11.5.2）

線性探測要達到 Theorem 11.9 的期望 $O(1)$，需要近似 **5-independent** 的高強度雜湊函數；而多虧階層式記憶體，純暫存器運算遠快於主記憶體存取，讓我們負擔得起受密碼學啟發的複雜函數（PDF p.408–412）。

CLRS 4e 為教材設計了一個仿 RC6 區塊加密器、完全在暫存器內運算的 **`wee` 雜湊函數族**（因幾乎不占額外記憶體而得名）：

1. **單輪置換函數 $f_a(k)$**：設機器字組寬為偶數 $w$（如 64），$a$ 為奇數，$b$ 為 $w$-bit 無號整數；$\text{swap}(x)$ 交換 $x$ 的高／低各 $w/2$ 位元：
   $$f_a(k) = \text{swap}\!\left((2k^2 + ak) \bmod 2^w\right)$$
   重複迭代 $r$ 輪（書中推薦 **$r = 4$**）記作 $f_a^{(r)}$；對任何奇數 $a$ 與 $r \ge 0$，$f_a^{(r)}$ 皆為**一對一映射**（Exercise 11.5-1）。
2. **短輸入（長度 $t \le w$ 位元）**：
   $$h_{a,b,t,r}(k) = f_{a + 2t}^{(r)}(k + b) \bmod m$$
   - 加 $b$ 確保長度為 0 的輸入不會永遠映射到固定值；把金鑰改成 $a + 2t$（乘 $2$ 以維持奇數）則確保不同長度的輸入走不同映射。
3. **變長／長輸入擴展（`WEE` 程序，PDF p.410–412）**：先用一對一的 `chop(k)` 把 $t$-bit 輸入切成 $u = \lceil t/w \rceil$ 個 $w$-bit 字組 $\langle k_1, \dots, k_u \rangle$（最高字組不足補 0），再用類似 **CBC-MAC** 的方式串接：

```text
WEE(k, a, b, t, r, m)
1  u = ceil(t / w)
2  <k_1, k_2, ..., k_u> = chop(k)
3  q = b
4  for i = 1 to u
5      q = f_{a + 2t}^(r)(q + k_i)
6  return q mod m
```

作者在 2019 MacBook Pro（$w = 64$）上的實測結果令人印象深刻：

> **原文引用（PDF p.410）**
> "It is surprising how much efficiency can be bought with locality. Experiments (unpublished, by the authors) suggest that evaluating the wee hash function takes less time than probing a single randomly chosen slot in a hash table. ... For large hash tables, evaluating the wee hash function was 2 to 10 times faster than performing a single probe of the hash table."

**要記住的觀點**：在大雜湊表場景中，算完 4 輪密碼學風格的 `wee` 雜湊還比隨機讀一次主記憶體快 2 到 10 倍——把算力花在暫存器裡換取高獨立性，再交給快取友善的 Linear Probing，正是現代高效能雜湊表的黃金組合。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 11 章末的 *Chapter Notes*（PDF p.416–417）梳理了雜湊技術從 1953 年至今的演進脈絡：

- **奠基起源**：Knuth 將雜湊表與鏈結法的發明歸功於 **H. P. Luhn（1953）**；幾乎同時，**G. M. Amdahl** 提出了開放定址的概念。
- **隨機與全域雜湊**：**Bellare 等人**提出 random oracle 概念並分析 CBC-MAC 安全性；**Carter 與 Wegman（1979）**開創了全域雜湊函數族；**Dietzfelbinger 等人**發明 Multiply-Shift 並證明 Theorem 11.5。
- **線性探測平反**：**Thorup** 給出 5-independent 雜湊下線性探測期望常數時間的簡明證明，並描述了無墓碑的線性探測刪除演算法。
- **完美雜湊（Perfect Hashing）**：**Fredman、Komlós 與 Szemerédi** 提出針對靜態集合、完全零碰撞的完美雜湊（第 4 版已將此節移出正文，改於此處簡介）；**Dietzfelbinger 等人**將其推廣至動態集合，做到攤還期望 $O(1)$ 的插入與刪除。
- **硬體與加密啟發**：`wee` 雜湊源自 **RC6** 加密演算法與 Leiserson 等人提出的 `RC6MIX`（及處理變長輸入的 `DOTMIX`）。

> **原文引用（PDF p.416）**
> "Knuth credits H. P. Luhn (1953) for inventing hash tables, along with the chaining method for resolving collisions. At about the same time, G. M. Amdahl originated the idea of open addressing. The notion of a random oracle was introduced by Bellare et al. [43]. Carter and Wegman [80] introduced the notion of universal families of hash functions in 1979."

---

## 精選習題／思考題

- **★ Exercise 11.1-4**（PDF p.371）：如何在充滿垃圾值的巨大直接定址陣列（$m \gg n$）上，透過輔助堆疊陣列做到**初始化、搜尋、插入、刪除全為 $O(1)$**？
- **Exercise 11.2-3 & 11.2-5**（PDF p.379–380）：（11.2-3）把鏈結法的每條串列維持排序，對成功／失敗搜尋、插入、刪除各自有何影響？（11.2-5）用鴿籠原理證明當 $|U| > (n-1)m$ 時，必存在 $n$ 個全撞同一槽的鍵，造成最壞 $\Theta(n)$。
- **★ Exercise 11.4-5**（PDF p.404）：證明雙重雜湊中若 $\gcd(m, h_2(k)) = d \ge 1$，失敗搜尋只會走遍 $(1/d)$ 張表就繞回起點——說明為何必須要求 $h_2(k)$ 與 $m$ 互質。
- **Problem 11-3（Slot-size bound for chaining）**（PDF p.414–415）：將 $n$ 個鍵均勻雜湊進 $n$ 格的鏈結表，利用 Stirling 近似證明最長串列長度的期望值 $E[M] = O(\lg n / \lg\lg n)$（球投箱經典結果）。
- **Problem 11-4（Hashing and authentication）**（PDF p.415–416）：證明 $2$-independent 必為 universal、構造「全域但非 2-獨立」的例子，並證明用 2-independent 雜湊族做訊息認證標籤時，即使敵手擁有無限算力，偽造成功率也至多 $1/p$。

---

## 我的整理：本章帶走的 5 句話

1. **雜湊表的核心交換是用壓縮映射把直接定址的空間從 $|U|$ 降到 $\Theta(|K|)$**：代價是 $O(1)$ 從最壞變成平均，且碰撞無可避免（$|U| > m$）。
2. **別用靜態雜湊賭輸入分布，改用隨機／全域雜湊鎖死期望效能**：在啟動時隨機挑 $h \in \mathcal{H}$（實務首選隨機奇數 $a$ 的 Multiply-Shift），讓任何敵手輸入在鏈結法下都只能拿到期望 $O(1)$。
3. **鏈結法與開放定址的理論分水嶺在於負載因子 $\alpha$**：鏈結法無上限且平均 $\Theta(1+\alpha)$；開放定址免指標、$\alpha < 1$，失敗搜尋 $\le \frac{1}{1-\alpha}$、成功搜尋 $\le \frac{1}{\alpha}\ln\frac{1}{1-\alpha}$。
4. **跳出 RAM 模型看真實 CPU，線性探測反敗為勝**：Cache block 空間局部性讓主聚集變成優點，加上 `LINEAR-PROBING-HASH-DELETE` 能免去 `DELETED` 墓碑，只要配 5-independent 雜湊且 $\alpha \le 2/3$ 就能維持期望 $O(1)$。
5. **暫存器算力遠比主記憶體便宜**：算 4 輪密碼學風格的 `wee` 雜湊仍比一次隨機主記憶體讀取快 2–10 倍，寧可把計算花在暫存器裡做好隨機散列，也不要多換一次 Cache miss。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.5 Probabilistic Analysis（指示隨機變數與期望線性性）` + `Ch.10 Elementary Data Structures（陣列與雙向鏈結串列）` → **本章 `Ch.11 Hash Tables`** → `Ch.12 Binary Search Trees` / `Ch.13 Red-Black Trees`（需要排序與範圍查詢時的有序字典替代品）+ `Ch.16 Amortized Analysis`（動態擴容 rehash 背景）+ `Ch.31 Number-Theoretic Algorithms`（模 $p$ 乘法反元素與互質性質）
- **另一本書對應**：[Thareja 第 15 章 Hashing and Collision](../thareja/ch15-hashing-and-collision.md)
  - **關鍵差異**：Thareja 偏重實務教學、四種靜態數值雜湊法（含平方取中與折疊法）、二次探測、桶式雜湊（Bucket Hashing）與多元系統應用；CLRS 第 4 版則以機率證明建立負載因子期望界線，深入推導**隨機／全域雜湊（數論族與 $2/m$-全域 Multiply-Shift）**，並在 11.5 節納入現代 CPU 階層式記憶體視角、線性探測免墓碑刪除與暫存器級 `wee` 雜湊（完美雜湊僅於 Chapter Notes 簡述，未如第 3 版單列一節）。
- **本專案實作對應**：[08-hash-table/README.md](../../08-hash-table/README.md)（實作 32-bit 乘法雜湊、分離鏈結 `ChainMap` 含 $\alpha > 1$ 自動擴容、線性探測 `ProbeMap` 含墓碑刪除與重建，並附 5 題 LeetCode 經典雜湊題）
