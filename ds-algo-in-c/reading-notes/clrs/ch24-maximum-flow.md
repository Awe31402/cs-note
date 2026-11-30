# 第 24 章：Maximum Flow（最大流）

> 對應原書 PDF p.869–910｜**完整版**

## 這章在幹嘛

前面幾章把有向圖當成「道路地圖」來算最短路徑；這一章換個視角，把有向圖當成輸送液體、零件、電流或資訊的**流網路（flow network）**，求從**源點（source）$s$** 到**匯點（sink）$t$** 在不超載任何管道、且所有中間節點「流進＝流出」的前提下，所能達到的最大穩態輸送速率。

整章由模型、核心理論到應用分為三步：

1. **流網路與正規化建模（24.1）**：定義容量限制、流量守恆與流值 $|f|$，並用拆邊與超源超匯技巧消滅反平行邊與多源多匯。
2. **Ford-Fulkerson 方法與最大流最小割（24.2）**：提出**剩餘網路（residual network）**、**增廣路徑（augmenting path）**與**割（cut）**三大核心工具，證明**最大流最小割定理**，再透過 BFS 選最短增廣路徑（**Edmonds-Karp 演算法**）將時間壓進多項式 $O(VE^2)$。
3. **二分圖最大匹配歸約（24.3）**：靠**整數性定理（Integrality theorem）**把看似無關的無向二分圖匹配轉成單位容量最大流，在 $O(VE)$ 時間內求解。

> *勘誤備註*：原書 PDF p.870 導言仍寫著 *"This chapter presents two general methods for solving the maximum-flow problem."*，實為沿襲第 3 版（原含 push-relabel 兩節）之殘留文字；第 4 版正文僅展開 Ford-Fulkerson 方法，push-relabel 已移至章末 Chapter Notes 簡介。

---

## 重點 1：流網路（Flow Network）與流（Flow）的嚴格定義

**流網路** $G = (V, E)$ 是一個有向圖，每條邊 $(u, v) \in E$ 有非負**容量（capacity）** $c(u, v) \ge 0$（若 $(u, v) \notin E$ 則令 $c(u, v) = 0$）。CLRS 加上三條結構約定以簡化推導（PDF p.870）：
- **禁止自環（self-loops）**與**禁止反平行邊（antiparallel edges）**：若 $(u, v) \in E$，則 $(v, u) \notin E$。
- 有兩個特化頂點：源點 $s$ 與匯點 $t$。
- **可達假設**：每個頂點 $v \in V$ 都落在某條路徑 $s \leadsto v \leadsto t$ 上，因此除 $s$ 外每點至少有一條入邊，保證 $|E| \ge |V| - 1$。

**流（flow）**是一個函數 $f : V \times V \to \mathbb{R}$，必須滿足兩條公理（PDF p.871）：
1. **容量限制（Capacity constraint）**：對所有 $u, v \in V$，$0 \le f(u, v) \le c(u, v)$（非邊上強制為 $0$）。
2. **流量守恆（Flow conservation）**：對所有中間頂點 $u \in V - \{s, t\}$，總流入等於總流出：
   $$\sum_{v \in V} f(v, u) = \sum_{v \in V} f(u, v)$$
   書中以 Lucky Puck 貨運公司（溫哥華工廠 $s$ 經由中間城市運往溫尼伯倉庫 $t$）比喻：穩態下貨箱不能堆積在中間城市，這在電路中等價於**克希荷夫電流定律（Kirchhoff's current law）**。

> **原文引用（PDF p.869）**
> "In other words, the rate at which material enters a vertex must equal the rate at which it leaves the vertex. We call this property 'flow conservation,' and it is equivalent to Kirchhoff's current law when the material is electrical current."

流的**值（value）** $|f|$ 定義為「流出源點減去流入源點」的淨流量（PDF p.871–872）：

$$|f| = \sum_{v \in V} f(s, v) - \sum_{v \in V} f(v, s)$$

> **原文引用（PDF p.872）**
> "(Here, the |·| notation denotes flow value, not absolute value or cardinality.) Typically, a flow network does not have any edges into the source, and the flow into the source, given by the summation Σv∈V f(v, s), is 0. We include it, however, because when we introduce residual networks later in this chapter, the flow into the source can be positive."

**要記住的觀點**：流的本質只關心穩態下「每條邊不超載、中間點不囤貨」；定義 $|f|$ 時保留減去流入 $s$ 的項，是為了後面在剩餘網路中推導代數恆等式時完全無縫銜接。

---

## 重點 2：兩大正規化建模技巧——拆反平行邊與超源超匯

真實問題常違反 CLRS 對流網路的兩條簡化假設（雙向運輸、多座工廠與多座倉庫），但這兩者都能在線性擴增下無損歸約成標準單源單匯流網路：

1. **消除反平行邊（Antiparallel edges）**（PDF p.873–874，Fig. 24.2）：
   - 若網路同時存在 $(v_1, v_2)$ 與 $(v_2, v_1)$，任選其中一條（例如 $(v_1, v_2)$）插入一個新頂點 $v'$，將它拆成兩條串接邊 $(v_1, v')$ 與 $(v', v_2)$，容量皆設為原本的 $c(v_1, v_2)$。
   - 因 $v'$ 只有一條入邊與一條出邊，流量守恆保證兩段流量相等，最大流值完全不變。
2. **多源多匯歸約（Multiple sources and sinks）**（PDF p.874–875，Fig. 24.3）：
   - 面對多個源點 $\{s_1, \dots, s_m\}$ 與多個匯點 $\{t_1, \dots, t_n\}$，新增一個**超源點（supersource）$s$** 與**超匯點（supersink）$t$**。
   - 加入有向邊 $(s, s_i)$ 與 $(t_j, t)$，容量全設為 $\infty$，原本的 $s_i, t_j$ 退回普通中間頂點。

> **原文引用（PDF p.873）**
> "To transform the network, choose one of the two antiparallel edges, in this case (v1, v2), and split it by adding a new vertex v′ and replacing edge (v1, v2) with the pair of edges (v1, v′) and (v′, v2). Also set the capacity of both new edges to the capacity of the original edge."

> **原文引用（PDF p.874）**
> "Add a supersource s and add a directed edge (s, si) with capacity c(s, si) = ∞ for each i = 1, 2, …, m. Similarly, create a new supersink t and add a directed edge (ti, t) with capacity c(ti, t) = ∞ for each i = 1, 2, …, n."

**要記住的觀點**：演算法理論只需要處理「無反平行邊、單源單匯」的乾淨模型；實務建模遇到雙向管線、多起終點（甚至 Exercise 24.1-7 的頂點容量）都靠拆點拆邊與超源超匯轉化即可。

---

## 重點 3：Ford-Fulkerson 方法骨架與「為何允許減少單邊流量」

CLRS 刻意稱它為 Ford-Fulkerson **方法（method）** 而非單一演算法，因為「怎麼挑選增廣路徑」留白給不同實作，而不同挑法會導致截然不同的時間複雜度：

> **原文引用（PDF p.876）**
> "We call it a 'method' rather than an 'algorithm' because it encompasses several implementations with differing running times. The Ford-Fulkerson method depends on three important ideas that transcend the method and are relevant to many flow algorithms and problems: residual networks, augmenting paths, and cuts."

抽象骨架只有四行（PDF p.877）：

```text
FORD-FULKERSON-METHOD(G, s, t)
1  initialize flow f to 0
2  while there exists an augmenting path p in the residual network G_f
3      augment flow f along p
4  return f
```

直覺上最反直覺的一步，是「總流量 $|f|$ 每次都嚴格變大，但過程中某些單獨的邊卻可能**減少流量**」：

> **原文引用（PDF p.877）**
> "Although each iteration of the Ford-Fulkerson method increases the value of the flow, we'll see that the flow on any particular edge of G may increase or decrease. Although it might seem counterintuitive to decrease the flow on an edge, doing so may enable flow to increase on other edges, allowing more flow to travel from the source to the sink."

**要記住的觀點**：單純貪心「只能加不能退」會被早期走錯的路卡死；Ford-Fulkerson 的核心靈魂就是靠剩餘網路的反向邊提供「反悔改道」機制。

---

## 重點 4：剩餘網路（Residual Network）、反向邊與流量抵消（Cancellation）

給定流網路 $G=(V, E)$ 與目前流 $f$，**剩餘網路** $G_f = (V, E_f)$ 記錄「還能怎麼調整每條邊的流量」。對任一有序頂點對 $(u, v)$，**剩餘容量（residual capacity）** $c_f(u, v)$ 定義為式 (24.2)（PDF p.878）：

$$c_f(u, v) = \begin{cases} c(u, v) - f(u, v) & \text{if } (u, v) \in E, \\ f(v, u) & \text{if } (v, u) \in E, \\ 0 & \text{otherwise.} \end{cases}$$

正因為原圖 $G$ 不含反平行邊，三個條件必定互斥。剩餘邊集合只保留還有調整空間的邊：$E_f = \{(u, v) \in V \times V : c_f(u, v) > 0\}$，因此 $|E_f| \le 2|E|$。特別注意：**$G_f$ 本身可能含有反平行邊**（只要某條原邊 $(u, v)$ 既沒滿又有正流，正向剩餘 $c - f > 0$ 與反向剩餘 $f > 0$ 就會同時存在）。

> **原文引用（PDF p.878）**
> "These reverse edges in the residual network allow an algorithm to send back flow it has already sent along an edge. Sending flow back along an edge is equivalent to decreasing the flow on the edge, which is a necessary operation in many algorithms."

若 $f'$ 是 $G_f$ 上的一個合法流，定義 $f$ 被 $f'$ **增廣（augmentation）** 後的函數 $f \uparrow f'$（式 24.4，PDF p.880）：對 $(u, v) \in E$，

$$(f \uparrow f')(u, v) = f(u, v) + f'(u, v) - f'(v, u)$$

其餘非邊對為 $0$。在反向剩餘邊 $(v, u)$ 上推送正流 $f'(v, u)$，等同抵消原邊 $(u, v)$ 的既有流量，稱為 **cancellation（抵消）**。

> **原文引用（PDF p.880）**
> "Pushing flow on the reverse edge in the residual network is also known as cancellation. For example, suppose that 5 crates of hockey pucks go from u to v and 2 crates go from v to u. That is equivalent (from the perspective of the final result) to sending 3 crates from u to v and none from v to u."

**Lemma 24.1（增廣後仍是合法流且流值相加，PDF p.880–882）**：$f \uparrow f'$ 是 $G$ 的合法流，且 $|f \uparrow f'| = |f| + |f'|$。
- **證明最關鍵一步**：容量上下界直接由 $f'(v, u) \le c_f(v, u) = f(u, v)$ 與 $f'(u, v) \le c(u, v) - f(u, v)$ 得證；至於流量守恆與流值相加，利用 $G$ 無反平行邊把每個頂點 $u$ 的鄰居不相交地拆成「出邊鄰居 $V_l(u)$」與「入邊鄰居 $V_e(u)$」，展開後恰巧湊出「$f \uparrow f'$ 的淨流出＝$f$ 的淨流出＋$f'$ 的淨流出」（式 24.5）。代 $u = s$ 得 $|f \uparrow f'| = |f| + |f'|$，代 $u \notin \{s, t\}$ 得 $0 + 0 = 0$ 守恆。

---

## 重點 5：增廣路徑（Augmenting Path）與瓶頸殘餘容量

**增廣路徑（augmenting path）** $p$ 是剩餘網路 $G_f$ 中從 $s$ 到 $t$ 的一條簡單路徑。沿著 $p$ 最多能統一推進多少額外流量，取決於路上最窄的那條邊——稱為路徑的**剩餘容量（residual capacity）**（PDF p.883）：

$$c_f(p) = \min \{ c_f(u, v) : (u, v) \text{ is in } p \}$$

> **原文引用（PDF p.882–883）**
> "Given a flow network G = (V, E) and a flow f, an augmenting path p is a simple path from s to t in the residual network Gf. By the definition of the residual network, the flow on an edge (u, v) of an augmenting path may increase by up to cf(u, v) without violating the capacity constraint on whichever of (u, v) and (v, u) belongs to the original flow network G."

**Lemma 24.2 & Corollary 24.3（PDF p.883）**：在路徑 $p$ 上所有邊設流量 $f_p(u, v) = c_f(p)$（其餘為 $0$），則 $f_p$ 是 $G_f$ 中值為 $|f_p| = c_f(p) > 0$ 的合法流；套用 Lemma 24.1，增廣後的 $f \uparrow f_p$ 必為 $G$ 的合法流且流值嚴格變大：$|f \uparrow f_p| = |f| + c_f(p) > |f|$。

![剩餘網路、反向邊抵消與最大流最小割](images/ch24-residual-augment-mincut.png)

上圖左半對應 CLRS Fig. 24.4：在目前流 $|f| = 19$ 中，正向邊全走不通了，但靠反向剩餘邊 $(v_2, v_3)$ 抵消原本 $(v_3, v_2)$ 上的 4 單位流量，就能沿 $s \to v_2 \to v_3 \to t$ 增廣 4 單位，一舉推上最大流 $23$。

**要記住的觀點**：找一條 $s \to t$ 的增廣路徑、取瓶頸 $c_f(p)$、正向加反向減，就是把一個複雜的「全域流重分配」簡化成單純的路徑更新。

---

## 重點 6：割（Cut）的不對稱定義與最大流最小割定理（Theorem 24.6）

當剩餘網路再也找不到任何增廣路徑時，憑什麼保證目前就是全域最大流，而不是卡在局部極值？答案靠**割（cut）**來建立流值的上界。

流網路的**割 $(S, T)$** 是將頂點集 $V$ 劃分為不相交的 $S$ 與 $T = V - S$，且強制 $s \in S, t \in T$。CLRS 特別提醒兩個定義之間**刻意設計的不對稱性**（PDF p.884）：
- **跨越割的淨流量（net flow）**（雙向相減）：
  $$f(S, T) = \sum_{u \in S} \sum_{v \in T} f(u, v) - \sum_{u \in S} \sum_{v \in T} f(v, u)$$
- **割的容量（capacity）**（**只加 $S \to T$**，不計 $T \to S$）：
  $$c(S, T) = \sum_{u \in S} \sum_{v \in T} c(u, v)$$

> **原文引用（PDF p.884）**
> "You probably noticed that the definitions of flow across a cut and capacity of a cut differ in that flow counts edges going in both directions across the cut, but capacity counts only edges going from the source side of the cut toward the sink side. This asymmetry is intentional and important."

這份不對稱性在接下來兩條推論中展現威力：
- **Lemma 24.4（跨任意割淨流皆等於 $|f|$，PDF p.885–886）**：把 $|f|$ 的定義加上 $S - \{s\}$ 內每個頂點的流量守恆式（都等於 $0$），$S$ 內部的雙向邊成對抵消，剩下的恰好就是 $f(S, T)$，故對所有割 $(S, T)$ 恆有 $f(S, T) = |f|$。
- **Corollary 24.5（弱對偶上界，PDF p.886）**：因為 $f(u, v) \le c(u, v)$ 且反向流 $f(v, u) \ge 0$，立得 $|f| = f(S, T) \le \sum_{u\in S, v\in T} f(u, v) \le c(S, T)$——**任何流的流值都不可能超過任何割的容量**！

由此引出整章最重要定理——**Theorem 24.6（Max-flow min-cut theorem，PDF p.887–888）**：以下三個敘述完全等價：
1. $f$ 是 $G$ 的一個最大流。
2. 剩餘網路 $G_f$ 不包含任何增廣路徑。
3. 存在某個割 $(S, T)$ 使得 $|f| = c(S, T)$。

> **原文引用（PDF p.887）**
> "If f is a flow in a flow network G = (V, E) with source s and sink t, then the following conditions are equivalent: 1. f is a maximum flow in G. 2. The residual network Gf contains no augmenting paths. 3. |f| = c(S, T) for some cut (S, T) of G."

**證明最關鍵一步 `(2) ⇒ (3)`（白話直覺）**：
- 既然 $G_f$ 沒有 $s \to t$ 路徑，就直接定義 **$S = \{v \in V : G_f \text{ 中存在 } s \leadsto v \text{ 路徑}\}$** 與 $T = V - S$。顯然 $s \in S$ 且 $t \in T$，是一個合法割（見前圖右半 $S = \{s, v_1, v_2, v_4\}, T = \{v_3, t\}$）。
- 任取跨割頂點對 $u \in S, v \in T$：
  - 若 $(u, v) \in E$，必已**滿載** $f(u, v) = c(u, v)$（否則剩餘邊 $(u, v) \in E_f$ 會把 $v$ 拉進 $S$）；
  - 若 $(v, u) \in E$，必為**零流** $f(v, u) = 0$（否則反向剩餘邊 $(u, v)$ 有正容量 $f(v, u) > 0$，又會把 $v$ 拉進 $S$）。
- 正向全滿、反向全零，代回 Lemma 24.4 立即得到 $|f| = f(S, T) = c(S, T)$！加上 `(1) ⇒ (2)`（反證：有路徑就能再增廣）與 `(3) ⇒ (1)`（由 Corollary 24.5 上界鎖死），三者環環相扣完證。

**要記住的觀點**：最大流最小割定理不只證明了 Ford-Fulkerson 停下來就是全域最優，還免費附贈了求**最小割**的演算法：跑完最大流後在 $G_f$ 從 $s$ 走一遍，走得到的是 $S$，走不到的是 $T$。

---

## 重點 7：基本 Ford-Fulkerson 演算法、$O(E|f^*|)$ 上界與病態陷阱

將抽象方法落成具體偽代碼，為每條邊維護屬性 `(u, v).f`（PDF p.888–889）：

```text
FORD-FULKERSON(G, s, t)
1  for each edge (u, v) ∈ G.E
2      (u, v).f = 0
3  while there exists a path p from s to t in the residual network G_f
4      c_f(p) = min { c_f(u, v) : (u, v) is in p }
5      for each edge (u, v) in p
6          if (u, v) ∈ G.E
7              (u, v).f = (u, v).f + c_f(p)
8          else (v, u).f = (v, u).f - c_f(p)
9  return f
```

**資料結構與單輪開銷（PDF p.891）**：維護一張輔助圖 $G' = (V, E')$，包含每條原邊與其反向邊；剩餘網路 $G_f$ 就是 $G'$ 中所有 $c_f(u, v) > 0$ 的邊。用 DFS 或 BFS 找一條增廣路徑花 $O(V + E') = O(E)$（因 $|E| \ge |V| - 1$）。

**為什麼基本版不夠好？**
1. **無理數容量陷阱（PDF p.889）**：若容量含無理數且隨意挑路徑，演算法可能**永不終止**，流值雖遞增卻連最大流都收斂不到。
2. **整數容量的偽多項式爆炸（PDF p.891–892，Fig. 24.7）**：若容量全為整數（或有理數縮放為整數），每次增廣至少 $+1$，總次數最多 $|f^*|$，總時間 **$O(E |f^*|)$**。但在 4 點 5 邊的菱形網路（四條外邊容量 $1{,}000{,}000$、中間橋邊 $(u, v)$ 容量 $1$）裡，若演算法傻傻交替挑 $s \to u \to v \to t$ 與 $s \to v \to u \to t$，每次只增加 $1$，會白跑 **$2{,}000{,}000$ 輪**！

> **原文引用（PDF p.889）**
> "If the edge capacities are irrational numbers, it's possible to choose the augmenting path so that the algorithm never terminates: the value of the flow increases with successive augmentations, but never converges to the maximum flow value."

> **原文引用（PDF p.891）**
> "Each iteration of the while loop thus takes O(E) time, as does the initialization in lines 1–2, making the total running time of the FORD-FULKERSON algorithm O(E |f*|)."

**要記住的觀點**：基本 Ford-Fulkerson 的時間取決於容量數值大小 $|f^*|$ 而非圖的規模 $(V, E)$；只要容量很大，隨意選路徑（例如未控制順序的 DFS）就會退化成指數級步數。

---

## 重點 8：Edmonds-Karp 演算法——BFS 最短增廣路徑與 $O(VE^2)$ 證明

破解 Fig. 24.7 病態往復的方法出奇地簡單：在 `FORD-FULKERSON` 第 3 行，**一律用 BFS（廣度優先搜尋）挑選在 $G_f$ 中邊數最少的增廣路徑**——這就是 **Edmonds-Karp 演算法**。

> **原文引用（PDF p.892）**
> "By using breadth-first search to find an augmenting path in the residual network, the algorithm runs in polynomial time, independent of the maximum flow value. We call the Ford-Fulkerson method so implemented the Edmonds-Karp algorithm."

CLRS 用兩步極為精煉的數學證明，鎖定總時間為與容量完全無關的 **$O(VE^2)$**（令 $\delta_f(u, v)$ 為 $G_f$ 中每邊權重 $1$ 的最短距離）：

1. **Lemma 24.7（最短距離單調不減，PDF p.892–893）**：每次增廣後，對所有 $v \in V - \{s, t\}$，$\delta_f(s, v)$ 絕不縮短。
   - **證明關鍵一步（反證法）**：假設增廣 $f \to f'$ 後有頂點變近，挑出**增廣後距離 $\delta_{f'}(s, v)$ 最小**的違例點 $v$，設 $G_{f'}$ 中 $s \leadsto u \to v$ 是最短路徑（故 $\delta_{f'}(s, v) = \delta_{f'}(s, u) + 1$，且依最小性 $u$ 沒變近：$\delta_f(s, u) \le \delta_{f'}(s, u)$）。
   - 邊 $(u, v)$ 不可能原本就在 $E_f$ 裡（否則三角不等式立即給出 $\delta_f(s, v) \le \delta_f(s, u) + 1 \le \delta_{f'}(s, u) + 1 = \delta_{f'}(s, v)$，矛盾）。
   - 因此 $(u, v)$ 是靠增廣才**新冒出來的反向邊**，代表 $(v, u)$ 原本就在這輪的 BFS 最短增廣路徑上！所以 $\delta_f(s, u) = \delta_f(s, v) + 1$，移項得：
     $$\delta_f(s, v) = \delta_f(s, u) - 1 \le \delta_{f'}(s, u) - 1 = \delta_{f'}(s, v) - 2$$
     推得 $\delta_{f'}(s, v) > \delta_f(s, v)$，直接矛盾！
2. **Theorem 24.8（總增廣次數 $O(VE)$，PDF p.894–895）**：稱達到路徑瓶頸 $c_f(u, v) = c_f(p)$ 的邊為**關鍵邊（critical edge）**。每輪至少有一條關鍵邊會因飽和而從 $G_f$ 消失。
   - **證明關鍵一步**：當 $(u, v)$ 首次成為關鍵邊時，因走在最短路上，有 $\delta_f(s, v) = \delta_f(s, u) + 1$。它消失後若想再次出現在未來的增廣路徑上，其反向邊 $(v, u)$ 必先出現在某輪增廣路徑（設當時流為 $f'$），於是 $\delta_{f'}(s, u) = \delta_{f'}(s, v) + 1$。搭配 Lemma 24.7 的單調性 $\delta_{f'}(s, v) \ge \delta_f(s, v)$：
     $$\delta_{f'}(s, u) = \delta_{f'}(s, v) + 1 \ge \delta_f(s, v) + 1 = \delta_f(s, u) + 2$$
   - 換言之，**同一條邊每當一次關鍵邊，起點 $u$ 離 $s$ 的距離至少跳升 $+2$**！由於 $u \neq t$，有限最短距離上限為 $|V| - 2$，故每條邊最多當關鍵邊 $|V|/2$ 次。全圖 $O(E)$ 條殘餘邊合計最多產生 **$O(VE)$** 次關鍵事件 → 最多增廣 **$O(VE)$** 輪 → 乘上每輪 BFS 的 $O(E)$，總時間 **$O(VE^2)$**。

> **原文引用（PDF p.894）**
> "After flow is augmented along an augmenting path, any critical edge on the path disappears from the residual network. Moreover, at least one edge on any augmenting path must be critical. We'll show that each of the |E| edges can become critical at most |V|/2 times."

![Edmonds-Karp 破除最壞情況與二分圖最大匹配歸約](images/ch24-edmonds-karp-and-matching.png)

**要記住的觀點**：Edmonds-Karp 之所以能徹底擺脫容量大小 $|f^*|$，關鍵是 BFS 讓 $\delta_f(s, v)$ 單調推進，使每條邊每當一次瓶頸就得「遠離源點至少 2 步」，把增廣次數死死釘在 $O(VE)$。

---

## 重點 9：二分圖最大匹配歸約與整數性定理（Integrality Theorem）

**匹配（matching）**是無向圖 $G=(V, E)$ 的邊子集 $M \subseteq E$，使每個頂點至多關聯 $M$ 中的一條邊；**二分圖（bipartite graph）**則是頂點能拆成不相交的 $V = L \cup R$、所有邊都跨接 $L$ 與 $R$（例如機器集合 $L$ 與同時執行的任務集合 $R$）。目標是求邊數最多的**最大匹配（maximum matching）**（PDF p.897–898）。

**流網路歸約構造 $G' = (V', E')$（PDF p.899，見上圖右半）**：
- 新增源點 $s$ 與匯點 $t$，令 $V' = V \cup \{s, t\}$。
- 構造三層有向邊：$s \to u$（所有 $u \in L$）、$u \to v$（原圖所有邊從 $L$ 指向 $R$）、$v \to t$（所有 $v \in R$），**所有邊容量一律設為 $1$**。
- 因假設每個頂點至少連一條邊，$|E| \ge |V|/2$，故 $|E'| = |E| + |V| = \Theta(E)$。

**Lemma 24.9（PDF p.899–900）**證明：$G$ 中大小為 $|M|$ 的匹配，與 $G'$ 中值為 $|f| = |M|$ 的**整數值流（integer-valued flow）**一一對應（跨割 $(L \cup \{s\}, R \cup \{t\})$ 驗證流值即得）。但這裡藏著一個理論破口：

> **原文引用（PDF p.900）**
> "The only hitch in this reasoning is that the maximum-flow algorithm might return a flow in G′ for which some f(u, v) is not an integer, even though the flow value |f| must be an integer. The following theorem shows that the Ford-Fulkerson method cannot produce a solution with this problem."

**Theorem 24.10（Integrality theorem 整數性定理，PDF p.900–901）**：若容量函數 $c$ 全取整數值，則 Ford-Fulkerson 方法產出的最大流 $f$ 不只總值 $|f|$ 是整數，**每條邊上的 $f(u, v)$ 也必定都是整數**。（證明思路如 Exercise 24.3-2：對迭代次數歸納——初始全 $0$ 為整數，每輪剩餘容量與瓶頸 $c_f(p)$ 為整數之差／最小值，加減後仍維持整數。）

> **原文引用（PDF p.900–901）**
> "If the capacity function c takes on only integer values, then the maximum flow f produced by the Ford-Fulkerson method has the property that |f| is an integer. Moreover, for all vertices u and v, the value of f(u, v) is an integer."

**Corollary 24.11 與複雜度（PDF p.901）**：$G$ 的最大匹配數等於 $G'$ 的最大流值。更棒的是，由於任意匹配大小至多 $\min\{|L|, |R|\} = O(V)$，代表最大流值 $|f^*| = O(V)$，直接套基本 Ford-Fulkerson 的 $O(E'|f^*|)$ 上界，竟然就能在 **$O(VE') = O(VE)$** 內解決最大二分圖匹配！

**要記住的觀點**：整數性定理是「把離散組合問題（匹配、互斥路徑、專案選擇）歸約給連續實數最大流」不會跑出「半台機器配半個任務」的根本護城河。

---

## 重點 10：本章演算法與延伸策略複雜度總覽

彙整第 24 章正文、Problems 與 Chapter Notes 中提到的主要最大流演算法與適用場景（均源自原書 PDF p.891–910）：

| 演算法／方法 | 核心策略 | 時間複雜度 | 來源位置 |
|---|---|---|---|
| 基本 Ford-Fulkerson | 任意增廣路徑（整數容量） | $O(E \|f^*\|)$ | 24.2（PDF p.891） |
| **Edmonds-Karp** | **BFS 選邊數最少增廣路徑** | **$O(VE^2)$** | 24.2（PDF p.895） |
| 二分圖匹配（歸約版） | 單位容量 $G'$ + Ford-Fulkerson | $O(VE)$ | 24.3（PDF p.901） |
| Capacity Scaling | 由大到小以門檻 $K = 2^{\lfloor \lg C \rfloor}$ 找增廣路徑 | $O(E^2 \lg C)$ | Problem 24-5（PDF p.905–906） |
| Widest Augmenting Path | 類 Dijkstra 選殘餘容量最大的增廣路徑 | 至多 $\|E\| \ln \|f^*\|$ 次增廣 | Problem 24-6（PDF p.906） |
| Push-Relabel（佇列／動態樹） | 預流（preflow）+ 頂點高度局部推流 | $O(V^3)$ / $O(VE \lg(V^2/E + 2))$ | Chapter Notes（PDF p.909） |
| Orlin + King-Rao-Tarjan | 進階組合最佳化結合 | $O(VE)$ | Chapter Notes（PDF p.910） |

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 24 章末的 *Chapter Notes*（PDF p.909–910）勾勒了最大流領域逾半世紀的四條演進主軸：

1. **增廣路徑與阻塞流（Augmenting Paths & Blocking Flows）**：**Ford 與 Fulkerson** 奠定網路流與二分匹配研究的基礎；**Edmonds 與 Karp**、以及 **Dinic** 各自獨立證明用 BFS 找最短增廣路徑可達多項式時間，Dinic 更進一步提出「阻塞流（blocking flows）」的概念。
2. **Push-Relabel 預流推升家族**：由 **Goldberg** 與 **Goldberg–Tarjan** 提出（源於 **Karzanov** 的預流 preflow 構想）。與 Ford-Fulkerson 全程維持守恆不同，它允許中間頂點「流入大於流出（overflowing）」，一開始就把源點出邊全灌滿，再透過維護頂點整數高度（height），只把超額流量推向較低的殘餘鄰居、推不動就抬高自己；等所有中間頂點不再超額時，所得合法流即為最大流。從 $O(V^3)$ 一路改進到動態樹 $O(VE \lg(V^2/E + 2))$ 與 King–Rao–Tarjan。
3. **強多項式 $O(VE)$ 里程碑**：**Goldberg–Rao** 給出含 $\lg C$ 的次方加速，**Orlin** 提出 $O(VE + E^{31/16} \lg^2 V)$ 演算法，與 King–Rao–Tarjan 結合後達成一般圖的 **$O(VE)$** 時間上界。
4. **連續最佳化革命（Electrical Flows & Interior-Point Methods）**：**Madry** 率先以電流與內點法把單位容量最大流壓至 $\tilde{O}(E^{10/7})$；後續 **Lee–Sidford** 與 **Liu–Sidford**（$\tilde{O}(E^{11/8} C^{1/4})$）在容量不大時甚至超越 $O(VE)$。不過在工程實務上，作者明確總結目前仍由 Push-Relabel 家族稱霸。

> **原文引用（PDF p.909）**
> "The Ford-Fulkerson method is due to Ford and Fulkerson [149], who originated the formal study of many of the problems in the area of network flow, including the maximum-flow and bipartite-matching problems. Many early implementations of the Ford-Fulkerson method found augmenting paths using breadth-first search. Edmonds and Karp [132], and independently Dinic [119], proved that this strategy yields a polynomial-time algorithm."

> **原文引用（PDF p.910）**
> "In practice, push-relabel algorithms currently dominate algorithms based on augmenting paths, continuous-optimization, and linear programming for the maximum-flow problem [88]."

---

## 精選習題／思考題

- **Exercise 24.1-7**（PDF p.876）：當頂點本身也有通過流量上限 $l(v)$（vertex capacities）時，如何將網路轉換成等價的純邊容量流網路？（經典「入點 $v_{\text{in}} \to$ 出點 $v_{\text{out}}$」拆點技巧，亦是 Problem 24-1 Escape problem 的基石。）
- **Problem 24-2（Minimum path cover）**（PDF p.903–904）：將有向無環圖（DAG）的「最少頂點互斥路徑覆蓋」歸約成二分圖流網路求最大流，並思考為什麼原圖若有環（cycles）此構造會失效。
- **Problem 24-3（Hiring consulting experts）**（PDF p.904）：聘請顧問專家與承接獲利專案的淨收益最大化問題——以容量 $\infty$ 邊表達依賴關係，證明最小割容量與總潛在營收之差即最大淨收益（經典最小割建模範式）。
- **Problem 24-5（Maximum flow by scaling）**（PDF p.905–906）：只沿殘餘容量至少 $K$ 的路徑增廣，每次將 $K$ 折半，證明內層迴圈每輪最多執行 $O(E)$ 次，總時間 $O(E^2 \lg C)$。
- **Problem 24-7（Global minimum cut）**（PDF p.906–908）：無指定 $(s, t)$ 的無向圖全域最小割——先用 $\Theta(V)$ 次最大流求解，再完全拋開最大流，發展隨機邊收縮演算法（Contraction algorithm），分析其單次成功機率與 $O(V^4 \lg V)$ 高機率保證。

---

## 我的整理：本章帶走的 5 句話

1. **反向邊是最大流的靈魂**：剩餘網路中的反向邊代表「退回已送流量（cancellation）」，讓演算法能夠修正早期貪心選擇、把容量讓給更好的全域路徑。
2. **最大流＝最小割是終止與最優的雙重憑證**：任何流值都被任意割容量壓住；當剩餘網路再無增廣路徑時，從 $s$ 可達與不可達的頂點分割剛好讓跨割正向全滿、反向歸零，強對偶等號成立。
3. **只換成 BFS 就把時間從偽多項式拉進強多項式**：Edmonds-Karp 憑「最短距離 $\delta_f(s, v)$ 單調不減」保證每條邊最多當 $|V|/2$ 次瓶頸，徹底消滅 Fig. 24.7 的百萬次往復，穩守 $O(VE^2)$。
4. **整數性定理打開組合歸約大門**：整數容量保證 Ford-Fulkerson 產出全整數流，讓二分圖最大匹配（$O(VE)$）、互斥路徑與最小割選案等離散問題都能放心丟給流網路解。
5. **建模能力往往比背演算法更關鍵**：拆邊消反平行、拆點表頂點容量、加超源超匯、用 $\infty$ 邊鎖硬約束，是把真實問題翻譯成最大流／最小割的四大標準積木。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.20 Elementary Graph Algorithms（BFS／DFS）](ch20-elementary-graph-algorithms.md) + [Ch.21 Minimum Spanning Trees（割的概念）](ch21-minimum-spanning-trees.md) + [Ch.22 Single-Source Shortest Paths（最短距離與三角不等式）](ch22-single-source-shortest-paths.md) → **本章 `Ch.24 Maximum Flow`** → [Ch.25 Matchings in Bipartite Graphs（更快的二分匹配與指派問題）](ch25-bipartite-matchings.md) + [Ch.29 Linear Programming（最大流與最小割的線性規劃對偶觀點）](ch29-linear-programming.md)
- **另一本書對應**：Thareja 無對應章節（《Data Structures Using C》第 13 章圖論僅涵蓋至最短路徑與最小生成樹，未納入網路流）。
- **本專案實作對應**：[33-max-flow/README.md](../../33-max-flow/README.md)（含 Edmonds-Karp 的 C 實作 `maxflow.c`、最小割 $S$ 側求法、CLRS Fig. 24.6 最大流 23＝最小割 23 與隨機網路暴力對拍測試 `test_maxflow.c`，以及二分圖最大匹配與 LeetCode 題解）
