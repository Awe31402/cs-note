# 第 20 章：Elementary Graph Algorithms（基礎圖演算法）

> 對應原書 PDF p.718–761｜**完整版**

## 這章在幹嘛

第 20 章正式開啟 Part VI（Graph Algorithms）。**搜尋一張圖（searching a graph）** 指的是有系統地沿著邊拜訪頂點，藉此挖掘圖的結構資訊——後續的最小生成樹、最短路徑與最大流，幾乎全部建立在這章的搜尋骨架上。

整章由表示法一路推進到兩大經典搜尋與兩大 DFS 應用，構成五段主幹：

1. **圖的表示法（20.1）**：比較**鄰接串列（Adjacency Lists）** 與**鄰接矩陣（Adjacency Matrix）** 的空間、查邊與屬性儲存取捨
2. **廣度優先搜尋 BFS（20.2）**：用單一 FIFO 佇列呈「波前」往外擴散，在 $O(V + E)$ 時間內算出無權圖的**單源最短路徑**並建出廣度優先樹
3. **深度優先搜尋 DFS（20.3）**：一路深入再回溯，產出**深度優先森林**與**發現／完成時間戳記**，證明**括號定理**、**白路徑定理**與**四種邊分類**
4. **拓撲排序 Topological Sort（20.4）**：利用 DFS 無後向邊判別 **DAG**，按完成時間反序輸出線性相依排列，耗時 $\Theta(V + E)$
5. **強連通元件 SCC（20.5）**：在原圖 $G$ 與反轉圖 $G^T$ 上執行兩次 DFS（Kosaraju-Sharir），在 $\Theta(V + E)$ 時間內把有向圖拆解成極大互通群組並縮成 DAG

---

## 重點 1：圖的兩種標準表示法與屬性設計（20.1）

CLRS 介紹表示圖 $G = (V, E)$ 的兩種標準方法，兩者皆適用於有向與無向圖（PDF p.718–722）：

| 面向 | 鄰接串列（Adjacency Lists） | 鄰接矩陣（Adjacency Matrix） |
|---|---|---|
| 核心結構 | 陣列 `G.Adj` 含 $|V|$ 條串列，`Adj[u]` 存 $u$ 的所有鄰居 | $|V| \times |V|$ 矩陣 $A = (a_{ij})$，有邊 $(i, j)$ 則 $a_{ij}=1$ 否則 $0$ |
| 空間複雜度 | **$\Theta(V + E)$**（有向圖總長 $|E|$、無向圖 $2|E|$） | **$\Theta(V^2)$**（與邊數無關；無向圖對稱 $A = A^T$ 可只存上三角省近半空間） |
| 枚舉全部邊 | $\Theta(V + E)$（若 $|E| = \Omega(V)$ 則簡記 $\Theta(E)$） | $\Theta(V^2)$ |
| 查詢邊 $(u, v)$ | 需掃描 `Adj[u]`，最壞 $O(\text{deg}(u))$ | **$O(1)$** 直接索引 `A[u][v]` |
| 加權圖擴充 | 在 `Adj[u]` 的鄰居節點內順帶存權重 $w(u, v)$ | 矩陣項存 $w(u, v)$，無邊存 `NIL`、`0` 或 $\infty$ |
| 適用場景 | **稀疏圖（sparse，$|E| \ll |V|^2$）**，全書預設表示法 | **稠密圖（dense，$|E| \approx |V|^2$）**、需快速查邊或小圖（無權圖每格只需 **1 bit**） |

> **原文引用（PDF p.718–719）**
> "Because the adjacency-list representation provides a compact way to represent sparse graphs—those for which |E| is much less than |V|²—it is usually the method of choice. Most of the graph algorithms presented in this book assume that an input graph is represented in adjacency-list form."

> **原文引用（PDF p.721）**
> "Although the adjacency-list representation is asymptotically at least as space-efficient as the adjacency-matrix representation, adjacency matrices are simpler, and so you might prefer them when graphs are reasonably small. Moreover, adjacency matrices carry a further advantage for unweighted graphs: they require only one bit per entry."

**實作頂點與邊的屬性（Representing attributes，PDF p.721–722）**：偽代碼用 `v.d`、`(u, v).f` 表示頂點或邊的屬性；實際撰寫程式時並無唯一最佳寫法——用 C 寫鄰接串列時，常見做法是配置與 `Adj` 平行的額外陣列（如 `d[1 : |V|]`）；在物件導向語言則常作為 `Vertex` 類別的成員變數。

**要記住的觀點**：稀疏圖首選鄰接串列換取 $\Theta(V+E)$ 空間與線性遍歷；稠密圖或需 $O(1)$ 查邊（如第 23 章全點對最短路徑）才選鄰接矩陣。

---

## 重點 2：廣度優先搜尋（BFS）——波前展開、三色佇列與聚合分析（20.2）

給定圖 $G = (V, E)$ 與單一**源點（source vertex）** $s$，**BFS（Breadth-First Search）** 像水波一樣逐層往外探索：先發現距離 1 的所有鄰居，再發現距離 2、距離 3……直到所有從 $s$ 可達的頂點全被發現。

> **原文引用（PDF p.724）**
> "Breadth-first search is so named because it expands the frontier between discovered and undiscovered vertices uniformly across the breadth of the frontier. You can think of it as discovering vertices in waves emanating from the source vertex."

BFS 用一個 **FIFO 佇列 $Q$**（在任一時刻最多只含相鄰兩波 $k$ 與 $k+1$ 的頂點）搭配三種顏色追蹤進度（PDF p.725–727）：
- **WHITE（白）**：尚未發現（不可達頂點全程保持白色）
- **GRAY（灰）**：已發現且位在搜尋**波前（frontier）**上——**迴圈不變量**：每次進入 `while` 判斷時，佇列 $Q$ 恰好就是所有灰色頂點的集合
- **BLACK（黑）**：已從 $Q$ 取出且其鄰接串列全部掃描完畢，退居波前之後

偽代碼骨架（PDF p.726–727，已修正原書印刷筆誤 `ENQUEUEd` 與漏印 `=`）：

```text
BFS(G, s)
 1  for each vertex u in G.V - {s}
 2      u.color = WHITE;  u.d = +infinity;  u.pi = NIL
 3  s.color = GRAY;  s.d = 0;  s.pi = NIL
 4  Q = empty;  ENQUEUE(Q, s)
 5  while Q != empty
 6      u = DEQUEUE(Q)
 7      for each vertex v in G.Adj[u]
 8          if v.color == WHITE
 9              v.color = GRAY
10              v.d = u.d + 1
11              v.pi = u
12              ENQUEUE(Q, v)
13      u.color = BLACK
```

（提早終止技巧，PDF p.727：若額外計數已發現頂點數，當計數達到 $|V|$ 時即可不必等 $Q$ 清空就提前結束。）

**時間複雜度（聚合分析 Aggregate Analysis，PDF p.728–729）**：初始化後頂點絕不會變回白色，因此每個頂點**至多入隊、出隊各 1 次**（佇列總花費 $O(V)$）；每條鄰接串列只在該頂點出隊時掃描**至多 1 次**（總長 $\Theta(E)$，掃描花費 $O(V + E)$）。加上初始化 $O(V)$，總時間為 **$O(V + E)$**。

> **原文引用（PDF p.729）**
> "The overhead for initialization is O(V), and thus the total running time of the BFS procedure is O(V + E). Thus, breadth-first search runs in time linear in the size of the adjacency-list representation of G."

**要記住的觀點**：關鍵細節是在「**發現白點入隊的那一刻**」就立刻染灰並定下 `v.d`，保證每個頂點只會進佇列一次，將總時間鎖死在線性 $O(V + E)$。

---

## 重點 3：BFS 最短路徑正確性證明與廣度優先樹（20.2）

令 $\delta(s, v)$ 表示從 $s$ 到 $v$ 的**最短路徑距離**（最少邊數，不可達則為 $\infty$）。CLRS 用嚴謹的四步鏈證明 BFS 結束後必有 $v.d = \delta(s, v)$（PDF p.729–734）：

1. **Lemma 20.1（無權邊三角不等式）**：對任意邊 $(u, v) \in E$，必有 $\delta(s, v) \le \delta(s, u) + 1$。
2. **Lemma 20.2（上界性質）**：演算法全程對每個頂點皆滿足 $v.d \ge \delta(s, v)$。（白話直覺：任何有限的 $v.d$ 都對應一條實際走過的合法路徑邊數，不可能比最短路徑還短；形式上對 `ENQUEUE` 次數做歸納。）
3. **Lemma 20.3 & Corollary 20.4（佇列單調性）**：佇列 $Q = \langle v_1, \dots, v_r \rangle$ 永遠滿足 $v_r.d \le v_1.d + 1$ 且 $v_1.d \le v_2.d \le \dots \le v_r.d$（即呈現 $\langle k, \dots, k, k+1, \dots, k+1 \rangle$）。因此，**頂點入隊時的 $d$ 值隨時間單調非遞減**。
4. **Theorem 20.5（BFS 正確性）——反證法最關鍵一步**：
   - 假設存在算錯的頂點（$v.d > \delta(s, v)$），挑選其中**真實最短距離 $\delta(s, v)$ 最小者 $v$**（顯然 $v \ne s$ 且可達）。
   - 取某條從 $s$ 到 $v$ 的最短路徑上緊鄰 $v$ 的前驅 $u$，滿足 $\delta(s, v) = \delta(s, u) + 1$。因 $\delta(s, u) < \delta(s, v)$，依最小性挑選 $u$ 必已算對：$u.d = \delta(s, u)$，故 $v.d > u.d + 1$。
   - 考慮 **$u$ 出隊的那一刻**，掃描邊 $(u, v)$ 時 $v$ 只可能是三種顏色之一：
     - 若 $v$ 為 **WHITE**：演算法立刻設 $v.d = u.d + 1$，矛盾！
     - 若 $v$ 為 **BLACK**：$v$ 比 $u$ 早出隊，依 Corollary 20.4 有 $v.d \le u.d$，矛盾！
     - 若 $v$ 為 **GRAY**：$v$ 是由某個比 $u$ 更早出隊的 $w$ 發現的，故 $v.d = w.d + 1 \le u.d + 1$，再度矛盾！

> **原文引用（PDF p.732）**
> "Let G = (V, E) be a directed or undirected graph, and suppose that BFS is run on G from a given source vertex s ∈ V. Then, during its execution, BFS discovers every vertex v ∈ V that is reachable from the source s, and upon termination, v.d = δ(s, v) for all v ∈ V. Moreover, for any vertex v ≠ s that is reachable from s, one of the shortest paths from s to v is a shortest path from s to v.π followed by the edge (v.π, v)."

**廣度優先樹（Breadth-First Tree）與路徑還原（Lemma 20.6，PDF p.733–734）**：由所有可達頂點與前驅邊 $E_\pi = \{(v.\pi, v) : v \in V_\pi - \{s\}\}$ 構成的子圖 $G_\pi$ 是一棵以 $s$ 為根的樹，樹上從 $s$ 到任一點 $v$ 的唯一簡單路徑就是原圖的最短路徑。呼叫遞迴程序 `PRINT-PATH(G, s, v)` 沿 `v.π` 回溯即可在 $O(\text{路徑長度})$ 時間印出。注意：改變鄰接串列內的鄰居順序可能產生**不同的廣度優先樹**，但**距離 `v.d` 永遠不變**（PDF p.727）。

**要記住的觀點**：BFS 能保最短路徑的根本原因，是 FIFO 佇列維持了「入隊距離單調遞增」——讓最短路徑上每一跳的前驅 $u$ 絕不會晚於錯誤的繞路被展開。

---

## 重點 4：深度優先搜尋（DFS）——森林、時間戳記與 $\Theta(V + E)$ 分析（20.3）

**DFS（Depth-First Search）** 採取截然不同的策略：永遠從**最近剛發現**且仍有未探索出邊的頂點繼續往深處走，走到底再**回溯（backtrack）**；若全圖還有白色頂點，就挑一個當新源點重新啟動，直到所有頂點都被拜訪。

> **原文引用（PDF p.736）**
> "Depth-first search explores edges out of the most recently discovered vertex v that still has unexplored edges leaving it. Once all of v’s edges have been explored, the search “backtracks” to explore edges leaving the vertex from which v was discovered."

與 BFS 相比，DFS 有兩個核心結構特徵（PDF p.736–739）：
1. **深度優先森林（Depth-First Forest）**：前驅子圖 $G_\pi = (V, E_\pi)$ 包含**全部頂點**，由多棵不相交的深度優先樹構成。
2. **雙時間戳記（Timestamps）**：全域計數器 `time` 在 $1 \dots 2|V|$ 遞增，每個頂點記錄兩個時刻：
   - **`u.d`（discovery time）**：第一次發現 $u$、染灰的時刻
   - **`u.f`（finish time）**：掃完 `Adj[u]`、染黑的時刻（恆滿足 $1 \le u.d < u.f \le 2|V|$）

偽代碼骨架（PDF p.737–738）：

```text
DFS(G)
 1  for each vertex u in G.V
 2      u.color = WHITE;  u.pi = NIL
 3  time = 0
 4  for each vertex u in G.V
 5      if u.color == WHITE
 6          DFS-VISIT(G, u)

DFS-VISIT(G, u)
 1  time = time + 1;  u.d = time;  u.color = GRAY
 2  for each vertex v in G.Adj[u]
 3      if v.color == WHITE
 4          v.pi = u
 5          DFS-VISIT(G, v)
 6  time = time + 1;  u.f = time;  u.color = BLACK
```

**複雜度（聚合分析，PDF p.739）**：`DFS` 主迴圈花 $\Theta(V)$；`DFS-VISIT` 對每個頂點**恰好呼叫 1 次**（因一進來就染灰），其內層迴圈總共執行 $\sum_{v \in V} |\text{Adj}[v]| = \Theta(E)$ 次，總時間為 **$\Theta(V + E)$**。

> **原文引用（PDF p.739）**
> "The procedure DFS-VISIT is called exactly once for each vertex v ∈ V, since the vertex u on which DFS-VISIT is invoked must be white and the first thing DFS-VISIT does is paint vertex u gray. ... The running time of DFS is therefore Θ(V + E)."

**要記住的觀點**：DFS 不只用來「走遍圖」——它順手幫每個頂點蓋上的 `[u.d, u.f]` 雙時間戳記，才是後續判環、拓撲排序與強連通元件真正的結構黃金。

---

## 重點 5：DFS 兩大結構定理——括號定理與白路徑定理（20.3）

DFS 的遞迴呼叫堆疊賦予時間戳記極強的數學結構（PDF p.740–742）：

1. **Theorem 20.7（Parenthesis Theorem，括號定理）與 Corollary 20.8**：
   - 把發現 $u$ 想成印出左括號 `(u`，完成 $u$ 想成印出右括號 `u)`，整段輸出必為合法嵌套的括號字串。
   - 對任意兩頂點 $u, v$，區間 $[u.d, u.f]$ 與 $[v.d, v.f]$ **絕不部分重疊**，只會是三選一：**完全不相交**（互非子孫）、**$[u.d, u.f] \subset [v.d, v.f]$**（$u$ 是 $v$ 的真子孫），或 **$[v.d, v.f] \subset [u.d, u.f]$**（$v$ 是 $u$ 的真子孫）。
   - 白話直覺：遞迴是後進先出（LIFO）的——若 $v$ 在 $u$ 還是灰色時被發現，$v$ 的整棵子樹必然在回到 $u$ 並結束 $u$ 之前先全部跑完。

> **原文引用（PDF p.740）**
> "Another important property of depth-first search is that discovery and finish times have parenthesis structure. If the DFS-VISIT procedure were to print a left parenthesis “(u” when it discovers vertex u and to print a right parenthesis “u)” when it finishes u, then the printed expression would be well formed in the sense that the parentheses are properly nested."

2. **Theorem 20.9（White-Path Theorem，白路徑定理）**：
   - 在 DFS 森林中，**$v$ 是 $u$ 的子孫 $\iff$ 在發現 $u$ 的時刻 $u.d$，圖中存在一條從 $u$ 到 $v$、沿途全為白色頂點的路徑**。
   - **證明最關鍵一步（$\Leftarrow$ 方向）**：反證假設 $v$ 沒成為 $u$ 的子孫，取這條白路徑上**第一個沒成為 $u$ 子孫的頂點 $v$**，其前驅 $w$ 必已成為 $u$ 的子孫（故 $w.f \le u.f$）。因為探索 $w$ 時必須檢查邊 $(w, v)$，$v$ 必在 $u$ 被發現之後、$w$ 結束之前就被發現：$u.d < v.d < w.f \le u.f$。再套用括號定理，區間 $[v.d, v.f]$ 只能被 $[u.d, u.f]$ 完整包住——$v$ 還是 $u$ 的子孫，矛盾！

> **原文引用（PDF p.742）**
> "In a depth-first forest of a (directed or undirected) graph G = (V, E), vertex v is a descendant of vertex u if and only if at the time u.d that the search discovers u, there is a path from u to v consisting entirely of white vertices."

![DFS 括號定理與四種邊分類](images/ch20-dfs-parenthesis-edges.png)

**要記住的觀點**：括號定理把樹上的「祖先—子孫關係」翻譯成 $O(1)$ 可比的區間包含關係；白路徑定理則是後面證明「有環必出後向邊」與「SCC 時間排序」的萬用工具。

---

## 重點 6：DFS 四種邊分類與無向圖簡化定理（20.3）

依 DFS 森林 $G_\pi$ 的祖先／子孫關係，圖中每條邊 $(u, v)$ 可精確歸類為四種（PDF p.742–745）：

| 邊的種類 | 定義 | 探索 $(u, v)$ 時 $v$ 的顏色 | 時間戳記關係（Ex. 20.3-5） | 無向圖是否存在？ |
|---|---|---|---|---|
| **樹邊（Tree edge）** | $G_\pi$ 中的邊（藉此首次發現 $v$） | **WHITE** | $u.d < v.d < v.f < u.f$ | 是 |
| **後向邊（Back edge）** | $u$ 指向其**祖先** $v$（有向圖含自環） | **GRAY** | $v.d \le u.d < u.f \le v.f$ | 是 |
| **前向邊（Forward edge）** | 非樹邊，$u$ 指向其**真子孫** $v$ | **BLACK** | $u.d < v.d < v.f < u.f$ | **否**（Thm. 20.10） |
| **交叉邊（Cross edge）** | 其餘邊（同樹非祖孫，或跨不同樹） | **BLACK** | $v.d < v.f < u.d < u.f$ | **否**（Thm. 20.10） |

為什麼遇到 **GRAY** 一定是後向邊？因為所有灰色頂點構成一條對應目前活躍 `DFS-VISIT` 堆疊的**單一祖孫鏈**，而 DFS 永遠從最深的灰點出發探索，撞到任何灰點必然是撞回祖先！

> **原文引用（PDF p.743）**
> "For the second case, observe that the gray vertices always form a linear chain of descendants corresponding to the stack of active DFS-VISIT invocations. ... Depth-first search always explores from the deepest gray vertex, so that an edge that reaches another gray vertex has reached an ancestor."

**Theorem 20.10（無向圖邊分類簡化，PDF p.744）**：在**無向圖**的 DFS 中，**每一條邊不是樹邊就是後向邊**（絕不會出現前向邊與交叉邊）。
- **直覺與關鍵一步**：對無向邊 $(u, v)$ 不失一般性設 $u.d < v.d$。因為 $v$ 在 $u$ 的鄰接串列中，$v$ 必在 $u$ 變黑前被發現並完成。若這條邊第一次被掃到是從 $u \to v$，此時 $v$ 必為白色（否則早從 $v \to u$ 掃過），成為**樹邊**；若第一次是從 $v \to u$，$u$ 此刻正處於灰色，成為**後向邊**。

> **原文引用（PDF p.744）**
> "In a depth-first search of an undirected graph G, every edge of G is either a tree edge or a back edge."

**要記住的觀點**：看到灰點就是後向邊（環的證據）；而無向圖的邊因為雙向對稱，DFS 結構大幅簡化——只有樹邊與後向邊兩種可能。

---

## 重點 7：DAG 判環引理與拓撲排序 `TOPOLOGICAL-SORT`（20.4）

**拓撲排序（Topological Sort）** 針對**有向無環圖（Directed Acyclic Graph, DAG）** $G = (V, E)$，找出一組所有頂點的線性排列，使得每條有向邊 $(u, v)$ 的起點 $u$ 都排在 $v$ 之前（就像把所有頂點排在一條水平線上，讓每支箭頭都由左向右指，例如 Fig. 20.7 的 Bumstead 教授穿衣順序）。若圖中有環，則不存在任何拓撲排序。

> **原文引用（PDF p.747）**
> "A topological sort of a dag G = (V, E) is a linear ordering of all its vertices such that if G contains an edge (u, v), then u appears before v in the ordering. Topological sorting is defined only on directed graphs that are acyclic; no linear ordering is possible when a directed graph contains a cycle."

DFS 版本的拓撲排序驚人地簡短，且時間為 **$\Theta(V + E)$**（PDF p.747）：

```text
TOPOLOGICAL-SORT(G)
 1  call DFS(G) to compute finish times v.f for each vertex v
 2  as each vertex is finished, insert it onto the front of a linked list
 3  return the linked list of vertices
```

**兩步嚴謹證明（Lemma 20.11 + Theorem 20.12，PDF p.748–749）**：
1. **Lemma 20.11（判環定理）**：有向圖 $G$ 無環 $\iff$ DFS **不產生任何後向邊**。
   - **$\Leftarrow$ 關鍵一步**：若圖有環 $c$，取環中**最早被發現**的頂點 $v$ 以及環上指向它的邊 $(u, v)$；在時刻 $v.d$ 環上從 $v$ 到 $u$ 全是白色，依**白路徑定理** $u$ 必成 $v$ 的子孫，故 $(u, v)$ 必為後向邊！
2. **Theorem 20.12（正確性）**：只要證明對 DAG 中任一條邊 $(u, v)$ 皆有 **$v.f < u.f$**（完成時間反序即合法拓撲序）。探索 $(u, v)$ 時：
   - $v$ **不可能是 GRAY**（否則為後向邊，違反 Lemma 20.11）。
   - 若 $v$ 是 **WHITE**：$v$ 成為 $u$ 的子孫，必先完成，故 $v.f < u.f$。
   - 若 $v$ 是 **BLACK**：$v$ 早就完成了，而 $u$ 此刻還沒完成，故 $v.f < u.f$。

> **原文引用（PDF p.748）**
> "A directed graph G is acyclic if and only if a depth-first search of G yields no back edges."

（補充：Exercise 20.4-5（PDF p.750）另外提出反覆挑「入度為 0」頂點並刪出邊的 $O(V + E)$ 做法，即 Kahn 演算法。）

**要記住的觀點**：DAG 中對任意邊 $(u, v)$，終點 $v$ 永遠比起點 $u$ 先完成（$v.f < u.f$），因此把 DFS 完成順序倒過來，天然就是合法的拓撲排序。

---

## 重點 8：強連通元件（SCC）與元件圖 $G^{\text{SCC}}$ 的 DAG 本質（20.5）

有向圖的**強連通元件（Strongly Connected Component, SCC）** 是一個極大頂點子集 $C \subseteq V$，使得 $C$ 內任兩點 $u, v$ **雙向互達**（$u \leadsto v$ 且 $v \leadsto u$）。許多有向圖演算法都先將圖拆成 SCC，在各元件內各自求解，再依元件間的連接結構合併答案（PDF p.750–753）。

> **原文引用（PDF p.750）**
> "Recall from Appendix B that a strongly connected component of a directed graph G = (V, E) is a maximal set of vertices C ⊆ V such that for every pair of vertices u, v ∈ C, both u ⇝ v and v ⇝ u, that is, vertices u and v are reachable from each other."

演算法仰賴兩個關鍵衍生圖：
1. **轉置圖（Transpose Graph）$G^T = (V, E^T)$**：把 $G$ 的所有邊反向，用鄰接串列建構需 $\Theta(V + E)$。重要事實：**$G$ 與 $G^T$ 擁有完全相同的強連通元件**（雙向可達在邊反轉後依然成立）。
2. **元件圖（Component Graph）$G^{\text{SCC}} = (V^{\text{SCC}}, E^{\text{SCC}})$**：把每個 SCC 縮成單一超級頂點；只要 $G$ 有邊從 $C_i$ 連到 $C_j$，就在 $G^{\text{SCC}}$ 連邊 $(v_i, v_j)$。
   - **Lemma 20.13（縮點必為 DAG）**：若不同元件 $C, C'$ 間存在路徑 $u \leadsto u'$（$u \in C, u' \in C'$），則絕不可能同時存在回頭路徑 $v' \leadsto v$，否則兩者互相可達，違反 SCC 的極大性！因此 **$G^{\text{SCC}}$ 必定是 DAG**。

**要記住的觀點**：任何複雜的有向圖，只要把每個強連通元件縮成一個點，宏觀上立刻坍縮成一張乾淨的 DAG（$G^{\text{SCC}}$）。

---

## 重點 9：兩次 DFS 求 SCC 演算法與正確性直覺（20.5）

CLRS 採用 **Kosaraju-Sharir 兩次 DFS 演算法**，總耗時 **$\Theta(V + E)$**（PDF p.752）：

```text
STRONGLY-CONNECTED-COMPONENTS(G)
 1  call DFS(G) to compute finish times u.f for each vertex u
 2  create G^T
 3  call DFS(G^T), but in the main loop of DFS, consider the vertices
        in order of decreasing u.f (as computed in line 1)
 4  output the vertices of each tree in the depth-first forest
        formed in line 3 as a separate strongly connected component
```

![兩次 DFS 求強連通元件（SCC）運作原理](images/ch20-scc-two-pass-dfs.png)

**為什麼「第一次算 $f$ → 反轉圖 → 依 $f$ 遞減再 DFS」剛好切出每個 SCC？** 定義元件最早發現時間 $d(U) = \min_{u\in U} u.d$ 與最晚完成時間 $f(U) = \max_{u\in U} u.f$，整套證明分三步（PDF p.753–756）：

1. **Lemma 20.14（跨元件邊必由高 $f$ 指向低 $f$）**：若 $G$ 有邊 $(u, v)$ 從 $C'$ 連到 $C$，則必有 **$f(C') > f(C)$**。
   - **兩情況直覺**：若 $C'$ 先被發現（$d(C') < d(C)$），透過邊 $(u, v)$ 與**白路徑定理**，整個 $C$ 都會被吸進 $C'$ 根節點的子樹裡，故 $C'$ 最後才完成；若 $C$ 先被發現（$d(C) < d(C')$），依 Lemma 20.13 $C$ 無法到達 $C'$，因此 $C$ 會先全部跑完，$C'$ 甚至還沒動過，故 $C'$ 完成得更晚！
2. **Corollary 20.15（反轉圖 $G^T$ 的單向門）**：取 Lemma 20.14 的逆否命題再翻轉邊方向——在 $G^T$ 中，**若 $f(C) > f(C')$，則絕不存在從 $C$ 指向 $C'$ 的邊**（所有離開 $C$ 的跨元件邊只能指往 $f$ 更大的元件）。
3. **Theorem 20.16（正確性歸納證明）**：第二次在 $G^T$ 上依 $u.f$ 由大到小選樹根時：
   - 第一個樹根落入 $f(C)$ 最大的元件 $C$：它在 $G^T$ 裡**沒有任何出邊通往其他元件**，因此 DFS 被完美「困在」$C$ 內，整棵樹恰等於 $C$！
   - 往後每次選新根 $u \in C$，所有比 $f(C)$ 大的元件都**已經拜訪變黑**了；任何離開 $C$ 的邊全撞在已拜訪元件上無法外溢，故每棵樹精準對應一個 SCC（等價於依 $G^{\text{SCC}}$ 的拓撲序逐一拆解元件）。

> **原文引用（PDF p.753）**
> "Let C and C′ be distinct strongly connected components in directed graph G = (V, E). Suppose that there is an edge (u, v) ∈ E, where u ∈ C′ and v ∈ C. Then f(C′) > f(C)."

> **原文引用（PDF p.755）**
> "In general, when the depth-first search of G^T in line 3 visits any strongly connected component, any edges out of that component must be to components that the search has already visited. Each depth-first tree, therefore, corresponds to exactly one strongly connected component."

**要記住的觀點**：反轉邊的目的，是把 $G^{\text{SCC}}$ 的拓撲「起點」變成 $G^T$ 裡出不去的「死胡同（sink）」，讓第二次 DFS 逐一剝下每個 SCC 而不外溢。

---

## 重點 10：BFS vs. DFS 設計對照與單源／多源取捨（20.2–20.5 綜合）

把本章兩大搜尋引擎並排比較，能看清它們在 CLRS 中的分工：

| 比較項目 | 廣度優先搜尋 BFS（20.2） | 深度優先搜尋 DFS（20.3） |
|---|---|---|
| 探索順序與輔助結構 | 逐層波前展開，使用 **FIFO 佇列 $Q$** | 一路深入再回溯，使用**遞迴（或顯式堆疊）** |
| 源點設計（Footnote 3） | **單一源點 $s$**（只遍歷從 $s$ 可達者） | **多源點**（外層迴圈掃遍全部 $V$） |
| 前驅子圖 $G_\pi$ | 單棵**廣度優先樹**（含最短路徑） | 多棵樹構成的**深度優先森林** |
| 時間複雜度（串列／矩陣） | $O(V + E)$ ／ $O(V^2)$（Ex. 20.2-4） | $\Theta(V + E)$ ／ $\Theta(V^2)$ |
| 顏色位元優化 | 實務上灰／黑可合一，**1 bit 即可**（Footnote 1、Ex. 20.2-3） | 單純遍歷可省略黑化（Ex. 20.3-4），但**邊分類／判環需三色** |
| 核心副產物與下游應用 | 無權圖最短距離 $\delta(s, v)$；Prim（Ch.21）、Dijkstra（Ch.22）原型 | 時間戳記 $[d, f]$ 與四種邊；判環、拓撲排序（20.4）、SCC（20.5）、關節點與橋（Prob. 20-2） |

作者在 Footnote 3 特地解釋了為什麼看似不對稱地把 BFS 寫成單源、DFS 寫成多源：

> **原文引用（PDF p.761）**
> "It may seem arbitrary that breadth-first search is limited to only one source whereas depth-first search may search from multiple sources. ... Breadth-first search usually serves to find shortest-path distances and the associated predecessor subgraph from a given source. Depth-first search is often a subroutine in another algorithm, as we’ll see later in this chapter."

**要記住的觀點**：BFS 本身常是「最終解」（算單源最短跳數）；DFS 則更常扮演「結構探針子程序」，產出時間戳記與邊分類供上層演算法使用。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 20 章末的 *Chapter Notes*（PDF p.760–761）梳理了基礎圖演算法的歷史系譜：

- **經典參考書**：Even 與 Tarjan 的專著是圖演算法領域的重要文獻。
- **BFS 的雙重起源**：**Moore** 在解迷宮路徑時發現 BFS；**Lee** 則在電路板佈線（routing wires on circuit boards）問題中獨立重新發現了相同演算法。
- **鄰接串列與 DFS 的推手**：**Hopcroft 與 Tarjan** 率先提倡稀疏圖應改用鄰接串列而非鄰接矩陣，並首次揭示 DFS 在演算法設計上的核心威力（DFS 自 1950 年代末即廣泛用於人工智慧程式）。
- **拓撲排序與 SCC 演算法家族**：**Knuth** 首先提出線性時間拓撲排序；**Tarjan**（1972）提出單次 DFS 的線性 SCC 演算法；本章 20.5 的兩次 DFS 演算法改編自 Aho、Hopcroft 與 Ullman，歸功於 **S. R. Kosaraju**（未發表）與 **Sharir**；另外 **Dijkstra** 與 **Gabow** 也各自發展了基於「收縮環（contracting cycles）」的 SCC 演算法。

> **原文引用（PDF p.760–761）**
> "Breadth-first search was discovered by Moore [334] in the context of finding paths through mazes. Lee [280] independently discovered the same algorithm in the context of routing wires on circuit boards."

> **原文引用（PDF p.761）**
> "The algorithm for strongly connected components in Section 20.5 is adapted from Aho, Hopcroft, and Ullman [6], who credit it to S. R. Kosaraju (unpublished) and Sharir [408]."

---

## 精選習題／思考題

- **Exercise 20.1-6**（PDF p.723）：多數吃鄰接矩陣的圖演算法都需要 $\Omega(V^2)$ 時間，但有個著名例外——請在給定鄰接矩陣下，只花 **$O(V)$** 時間判斷有向圖是否含有**通用匯點（universal sink**，入度 $|V|-1$、出度 $0$）。
- **Exercise 20.2-7**（PDF p.735）：摔角手「正派（babyfaces）vs. 反派（heels）」對立分組——用 BFS 在 $O(n + r)$ 時間內判定圖是否可二著色（二分圖判定）。
- **Exercise 20.3-5 & 20.4-5**（PDF p.745, 750）：前者證明有向圖四種邊與時間戳記區間的充要條件；後者要求以 $O(V + E)$ 實作「反覆移除入度為 0 頂點」的拓撲排序（Kahn 演算法），並分析遇環時的行為。
- **Exercise 20.5-3**（PDF p.756）：Bacon 教授把 SCC 演算法改成「第二次 DFS 直接跑在**原圖 $G$** 上，但改依**完成時間由小到大**掃描」——這個簡化版一定正確嗎？（極佳的 SCC 概念防呆考題！）
- **Problem 20-2（Articulation points, bridges, and biconnected components）**（PDF p.758–759）：透過定義 `v.low` 與 DFS 樹邊／後向邊，在 $O(E)$ 時間內一次找出無向連通圖的所有**關節點（articulation points）**、**橋（bridges）** 與**雙連通元件（biconnected components）**。

---

## 我的整理：本章帶走的 5 句話

1. **稀疏用串列 $\Theta(V+E)$、稠密或 $O(1)$ 查邊用矩陣 $\Theta(V^2)$**：兩套表示法決定所有圖演算法的漸近底線。
2. **BFS 靠 FIFO 佇列維持波前單調性**：每個點入隊即染灰定距，只入隊一次，因此 $O(V+E)$ 就保證算出無權圖單源最短路徑。
3. **DFS 的靈魂是時間戳記 `[d, f]` 與三色邊分類**：括號定理保證區間完全嵌套或不相交，白路徑定理刻畫子孫充要條件，遇到灰點（後向邊）就是有環。
4. **DAG 拓撲排序就是 DFS 完成時間的反序**：無後向邊保證每條邊 $(u, v)$ 都滿足 $v.f < u.f$，把完成順序倒排即成線性相依序。
5. **Kosaraju-Sharir 求 SCC 靠「高 $f$ 往低 $f$ 流」＋「反轉變死胡同」**：原圖跨元件邊必滿足 $f(C') > f(C)$，反轉成 $G^T$ 後從最大 $f$ 出發便被困在單一 SCC 裡，兩次 DFS 總計 $\Theta(V+E)$。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.10 Elementary Data Structures（Queue / Linked List）` + `Ch.16 Amortized Analysis（Aggregate Analysis）` + `Appendix B（Graph Definitions）` → **本章 `Ch.20 Elementary Graph Algorithms`** → `Ch.21 Minimum Spanning Trees（Prim / Kruskal）` + `Ch.22 Single-Source Shortest Paths（DAG Shortest Paths 依賴拓撲排序、Dijkstra 延伸 BFS）` + `Ch.23 All-Pairs Shortest Paths（鄰接矩陣）` + `Ch.24 Maximum Flow（Edmonds-Karp 用 BFS 找最短增廣路徑）`
- **另一本書對應**：[Thareja 第 13 章 Graphs](../thareja/ch13-graphs.md)（13.5–13.7 表示法、BFS/DFS、拓撲排序；13.4 關節點與橋）
  - **關鍵差異**：Thareja 第 13 章偏向概念全景與實作步驟，額外涵蓋鄰接多重串列與 MST／Dijkstra／Warshall，且拓撲排序只採入度佇列法（Kahn）、未涵蓋 SCC 演算法；CLRS 第 20 章則聚焦在基礎搜尋的嚴謹理論基石——完整證明 BFS 最短路徑、DFS 括號／白路徑定理、四種邊分類、DFS 版拓撲排序與 Kosaraju-Sharir 強連通元件，並將 MST 與最短路徑獨立展開至 Ch.21–23。
- **本專案實作對應**：
  - [20-bfs-dfs/README.md](../../20-bfs-dfs/README.md)（鄰接串列圖結構、BFS 最短路徑、DFS 時間戳記與括號定理驗證、四種邊分類與 Kosaraju SCC 的 C 實作與測試）
  - [21-topological-sort/README.md](../../21-topological-sort/README.md)（CSR 有向圖、Kahn 演算法、三色 DFS 拓撲排序與找環實作，含 CLRS Fig. 20.7 穿衣順序測試）
