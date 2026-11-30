# 第 13 章：Graphs（圖）

> 對應原書 p.383–423（PDF p.397–437，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

前面各章的樹（Tree）只允許嚴格的「父子階層」關係；當現實世界的實體之間存在任意多對多連結（如航線、電路、程式呼叫、專案相依）時，就需要把樹一般化成**圖（Graph）**。

整章由概念到經典演算法分成五段主幹：
1. **圖論基礎與結構性質（13.1–13.4）**：無向／有向圖術語、連通性分級、**傳遞閉包（Transitive Closure）**、**雙連通分量（Bi-connected Components）** 與關節點／橋
2. **記憶體表示法（13.5）**：**鄰接矩陣（Adjacency Matrix）**（含矩陣冪次求路徑數）、**鄰接串列（Adjacency List）** 與邊導向的**鄰接多重串列（Adjacency Multi-list）**
3. **圖的走訪與排序（13.6–13.7）**：統一三態 `STATUS` 模型下的 **BFS（廣度優先）**、**DFS（深度優先）**，以及 DAG 的**拓撲排序（Topological Sorting）**
4. **生成樹與最短路徑（13.8）**：**最小生成樹（MST）** 的 Prim 與 Kruskal 演算法、**Dijkstra** 單源最短路徑、**Warshall** 路徑矩陣與 **Modified Warshall** 全點對最短路徑
5. **實務應用（13.9）**：網路、控制流程圖、狀態轉換圖與 **Activity Network Diagram（AND / PERT）**

---

## 重點 1：圖的定義與無向圖核心術語（13.1–13.2）

**圖（Graph）** 定義為有序對 $G = (V, E)$，其中 $V(G)$ 是**頂點（vertex / node）** 集合，$E(G)$ 是連接頂點的**邊（edge）** 集合。無向圖的邊沒有方向，$(A, B)$ 可雙向通行；有向圖的邊是有序對，只能由起點（initial node）走向終點（terminal node）。

> **原文引用（p.383）**
> "A graph is an abstract data structure that is used to implement the mathematical concept of graphs. It is basically a collection of vertices (also called nodes) and edges that connect these vertices. A graph is often viewed as a generalization of the tree structure, where instead of having a purely parent-to-child relationship between tree nodes, any kind of complex relationship can exist."

書中 13.2 節（p.384–385）定義了一組必備無向圖術語：

| 術語（英文） | 核心定義 |
|---|---|
| 相鄰點（Adjacent / Neighbours） | 邊 $e = (u, v)$ 的兩個端點 $u$ 與 $v$ |
| 度數（Degree, $\text{deg}(u)$） | 與 $u$ 相連的邊總數；$\text{deg}(u) = 0$ 為**孤立點（isolated node）**；每點度數皆為 $k$ 稱 **$k$-regular graph** |
| 路徑／封閉／簡單／環（Path / Closed / Simple / Cycle） | 長度 $n$ 的路徑含 $n+1$ 個頂點；$v_0 = v_n$ 為 **closed path**；除首尾外節點皆相異為 **simple path**；首尾相同的路徑構成 **cycle**（**simple cycle** 不重複邊與內部點） |
| 連通圖與樹（Connected Graph & Tree） | 任兩點皆有路徑相連為連通圖；**無環的連通圖就是樹（Tree）** |
| 完全圖與團（Complete Graph & Clique） | 任兩點皆直接相連的圖，含 $n(n-1)/2$ 條邊；**Clique** 為點子集 $C \subseteq V$，其中任兩點皆有邊相連 |
| 加權圖與多重圖（Weighted / Multi-graph） | 邊附正權重 $w(e)$ 表成本即 **weighted graph**；含平行邊（multiple edges）或自環（loop, $(u, u)$）者稱 **multi-graph** |
| 圖的大小（Size of a graph） | 圖中**邊的總數** $|E|$（注意：不是頂點數） |

**要記住的觀點**：樹只是「連通且無環」的特殊圖；在 Thareja 的定義裡，**圖的 size 指的是邊數 $|E|$**。

---

## 重點 2：有向圖術語與連通性分級（13.3.1）

**有向圖（Directed Graph / Digraph）** 中，邊 $(u, v)$ 代表從**前驅（predecessor）** $u$ 指向**後繼（successor）** $v$。度數拆成兩個方向（p.385）：
- **出度（Out-degree, $\text{outdeg}(u)$）**：從 $u$ 出發的邊數
- **入度（In-degree, $\text{indeg}(u)$）**：指向 $u$ 的邊數；總度數 $\text{deg}(u) = \text{indeg}(u) + \text{outdeg}(u)$
- **源點（Source）**：$\text{outdeg}(u) > 0$ 且 $\text{indeg}(u) = 0$；**匯點（Sink）**：$\text{indeg}(u) > 0$ 且 $\text{outdeg}(u) = 0$
- 另定義 **pendant / leaf vertex**（度數為 1）、**cut vertex**（刪去會令圖不連通）與 **simple directed graph**（無平行邊，但每個節點最多可有一個自環）

有向圖的**可達性（Reachability）** 與三級連通性由強到弱排列（p.385–386）：
1. **強連通（Strongly connected）**：任兩點 $u, v$ 之間雙向皆有有向路徑
2. **單向連通（Unilaterally connected）**：任兩點 $u, v$ 之間至少存在 $u \to v$ 或 $v \to u$ 其中一條路徑（原書寫法強調單向而非雙向）
3. **弱連通（Weakly connected）**：**忽略邊的方向**後為連通圖（每個節點至少有一條入邊或出邊）

> **原文引用（p.385）**
> "A digraph is said to be strongly connected if and only if there exists a path between every pair of nodes in G. That is, if there is a path from node u to v, then there must be a path from node v to u."

（勘誤備註：原書 Fig. 13.5(b) 圖說 p.386 印作 "strongly connected directed acyclic graph"，但有向圖若強連通且頂點數 $\ge 2$ 必含環，應為強連通有向圖之誤植。）

**要記住的觀點**：有向圖的連通分三層——強連通（雙向可達）$\subset$ 單向連通（單向可達）$\subset$ 弱連通（無視箭頭連通）。

---

## 重點 3：傳遞閉包（Transitive Closure）與連通判定（13.3.2）

單看邊集只能知道「一步相鄰」關係；若要頻繁回答「**從 $u$ 能否經一或多步到達 $v$**」（可達性查詢），可預先建出**傳遞閉包（Transitive Closure）** $G^* = (V, E^*)$，以矩陣 $T$ 儲存，建完後任意兩點可達性只需 **$O(1)$** 查表（p.386）。

> **原文引用（p.386）**
> "For a directed graph G = (V,E), where V is the set of vertices and E is the set of edges, the transitive closure of G is a graph G* = (V,E*). In G*, for every vertex pair v, w in V there is an edge (v, w) in E* if and only if there is a valid path from v to w in G."

**核心遞推式（Fig. 13.7，p.387）**：定義 $T_{ij}^k = 1$ 表示「存在一條從 $i$ 到 $j$、且所有中間頂點僅取自 $\{1, 2, \dots, k\}$ 的路徑」。
- 初始（$k = 0$）：$T_{ij}^0 = 1$ 若 $(i, j) \in E$，否則 $0$
- 轉移（$k \ge 1$）：$T_{ij}^k = T_{ij}^{k-1} \lor (T_{ik}^{k-1} \land T_{kj}^{k-1})$

演算法 `Transitive_Closure(A, t, n)`（Fig. 13.8，p.387）以三重迴圈（最外層依序放開中繼點 $k = 1 \dots n$）更新布林矩陣 $t$（與後文 13.8.5 Warshall 演算法同源）。書中指出三大應用：分散式／平行系統的狀態轉換可達分析、編譯器語法分析自動機建構、以及資料庫遞迴查詢求值。

（勘誤備註：原書 p.386 正文誤植為 "Like the adjacency list ... stored as a matrix T"，語意上應為 adjacency matrix；Fig. 13.8 Step 4 的 `SET t[i][j] = 0` 原書漏印 `0`。）

**要記住的觀點**：傳遞閉包逐一開放中繼頂點 $k$，把「多跳可達」壓成一張 $O(1)$ 查詢的布林矩陣。

---

## 重點 4：雙連通分量、關節點與橋（13.4）

在網路容錯分析中，最怕「單點故障」把整張圖切斷。13.4 節（p.387–388）給出節點與邊兩個層面的關鍵定義：

- **關節點（Articulation point）**：移除頂點 $v$ 及其相連邊後，圖分裂成**至少兩個連通分量**，則 $v$ 是關節點
- **雙連通圖（Bi-connected graph）**：
  - 無向圖：連通且**沒有任何關節點**（刪任一頂點仍連通）
  - 有向圖：任意兩點 $v, w$ 間存在**兩條內部頂點互不相交**的有向路徑
- **橋（Bridge）**：移除該邊會使圖不連通的邊；等價地說，**不位於任何環（cycle）上的邊就是橋**

> **原文引用（p.387）**
> "A vertex v of G is called an articulation point, if removing v along with the edges incident on v, results in a graph that has at least two connected components. A bi-connected graph (shown in Fig. 13.10) is defined as a connected graph that has no articulation vertices."

> **原文引用（p.388）**
> "An edge in a graph is called a bridge if removing that edge results in a disconnected graph. Also, an edge in a graph that does not lie on a cycle is a bridge. This means that a bridge has at least one articulation point at its end, although it is not necessary that the articulation point is linked to a bridge."

注意最後一句的邏輯方向：在含 $\ge 3$ 個頂點的連通圖裡，橋的端點至少會有一個關節點（例如樹的所有邊都是橋），但**關節點不一定連著橋**——兩個三角形共用一個頂點 $C$（Fig. 13.12 左上），$C$ 是關節點，但每條邊都在環上，因此圖中**沒有橋**。

**要記住的觀點**：關節點是單點故障、橋是不在任何環上的關鍵邊；雙連通圖的本質就是「無單點故障」。

---

## 重點 5：圖的記憶體表示法——矩陣、串列與多重串列（13.5）

書中介紹三種把圖存進記憶體的方法（p.388–393），各有適用場景：

![圖的三種記憶體表示法比較](images/ch13-graph-representations.png)

1. **鄰接矩陣（Adjacency Matrix，13.5.1）**：$n \times n$ 的 0/1 位元矩陣（加權圖改存權重），空間固定 $O(n^2)$。無自環簡單圖主對角線皆為 0；無向圖矩陣對稱；新增頂點須重配置大小。
   - **矩陣冪次與路徑矩陣（p.389–390）**：$A^k$ 的 $(i, j)$ 項等於從 $v_i$ 到 $v_j$ **長度恰為 $k$ 的路徑條數**。令 $B_r = A^1 + A^2 + \dots + A^r$，將非零項轉 1、零項維持 0，即得**路徑矩陣（Path Matrix）** $P$（表示是否存在簡單路徑）。
2. **鄰接串列（Adjacency List，13.5.2）**：頂點陣列 `Adj[i]` 各指向一條鄰居鏈結串列（加權圖在節點多存 `int weight`）。**有向圖串列總長 $= |E|$，無向圖 $= 2|E|$**；新增節點容易，適合稀疏圖。
3. **鄰接多重串列（Adjacency Multi-list，13.5.3）**：**邊導向（edge-based）** 結構，解決無向圖每條邊在鄰接串列存兩份的問題。由「頂點目錄」與「共用邊節點」組成，每條邊 $(v_i, v_j)$ 只存一個五欄節點：`M`（1 bit 標記邊是否已檢查）、`vi`、`vj`、`Link i`（下一條連到 $v_i$ 的邊）、`Link j`（下一條連到 $v_j$ 的邊）。

> **原文引用（p.390）**
> "It is often used for storing graphs that have a small-to-moderate number of edges. That is, an adjacency list is preferred for representing sparse graphs in the computer’s memory; otherwise, an adjacency matrix is a good choice."

> **原文引用（p.391）**
> "Adjacency multi-list is an edge-based rather than a vertex-based representation of graphs. A multi-list representation basically consists of two parts—a directory of nodes’ information and a set of linked lists storing information about edges."

**要記住的觀點**：稠密圖用鄰接矩陣（$O(n^2)$ 換 $O(1)$ 查邊），稀疏圖用鄰接串列；若想讓無向圖的每條邊只存一份並方便標記，則用邊導向的鄰接多重串列。

---

## 重點 6：圖的走訪引擎——BFS 與 DFS 的三態模型（13.6）

圖可能有環，走訪時必須防止重複處理。Thareja 用同一張 **3 態 `STATUS` 表（Table 13.1，p.394）** 統一描述 BFS 與 DFS：

| `STATUS` | State（狀態） | Description（意義） |
|---|---|---|
| `1` | **Ready**（就緒） | 節點的初始未訪狀態 |
| `2` | **Waiting**（等待） | 已放入佇列或堆疊，等待處理 |
| `3` | **Processed**（完成） | 節點已完全處理完畢 |

兩套演算法結構完全對稱（Fig. 13.20 p.394 & Fig. 13.22 p.397），差別就在**輔助結構是 Queue 還是 Stack**：

```text
// 統一骨架：BFS 用 QUEUE（Enqueue/Dequeue），DFS 用 STACK（Push/Pop）
SET STATUS[v] = 1 for all v in G
Put start node A into QUEUE/STACK; STATUS[A] = 2
while QUEUE/STACK is not empty:
    Remove node N from QUEUE/STACK
    Process N; STATUS[N] = 3
    for each neighbour M of N with STATUS[M] == 1:
        Put M into QUEUE/STACK; STATUS[M] = 2
```

- **BFS（13.6.1，p.394–397）**：逐層展開。配合 `ORIG` 陣列記錄每個節點的來源父點（Example 13.1），遇目標即可回溯出**最少轉乘（最少邊數）路徑**。空間與時間以分支度 $b$、深度 $d$ 表達為 $O(b^d)$，以圖規模表達皆為 $O(|V| + |E|)$。具完備性（但無限圖無解會發散），在**等權重圖上保證最佳解**。
- **DFS（13.6.2，p.397–400）**：沿單一路徑深入直到死路再**回溯（backtrack）**。通往新頂點的邊稱 **discovery edges**，指向已訪頂點的邊稱 **back edges**。空間複雜度低於 BFS，時間為 $O(|V| + |E|)$，可找路徑、測連通與建生成樹。

> **原文引用（p.396）**
> "Breadth-first search is optimal for a graph that has edges of equal length, since it always returns the result with the fewest edges between the start node and the goal node. But generally, in real-world applications, we have weighted graphs that have costs associated with each edge, so the goal next to the start does not have to be the cheapest goal available."

> **原文引用（p.397）**
> "The depth-first search algorithm (Fig. 13.22) progresses by expanding the starting node of G and then going deeper and deeper until the goal node is found, or until a node that has no children is encountered. When a dead-end is reached, the algorithm backtracks, returning to the most recent node that has not been completely explored."

（勘誤備註：原書 p.396 在 BFS Applications 列出 "weighted graph" 最短路徑，與同頁上段 Optimality 說明矛盾；p.397 稱 DFS 類似二元樹中序走訪，實則較接近前序走訪。）

**要記住的觀點**：BFS 用佇列換取「無權圖最短跳數」，代價是較大空間；DFS 用堆疊深入回溯、省空間，但不保證先找到最短路徑。

---

## 重點 7：拓撲排序（Topological Sorting）與入度佇列法（13.7）

對一個**有向無環圖（Directed Acyclic Graph, DAG）**，**拓撲排序**是所有頂點的線性排列，使得每一條有向邊 $(u, v)$ 中，$u$ 都排在 $v$ 之前。常用於排程與工作相依（先修條件）。**只要圖中有環，就不存在任何拓撲排序**；每個 DAG 至少有一個拓撲序，且邊越多、合法排列越少。

> **原文引用（p.400）**
> "Topological sort of a directed acyclic graph (DAG) G is defined as a linear ordering of its nodes in which each node comes before all nodes to which it has outbound edges. Every DAG has one or more number of topological sorts."

> **原文引用（p.400）**
> "One main property of a DAG is that more the number of edges in a DAG, fewer the number of topological orders it has. This is because each edge (u, v) forces node u to occur before v, which restricts the number of valid permutations of the nodes."

本書採用**入度＋佇列法（Kahn 演算法，Fig. 13.25，p.401）**：反覆挑出「沒有任何前驅（入度為 0）」的節點輸出，並刪掉它的出邊，使後續節點入度歸零而入佇列：

```text
1. 計算每個頂點的入度 INDEG(N)
2. 將所有 INDEG(N) == 0 的頂點放入 QUEUE
3. while QUEUE is not empty:
       Dequeue 隊首頂點 N（加入拓撲序）
       for each neighbour M of N:
           INDEG(M) = INDEG(M) - 1
           if INDEG(M) == 0: Enqueue M
```

使用鄰接串列計算與更新時，每個頂點與每條邊各處理一次，時間複雜度為線性 **$O(|V| + |E|)$**（p.401）。（注意：書中 Programming Example 4 用鄰接矩陣實作，因此掃描鄰居會退化，且列印迴圈 `for(node=0;i<j;node++)` 有一處筆誤應為 `node<j`。）

**要記住的觀點**：拓撲排序就是不斷「挑入度為 0 的無相依節點並拆邊」，僅適用於 DAG，時間複雜度 $O(|V| + |E|)$。

---

## 重點 8：最小生成樹（MST）的定義與關鍵性質（13.8.1）

對連通無向圖 $G$，**生成樹（Spanning Tree）** 是包含所有 $n$ 個頂點、恰好 $n-1$ 條邊且無環的子圖。當邊具權重（如鋪設電纜成本）時，總權重最小的生成樹就是**最小生成樹（Minimum Spanning Tree, MST）**（p.405–406）。

> **原文引用（p.406）**
> "A minimum spanning tree (MST) is defined as a spanning tree with weight less than or equal to the weight of every other spanning tree. In other words, a minimum spanning tree is a spanning tree that has weights associated with its edges, and the total weight of the tree (the sum of the weights of its edges) is at a minimum."

書中歸納 MST 六大核心性質（p.406）：
1. **可能不唯一（Possible multiplicity）**：可能存在多棵同總權重的 MST；無權圖（或等權圖）的任意生成樹皆為 MST
2. **權重相異則唯一（Uniqueness）**：若每條邊權重皆不同，MST **唯一**
3. **最小成本子圖（Minimum-cost subgraph）**：邊權皆非負時，MST 就是連通所有頂點的最小總成本子圖
4. **環性質（Cycle property）**：若環 $C$ 中某條邊的權重嚴格大於 $C$ 中其餘邊，該邊**不可能**屬於任何 MST（白話直覺：留著它不如換掉它再連通，總權重必更小）
5. **實用性（Usefulness）**：能快速產出代表原圖骨幹的稀疏子圖
6. **簡潔性（Simplicity）**：$n$ 個頂點的 MST 固定由 $n - 1$ 條邊構成

應用涵蓋電信／道路／鐵路佈線、航線網路設計與路由演算法（p.407）。

**要記住的觀點**：MST 要的是「**用最便宜的 $n-1$ 條邊把全部頂點連起來**」，關鍵判斷依據是環性質——環裡最重的那條邊絕不入選。

---

## 重點 9：Prim 與 Kruskal 演算法——兩種貪婪建樹策略（13.8.2–13.8.3）

本書以兩種經典**貪婪演算法（greedy algorithm）** 求 MST，兩者時間複雜度皆寫為 **$O(E \log V)$**，但建樹視角完全不同：

- **Prim's Algorithm（頂點擴張法，13.8.2，p.407–409）**：維護三個頂點集合——**Tree vertices**（已在樹內）、**Fringe vertices**（尚未入樹但與樹相鄰）、**Unseen vertices**（其餘）。任選起點入樹後，每回合在所有連接 Tree 與 Fringe 的邊裡挑**權重最小的一條邊**，把該邊與 Fringe 頂點納入樹，直到沒有 Fringe 頂點。
- **Kruskal's Algorithm（邊導向森林合併法，13.8.3，p.409–411）**：一開始每個頂點各自是一棵單節點樹（構成森林 $F$），並把所有邊放進按權重排序的優先佇列 $Q$。每回合從 $Q$ 取出最輕邊：若兩端屬於**兩棵不同的樹**就加入 MST 並合併兩棵樹；若已在同棵樹（會成環）則丟棄。

> **原文引用（p.409）**
> "Kruskal’s algorithm is used to find the minimum spanning tree for a connected weighted graph. The algorithm aims to find a subset of the edges that forms a tree that includes every vertex. The total weight of all the edges in the tree is minimized. However, if the graph is not connected, then it finds a minimum spanning forest."

![貪婪圖演算法對照：Prim vs. Kruskal vs. Dijkstra](images/ch13-mst-vs-dijkstra.png)

（勘誤備註：Programming Example 5（p.411–412）實作的是鄰接矩陣版 Prim，但 `cost += d[u]` 誤置在尋找最小值的內層 `for` 迴圈中，應改回被註解掉的迴圈外累加 `cost = cost + d[u]`，否則會重複加總。）

**要記住的觀點**：Prim 從單一節點像滾雪球般吞併最輕跨邊；Kruskal 全域按邊權由小到大合併森林，即使原圖不連通也能自動求得最小生成森林。

---

## 重點 10：Dijkstra 單源最短路徑與 MST 的關鍵差別（13.8.4）

**Dijkstra's Algorithm**（Edsger Dijkstra, 1959，廣泛用於 IS-IS 與 OSPF 路由協定）給定單一起點，計算它到圖中所有其他頂點的**最短路徑（最低累計成本）**（p.413–414）。

演算法維護已完成集合 $N$（**permanent label**，距離已定案）與未完成頂點（**temporary label**，暫估距離）：
1. 起點標記為 `0` 並放入 $N$
2. 對剛加入 $N$ 的節點之每個未定案鄰居，執行鬆弛更新：
   - 若尚未標記：`label = label(新加入點) + edge_weight`
   - 若已有標記：`label = min(label(新加入點) + edge_weight, old_label)`
3. 從不在 $N$ 中的頂點挑出**標籤最小者**加入 $N$，重複直到到達目標或無已標記頂點可選

若結束時目標頂點沒有標籤，代表起點到目標**不可達**（如 Example 13.10 中的節點 `E`）。書中分析其執行時間為 $O(|V|^2 + |E|) = O(|V|^2)$（以未用堆積優化的陣列掃描版本計算）。

書中特別拉出一節比較 **Dijkstra 與 Prim（MST）**——兩者都從一點向外擴張，但目標本質不同：

> **原文引用（p.414）**
> "Dijkstra’s algorithm is very similar to Prim’s algorithm. Both the algorithms begin at a specific node and extend outward within the graph, until all other nodes in the graph have been reached. The point where these algorithms differ is that while Prim’s algorithm stores a minimum cost edge, Dijkstra’s algorithm stores the total cost from a source node to the current node."

**要記住的觀點**：Prim 最小化的是「單條跨樹邊權重」，求全圖最省總連線；Dijkstra 最小化的是「從起點累加的總成本」，求單源到各點的最短路徑。

---

## 重點 11：Warshall 與 Modified Warshall 全點對最短路徑（13.8.5–13.8.6）

13.5.1 用矩陣冪次 $A + A^2 + \dots + A^n$ 求路徑矩陣過於緩慢。**Warshall's Algorithm（13.8.5，p.414–417）** 用動態規劃定義一連串布林矩陣 $P^0, P^1, \dots, P^n$：$P^k[i][j] = 1$ 代表「存在從 $v_i$ 到 $v_j$ 且中間只經過 $\{v_1, \dots, v_k\}$ 的路徑」，只需一組三重迴圈：
$$P^k[i][j] = P^{k-1}[i][j] \lor \bigl(P^{k-1}[i][k] \land P^{k-1}[k][j]\bigr)$$

把邏輯運算 `OR / AND` 換成算術運算 `min / +`，就得到 **Modified Warshall's Algorithm（即 Floyd–Warshall，13.8.6，p.417–419）**，一次算出**所有頂點對之間的最短路徑距離**：

> **原文引用（p.417）**
> "Warshall’s algorithm can be modified to obtain a matrix that gives the shortest paths between the nodes in a graph G. As an input to the algorithm, we take the adjacency matrix A of G and replace all the values of A which are zero by infinity (∞)."

核心骨架（整理自 Fig. 13.40，p.417，以 `9999` 代表 $\infty$）：

```text
// 初始化 Q[i][j] = (A[i][j] == 0) ? INFINITY : A[i][j]
for k = 0 to n - 1:
    for i = 0 to n - 1:
        for j = 0 to n - 1:
            if Q[i][k] + Q[k][j] < Q[i][j]:
                Q[i][j] = Q[i][k] + Q[k][j]
```

（勘誤備註：原書 p.417 遞推式把 $Q^{k-1}$ 誤印成 $M^{k-1}$，與前句定義之 $Q_0, Q_1, \dots, Q_m$ 及 Fig. 13.40 不一致；此外原書將所有 `0`（含主對角線）皆代換為 $\infty$，故結果矩陣對角線 $Q[i][i]$ 代表「從 $i$ 出發回到 $i$ 的最短非空迴路長度」，而非一般常見的 `0`。）

**要記住的觀點**：Warshall 把 `OR/AND` 換成 `min/+` 就是 Modified Warshall（Floyd–Warshall），靠「逐一開放中繼點 $k$」的三重迴圈一次解出全點對最短路徑。

---

## 重點 12：圖的實務應用與活動網路圖（13.9）

13.9 節（p.419–420）盤點了圖在工程與電腦科學中的常見建模方式：
- **電路與交通網路**：接點／車站為頂點，導線／路線為邊
- **地圖與程式分析**：區域相鄰關係、模組呼叫圖（call graph）、流程圖與控制流程圖（control-flow graph）、狀態轉換圖（state transition diagram）
- **活動網路圖（Activity Network Diagram, AND）**：又稱箭頭圖（Arrow Diagram）或 **PERT（Program Evaluation Review Technique）**，用節點表活動、箭頭表相依，呈現四項專案排程資訊：總工期、活動先後順序、可平行執行的活動、以及必須定期監控的關鍵活動（critical activities）。

> **原文引用（p.420）**
> "An Activity Network Diagram (AND) also known as an Arrow Diagram or a PERT (Program Evaluation Review Technique) is used to identify time sequences of events which are pivotal to objectives. It is also helpful when a project has multiple activities which need simultaneous management."

**要記住的觀點**：只要問題可抽象為「實體＋兩兩關係（或先後相依）」，就能轉成圖並套用本章的連通、排程、生成樹或最短路徑工具。

---

## 本章總結（原書收尾）

原書 *Points to Remember*（p.420–421）濃縮本章記憶點：
1. **基本術語與性質**：圖由頂點與邊構成；度數為 0 為孤立點；無自環與平行邊外還有 loop 與 size（邊數）；有向圖區分入度、出度與 sink；無關節點的連通圖為雙連通圖。
2. **表示法與可達性**：鄰接矩陣是 $O(n^2)$ 位元矩陣；傳遞閉包用於回答可達性問題。
3. **核心演算法**：BFS 逐層展開、DFS 深入回溯；拓撲排序對 DAG 做線性排程；生成樹連通全圖、Kruskal 以貪婪局部最優求 MST、Dijkstra 求最佳路徑長度。

> **原文引用（p.421）**
> "Kruskal’s algorithm is an example of a greedy algorithm, as it makes the locally optimal choice at each stage with the hope of finding the global optimum."

---

## 精選習題／思考題

- **Review Question 3**（p.421）：圖在記憶體中有哪些表示方式？你會偏好哪一種？為什麼？
- **Review Question 4**（p.421）：對給定圖依序求出鄰接矩陣、路徑矩陣、判斷是否雙連通與完全圖，並用 Warshall 演算法求最短路徑矩陣。
- **Review Question 10 & 11**（p.421）：比較 DFS 與 BFS 的差異，並說明 DAG 拓撲排序的運作方式。
- **Review Question 17 & 18**（p.422）：說明 Dijkstra 與 MST 演算法的差異，並在同張加權圖上分別操作 Prim、Kruskal 與 Dijkstra（留意題幹把 Dijkstra 與 MST 並列比較，正好檢驗兩者輸出樹的不同）。
- **Review Question 20**（p.422）：對給定有向圖手算 Floyd–Warshall（Modified Warshall）全點對最短路徑矩陣。

---

## 我的整理：本章帶走的 5 句話

1. **選儲存結構先看稀疏度與操作**：稠密圖與矩陣代數選鄰接矩陣（$O(n^2)$），稀疏圖選鄰接串列（$O(|V|+|E|)$），無向圖要單份存邊並做邊標記就用鄰接多重串列。
2. **BFS 與 DFS 只差一個容器**：同一套 3 態 `STATUS`（Ready / Waiting / Processed）框架，換 Queue 得無權圖最少跳數，換 Stack 得低空間深入回溯。
3. **拓撲排序只活在 DAG 裡**：Kahn 演算法反覆取出入度為 0 的頂點並拆邊，以 $O(|V|+|E|)$ 解出合法排程；有環則無解。
4. **Prim、Kruskal、Dijkstra 三者要分清「貪婪對象」**：Prim 挑最輕跨樹單邊、Kruskal 挑最輕跨樹合併邊（兩者皆求 MST），Dijkstra 挑「起點累計總成本」最小者求單源最短路徑。
5. **Warshall 與 Floyd–Warshall 共享同一枚動態規劃核心**：最外層迴圈逐一開放中繼點 $k$，運算從 `OR/AND` 換成 `min/+`，就從「可達性矩陣」升級為「全點對最短距離矩陣」。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.6 Linked Lists` + `Ch.7 Stacks` + `Ch.8 Queues` + `Ch.9 Trees` + `Ch.12 Heaps（優先佇列）` → **本章 `Ch.13 Graphs`** → `Ch.14 Searching and Sorting` / 各類進階圖論演算法
- **另一本書對應**：
  - [CLRS 第 20 章 Elementary Graph Algorithms](../clrs/ch20-elementary-graph-algorithms.md)（BFS/DFS、時間戳記與邊分類、DFS 版拓撲排序、強連通分量 SCC）
  - [CLRS 第 21 章 Minimum Spanning Trees](../clrs/ch21-minimum-spanning-trees.md)（Cut Property 與安全邊通用定理、Disjoint-Set 實作 Kruskal、Binary/Fibonacci Heap 實作 Prim）
  - [CLRS 第 22 章 Single-Source Shortest Paths](../clrs/ch22-single-source-shortest-paths.md)（三角不等式與鬆弛性質、負權邊 Bellman–Ford、DAG 最短路、Heap 優化版 Dijkstra）
  - [CLRS 第 23 章 All-Pairs Shortest Paths](../clrs/ch23-all-pairs-shortest-paths.md)（矩陣乘法視角、Floyd–Warshall 完整證明與前驅矩陣、Johnson 演算法）
  - **關鍵差異**：Thareja 一章涵蓋圖論全貌並納入少見的 **Adjacency Multi-list** 與 **Kahn 入度佇列拓撲排序**，但未提負權邊（Bellman–Ford）、未用 Union-Find 細節展開 Kruskal、且未給嚴格正確性證明；CLRS 拆成四章，以迴圈不變量、割性質與鬆弛引理給出完整理論證明與進階複雜度優化。
- **本專案實作對應**：
  - [20-bfs-dfs/README.md](../../20-bfs-dfs/README.md)（BFS / DFS 走訪實作）
  - [21-topological-sort/README.md](../../21-topological-sort/README.md)（拓撲排序實作）
  - [23-mst/README.md](../../23-mst/README.md)（Prim 與 Kruskal 最小生成樹實作）
  - [24-dijkstra/README.md](../../24-dijkstra/README.md)（Dijkstra 單源最短路徑實作）
  - [26-floyd-warshall/README.md](../../26-floyd-warshall/README.md)（Floyd–Warshall 全點對最短路徑實作）
