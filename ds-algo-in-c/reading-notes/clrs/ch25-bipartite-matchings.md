# 第 25 章：Matchings in Bipartite Graphs（二部圖匹配）

> 對應原書 PDF p.911–963｜**精簡版**

## 這章在幹嘛

第 24 章曾將最大二部圖匹配歸約成最大流（$O(VE)$）；本章獨立展開**二部圖匹配（bipartite matching）**的三大經典問題：

1. **最大基數匹配（25.1）**：以 **Hopcroft-Karp 演算法**同步增廣極大組最短不相交增廣路徑，把複雜度壓到 $O(\sqrt{V} E)$。
2. **穩定婚姻問題（25.2）**：在雙向偏好排序下，以 **Gale-Shapley 演算法**在 $O(n^2)$ 內求出無阻擋對的穩定匹配，並證明其「求婚方最優、被求婚方最差」。
3. **指派問題（25.3）**：在帶權完全二部圖求最大總權重完美匹配，藉由**可行頂點標記與相等子圖**的對偶思想，以**匈牙利演算法（Hungarian algorithm）**在 $O(n^4)$（優化後 $O(n^3)$）求解。

---

## 重點 1：匹配定義與二部圖三大實務模型

無向圖 $G = (V, E)$ 的**匹配（matching）**是邊子集 $M \subseteq E$，滿足每個頂點最多與一條 $M$ 邊相連。在二部圖中 $V = L \cup R$（$L \cap R = \emptyset$），每條邊連向一 $L$ 點與一 $R$ 點（一般無向圖雖也可定義匹配，如計算化學與穩定室友問題，但演算法複雜得多，本章專注二部圖，PDF p.911–912）。

> **原文引用（PDF p.911）**
> "For an undirected graph G = (V, E), a matching is a subset of edges M ⊆ E such that every vertex in V has at most one incident edge in M."

| 節次 | 問題名稱 | 原書實務案例 | 附加結構 | 目標 | 演算法與複雜度 |
|---|---|---|---|---|---|
| 25.1 | Maximum Bipartite Matching | 應徵者與面試時段排程 | 無權、任意二部圖 | 最大化邊數 $|M|$ | Hopcroft-Karp，$O(\sqrt{V} E)$ |
| 25.2 | Stable-Marriage Problem | 美國住院醫師分發（NRMP） | 完全二部圖＋雙向排序 | 無阻擋對（穩定） | Gale-Shapley，$O(n^2)$ |
| 25.3 | Assignment Problem | 工人指派任務最大化效能 | 完全二部圖＋邊權 $w(l, r)$ | 最大化完美匹配總權重 | Hungarian，$O(n^4)\to O(n^3)$ |

---

## 重點 2：增廣路徑、對稱差與 Berge 充要條件（25.1）

**極大匹配（maximal matching）**指無法再加入任何一邊的匹配，不等同邊數最多的**最大匹配（maximum matching）**（最大必極大，反之不然，PDF p.913）。演算法增量擴充的核心是 **$M$-交錯路徑（$M$-alternating path）**與 **$M$-增廣路徑（$M$-augmenting path）**——後者首尾邊皆屬 $E - M$（必為奇數條邊，兩端未匹配）。搭配集合**對稱差（symmetric difference）** $X \oplus Y = (X - Y) \cup (Y - X)$，推導出四個基石（PDF p.914–917）：

- **Lemma 25.1**：反轉增廣路徑 $P$ 上邊的歸屬得 $M' = M \oplus P$，仍是匹配且 $|M'| = |M| + 1$。
- **Corollary 25.2**：$k$ 條**頂點不相交（vertex-disjoint）**增廣路徑 $P_1, \dots, P_k$ 可一次使 $|M \oplus (P_1 \cup \dots \cup P_k)| = |M| + k$。
- **Lemma 25.3（最關鍵的一步）**：比較兩匹配 $M, M^*$，子圖 $G' = (V, M \oplus M^*)$ 每點度數 $\le 2$，故連通分量只能是孤立點、**偶長交替環**（兩種邊等量）或**交替路徑**。當 $|M^*| > |M|$，多出的邊必落在至少 $|M^*| - |M|$ 條點不相交的 $M$-增廣路徑上。
- **Corollary 25.4（Berge 定理）**：由 Lemma 25.1 與 25.3 立即得出終止充要條件：

> **原文引用（PDF p.917）**
> "Matching M in graph G = (V, E) is a maximum matching if and only if G contains no M-augmenting path."

![二部圖 M-增廣路徑、對稱差與 Hopcroft-Karp 分層圖](images/ch25-augmenting-path-and-dag.png)

**要記住的觀點**：$M \oplus M^*$「最大度數為 2」的分解，同時給出最大匹配充要條件與後續 $O(\sqrt{V})$ 回合的計數工具。

---

## 重點 3：Hopcroft-Karp 演算法與 $O(\sqrt{V} E)$ 分析（25.1）

逐條找增廣路徑需 $O(VE)$；**Hopcroft-Karp** 每回合在 $O(E)$ 時間內找一個**極大（maximal，不必最大）的點不相交最短 $M$-增廣路徑集合** $\mathcal{P}$ 同步更新（PDF p.918–922）：

```text
HOPCROFT-KARP(G)
1  M = empty
2  repeat
3      let P = {P1, ..., Pk} be a maximal set of vertex-disjoint shortest M-augmenting paths
4      M = M ⊕ (P1 ∪ ... ∪ Pk)
5  until P == empty
6  return M
```

> **原文引用（PDF p.918）**
> "There are three phases. The first phase forms a directed version GM of the undirected bipartite graph G. The second phase creates a directed acyclic graph H from GM via a variant of breadth-first search. The third phase finds a maximal set of vertex-disjoint shortest M-augmenting paths by running a variant of depth-first search on the transpose HT of H."

單回合 $O(E)$ 的三階段（假設無孤立點故 $|V| = O(E)$）：(1) 建 $G_M$，$E-M$ 由 $L\to R$、$M$ 由 $R\to L$；(2) 從 $L$ 所有未匹配點多源 BFS 建分層 DAG $H$，停在首個含未匹配 $R$ 點的距離 $q$；(3) 在轉置圖 $H^T$ 從層 $q$ 未匹配點做 DFS 回層 0，**每點全域只探索一次**，保證路徑不相交且耗時 $O(E)$。

**$O(\sqrt{V})$ 回合證明核心（Lemma 25.5–25.7、Theorem 25.8，PDF p.923–926）**：
- **Lemma 25.5**：更新 $M'$ 後，新的最短增廣路徑長嚴格大於 $q$（若新路徑 $P$ 與 $\mathcal{P}$ 不相交，否則違反極大性；若相交必共享一條 $M'$ 邊，使 $|(P_1 \cup \dots \cup P_k) \oplus P| < kq + |P|$，但 Lemma 25.3 要求它至少含 $k+1$ 條長 $\ge q$ 的路徑，故 $|P| > q$）。
- **Lemma 25.6 & 25.7**：經歷 $\lceil \sqrt{|V|} \rceil$ 回合後 $q \ge \sqrt{|V|}$；由 Lemma 25.3 每條不相交路徑佔 $\ge q+1$ 點，剩餘缺口 $|M^*| - |M| \le |V|/(q+1) < \sqrt{|V|}$，每回合至少 $+1$，總回合 $< 2\sqrt{|V|} = O(\sqrt{V})$，總時間 **$O(\sqrt{V} E)$**。

**要記住的觀點**：放棄求「最大」改求「極大」換來單回合 $O(E)$，而最短路徑長嚴格遞增鎖死了總回合數為 $O(\sqrt{V})$。

---

## 重點 4：穩定婚姻問題與 Gale-Shapley 演算法（25.2）

在完全二部圖（$|L|=|R|=n$，傳統稱女性 $L$、男性 $R$）中，每人對另一側有嚴格偏好排序。未配對卻彼此更愛對方的兩人稱為**阻擋對（blocking pair）**；無阻擋對即為**穩定匹配（stable matching）**，它必定存在但不一定唯一（PDF p.927–929）。

> **原文引用（PDF p.928）**
> "If a woman and a man are not matched to each other but each prefers the other over their assigned partner, they form a blocking pair. A blocking pair has incentive to opt out of the assigned pairing and get together on their own. If that were to occur, then this pair would block the matching from being “stable.” A stable matching, therefore, is a matching that has no blocking pair."

```text
GALE-SHAPLEY(men, women, rankings)   // 女性主動版（PDF p.931）
1  assign each woman and man as free
2  while some woman w is free
3      let m be the first man on w's ranked list to whom she has not proposed
4      if m is free
5          w and m become engaged to each other (and not free)
6      elseif m ranks w higher than the woman w' he is currently engaged to
7          m breaks the engagement to w', who becomes free
8          w and m become engaged to each other (and not free)
9      else m rejects w, with w remaining free
10 return the stable matching consisting of the engaged pairs
```

**四大定理直覺（PDF p.932–935）**：
- **終止與 $O(n^2)$（Theorem 25.9、Corollary 25.10）**：男性訂婚後永不變自由，若某女遭全部 $n$ 男拒絕代表 $n$ 男皆已訂婚，與該女仍自由矛盾；每女至多求婚 $n$ 次，總時間 $O(n^2)$。
- **無阻擋對（Theorem 25.9）**：男性換伴只會「越換越好」。若女 $w$ 更愛 $m'$，她必早先向 $m'$ 求過婚卻被拒或被甩，故 $m'$ 最終伴侶必優於 $w$。
- **順序無關＋求婚方最優＋被求婚方最差（Theorem 25.11、Corollary 25.12–25.13）**：反證「史上第一次有男性拒絕穩定伴侶」即可證女性主動版結果唯一，且給每位女性在所有穩定匹配中**最好**的伴侶、每位男性**最差**的伴侶（互換角色得男性最優版，但中間穩定解可能永遠不會被回傳）。

> **原文引用（PDF p.933）**
> "Regardless of how women are chosen in line 2 of GALE-SHAPLEY, the procedure always returns the same stable matching, and in this stable matching, each woman has the best partner possible in any stable matching."

---

## 重點 5：指派問題、可行頂點標記與相等子圖（25.3）

**指派問題（assignment problem）**在邊權 $w(l, r)$ 的完全二部圖（$|L|=|R|=n$）中找最大總權重**完美匹配**（避開窮舉 $n!$）。為此定義**可行頂點標記（feasible vertex labeling）** $h$：滿足 $l.h + r.h \ge w(l, r)$（預設初值 $l.h = \max_{r\in R} w(l, r),\ r.h = 0$），並取等號成立的邊 $E_h = \{(l,r) : l.h + r.h = w(l,r)\}$ 組成**相等子圖（equality subgraph）** $G_h$（PDF p.937–938）。

**Theorem 25.14（對偶證明核心，PDF p.938–939）**：若 $G_h$ 含完美匹配 $M^*$，則 $w(M^*) = \sum_{(l,r)\in M^*}(l.h + r.h) = \sum_{v \in V} v.h$；而原圖**任意**完美匹配 $M$ 必滿足 $w(M) \le \sum_{v\in V} v.h = w(M^*)$，故 $M^*$ 自動是全域最優解！我們只需在**任一**相等子圖裡找到完美匹配即可。

> **原文引用（PDF p.950）**
> "The weight of the maximum-weight matching equals the sum of all the feasible vertex labels. These problems—maximizing the weight of a matching and minimizing the sum of the feasible vertex labels—are “duals” of each other, in a similar vein to how the value of a maximum flow equals the capacity of a minimum cut. Section 29.3 explores duality in more depth."

**要記住的觀點**：將「最大化權重」化為「無權相等子圖的完美匹配」，正是最大權重匹配與最小頂點標記和的**對偶性**。

---

## 重點 6：匈牙利演算法與動態重標記（25.3）

**匈牙利演算法（Hungarian algorithm）**從預設標記 $h$ 與初始匹配（如 `GREEDY-BIPARTITE-MATCHING`，Exercise 25.3-2 證其至少達最大匹配一半）開始，在有向相等子圖 $G_{M,h}$ 上做多源 BFS 建森林 $F = (F_L \cup F_R, E_F)$ 找增廣路徑（PDF p.940–946）。

當 BFS 佇列清空仍未遇未匹配 $R$ 點時，演算法「邊跑邊換」相等子圖：計算 $\delta = \min\{l.h + r.h - w(l, r) : l \in F_L,\ r \in R - F_R\}$，將 $F_L$ 各點減 $\delta$、$F_R$ 各點加 $\delta$（Eq. 25.5）。**Lemma 25.15** 保證新標記 $h'$ 仍可行，且同時：(1) 保留所有 $F$ 的邊（兩端一減一加）；(2) 保留所有匹配 $M$ 的邊（佇列空時 $l\in F_L \iff r\in F_R$）；(3) 至少引入一條新邊 $(l,r)$（$l\in F_L, r\in R - F_R$）使搜尋繼續推進（PDF p.946–947）。

> **原文引用（PDF p.954）**
> "Exercise 25.3-5 asks you to show that reconstructing the directed equality subgraph GM,h in line 15 is actually unnecessary, so that its cost can be eliminated. Reducing the cost of computing δ in line 10 to O(n) takes a little more effort and is the subject of Problem 25-2. With these changes, each call of FIND-AUGMENTING-PATH takes O(n2) time, so that the Hungarian algorithm runs in O(n3) time."

**複雜度（PDF p.952–954）**：外層最多 $n$ 次增廣，每次 `FIND-AUGMENTING-PATH` 最多 $n$ 次 growth step；原始偽代碼每步重算 $\delta$ 與重建 $G_{M,h}$ 花 $O(n^2)$，總計 **$O(n^4)$**。依 Exercise 25.3-5 省略顯式建圖，並依 Problem 25-2 為每個 $r \in R - F_R$ 維護鬆弛屬性 $r.\sigma = \min_{l\in F_L}\{l.h + r.h - w(l,r)\}$，可將單次找路降至 $O(n^2)$，總時間優化為 **$O(n^3)$**。*(原書勘誤備註：PDF p.946 證明性質 1 時將 $l$ 減 $\delta$、$r$ 加 $\delta$ 筆誤寫反；PDF p.952 將 $|V|=2n$ 誤印為 $|V|=n/2$。)*

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 25 章 *Chapter Notes*（PDF p.962）整理了匹配演算法的里程碑：Hopcroft-Karp 由 Hopcroft & Karp 提出，稀疏圖有 Madry 的 $\tilde{O}(E^{10/7})$ 演算法；Corollary 25.4 歸功於 **Berge** 且適用於一般圖，一般圖首個多項式時間演算法 $O(V^4)$ 由 **Edmonds** 提出（並開創多項式時間演算法概念），後續 Gabow & Tarjan 與 Gabow 進一步加速。匈牙利演算法基於 Kuhn 與 Munkres 的工作並致敬匈牙利數學家 **D. Kőnig** 與 **J. Egervéry**，屬早期**原始－對偶（primal-dual）演算法**（整數權重 $[0, W]$ 有 Gabow & Tarjan 及 Duan、Pettie & Su 的更快解法）。穩定婚姻則由 **Gale 與 Shapley** 首度提出。

> **原文引用（PDF p.962）**
> "Kuhn adopted the name “Hungarian algorithm” because the algorithm derived from work by the Hungarian mathematicians D. Kőnig and J. Egervéry. The algorithm is an early example of a primal-dual algorithm."

---

## 精選習題／思考題

- **★ Exercise 25.1-5 & 25.1-6**（PDF p.926–927）：證明 **Hall 定理**（二部圖有完美匹配 $\iff \forall A\subseteq L,\ |A|\le |N(A)|$），並推論 $d$-正則二部圖含 $d$ 個互斥完美匹配。
- **Exercise 25.2-3 & 25.2-5**（PDF p.935–936）：將 Gale-Shapley 改寫為多對一的 NRMP 版本；並構造非二部圖「穩定室友問題」無穩定解的反例。
- **Exercise 25.3-6 & 25.3-7**（PDF p.958）：改造匈牙利演算法處理「最小權重匹配」與 $|L| \neq |R|$ 的不對稱指派。
- **Problem 25-2**（PDF p.959–960）：維護 $r.\sigma$ 將匈牙利演算法從 $O(n^4)$ 降至 $O(n^3)$。
- **Problem 25-4**（PDF p.960–961）：證明二部圖分數匹配最大值等於整數最大匹配，並舉非二部圖反例。

---

## 我的整理：本章帶走的 4 句話

1. **增廣路徑＋對稱差是無權匹配的引擎**：$M \oplus M^*$ 分解確保「無增廣路徑 $\iff$ 最大匹配」，Hopcroft-Karp 靠一次增廣極大最短集合將時間從 $O(VE)$ 降到 $O(\sqrt{V} E)$。
2. **穩定匹配必存在但不唯一，且求婚方佔盡優勢**：Gale-Shapley 在 $O(n^2)$ 內保證產出穩定匹配，但永遠給出求婚方最優、被求婚方最差的極端解。
3. **匈牙利演算法以對偶思維消解權重**：可行頂點標記鎖定上界，將最大權重完美匹配化歸為相等子圖的無權匹配，卡關時靠 $\delta$ 重標記在不破壞現有成果下開出新邊。
4. **二部圖結構是所有簡化的基石**：從分層 BFS、穩定匹配必存在到分數匹配等於整數匹配，一旦跨出二部圖進入一般圖都會顯著變難。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.20 Elementary Graph Algorithms](ch20-elementary-graph-algorithms.md)（BFS／DFS／轉置圖）+ [Ch.24 Maximum Flow](ch24-maximum-flow.md)（24.3 最大流解二部圖匹配）→ **本章 `Ch.25 Matchings in Bipartite Graphs`** → [Ch.29 Linear Programming](ch29-linear-programming.md)（29.3 對偶性與原始－對偶法）；Problem 25-5 亦呼應 [Ch.22 Single-Source Shortest Paths](ch22-single-source-shortest-paths.md) 的三角不等式與收斂性。
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作
