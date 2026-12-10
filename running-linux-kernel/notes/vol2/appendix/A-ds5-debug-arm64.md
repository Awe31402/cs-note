# 附錄 A：使用 DS-5 調試 ARM64 Linux 核心（卷2 p.291–306）

使用 QEMU + Eclipse 雖然足以單步追蹤大多數 C 語言核心流程，但在剖析 `head.S` 開機早期彙編、觀察 `PSTATE` 或 `SCTLR_EL1` 逐位元欄位變化時，純 GDB 介面往往得一邊手動拆十六進位值、一邊狂翻數千頁的 ARMv8 手冊。ARM 官方推出的 **DS-5**（含免費的社群版 **DS-5 Community Edition**）搭配官方 **FVP（Fixed Virtual Platform）** 模擬器，直接內建系統暫存器位元解析與 ARMv8 晶片手冊，能從上電復位 `EL3:0x0` 一路單步跟進 `EL2`、`EL1`、開啟 MMU 重定位直到 `start_kernel()`。

---

## 1. 基本概念

### 1.1 DS-5 三大版本能力對照

DS-5 基於 Eclipse 二次開發，分為免費的社群版與付費的專業版／終極版（卷2 表 A.1，p.291）：

| 功能項目 | DS-5 社群版（CE） | DS-5 專業版（Pro） | DS-5 終極版（Ultimate） |
| --- | --- | --- | --- |
| **授權方式** | 免費 | 購買授權 | 購買授權 |
| **Eclipse IDE / GCC 編譯器** | 支援 | 支援 | 支援 |
| **ARM 編譯器** | 不支援 | 部分支援 | 支援 |
| **DS-5 調試器** | **僅支援裸機（Bare-metal）除錯** | 支援 | 支援 |
| **CoreSight 跟蹤** | 不支援 | 支援 | 支援 |
| **Streamline 效能分析** | 少量支援 | 支援 | 支援 |
| **FVP 平台／處理器支援** | 僅支援少量 FVP（如 Cortex-A9、基礎 ARMv8-A 模型） | 部分支援（不支援 ARMv8） | 全支援 |

> **為什麼社群版只能「裸機除錯」卻能除錯 Linux 核心？** 社群版移除了終極版的 `set os physical-address` 等 OS-aware 輔助命令，但只要掌握**手動計算物理／虛擬位址符號偏移量**的小技巧，仍能以裸機除錯器模式完整單步追蹤 ARM64 Linux 核心開機與 C 語言函式。

### 1.2 DS-5 相較於 QEMU + Eclipse 的兩大優勢

1. **系統暫存器分層與逐欄解析**（卷2 p.292–294）：Registers 視窗先分為 **AArch64 / AArch32**，下再細分 **Core**（通用暫存器）、**SIMD**、**System**（按功能分類）與 **GIC** 四大類，並將 `PSTATE`、`SCTLR_EL1` 等系統暫存器的每一個位元欄位名稱、說明與即時值直接展開。
2. **內建 ARMv8 晶片手冊**（卷2 p.294）：在軟體介面中即可即時查詢每個系統暫存器與欄位的官方定義，不必頻繁切換翻找 PDF 規格書。

### 1.3 FVP 模擬器與 `linux-system.axf`

DS-5 不使用 QEMU，而是使用 ARM 官方的 **FVP（Fixed Virtual Platform，固定虛擬平台）**。要在 FVP 上執行 Linux 核心，必須先在原始核心映像外再包一層引導程式（`boot-wrapper-aarch64`），產出 **`linux-system.axf`** 才能由 `Foundation_Platform` 載入啟動（卷2 p.294–295）。

---

## 2. 框架與檔案地圖

![DS-5 社群版＋FVP 單步除錯 ARM64 Linux 核心全階段流程](figs/A-ds5-fvp-boot-debug.png)

整個單步除錯實戰橫跨 **5 個執行階段**，核心難點在於**異常等級切換（EL3 → EL2 → EL1）** 與 **MMU 開啟前後的位址空間切換（PA → VA）**，每個交界處都必須重新對齊 `vmlinux` 符號表。

### 2.1 關鍵檔案與工具地圖

| 檔案／工具路徑 | 用途說明 |
| --- | --- |
| `ds5-ce-linux64-29rel1.tgz` / `./install.sh` | ARM 官網下載之 DS-5 社群版 Linux 安裝檔，預設裝於 `/usr/local/DS-5_CE_v5.29.1` |
| `runninglinuxkernel_5.0/build_ds5_arm64.sh` | 編譯 Linux 5.0 核心並打包 FVP 引導層的實驗腳本 |
| `boot-wrapper-aarch64/linux-system.axf` | 內含引導程式與核心映像的 FVP 可執行檔 |
| `boot-wrapper-aarch64/arch/aarch64/boot.S` | 處理器復位後在 EL3 `0x0` 執行的引導彙編入口（`_start`） |
| `/usr/local/DS-5_CE_v5.29.1/sw/models/bin/Foundation_Platform` | DS-5 隨附之 FVP 命令列模擬器執行檔 |
| `runninglinuxkernel_5.0/vmlinux` | 附完整除錯符號的 ELF64 核心檔，`.head.text` 連結於 `0xffff000010080000` |
| `arch/arm64/kernel/head.S` | ARM64 核心彙編入口（`el2_setup`、`__enable_mmu`、`__primary_switch`） |

---

## 3. 總流程（環境搭建與 5 階段單步除錯操作樹）

```
A.1 安裝與編譯 FVP 核心映像（卷2 p.291–296）
 ├── 1. 解壓 ds5-ce-linux64-29rel1.tgz → 執行 ./install.sh → 啟動 Eclipse for DS-5 CE
 ├── 2. 執行 ./build_ds5_arm64.sh 產出 boot-wrapper-aarch64/linux-system.axf
 └── 3. 以 Foundation_Platform --image linux-system.axf 驗證核心能在 FVP terminal_0 跑起，隨後關閉

A.4.1 建立 DS-5 Debug Configuration（卷2 p.296–299）
 ├── Run → Debug Configurations → 雙擊 DS-5 Debugger 新建 Linux_ds5
 ├── Connection 分頁：ARM Model → Debug ARM v8-A
 ├── Files 分頁：指定 boot-wrapper-aarch64/linux-system.axf
 ├── Debugger 分頁：勾選 Debug from entry point，Paths 填入 runninglinuxkernel_5.0 絕對路徑
 └── Apply → Debug → 停在 EL3h 位址 0x0（boot.S 的 _start）

A.4.2 除錯 EL2 彙編（物理位址階段，卷2 p.299–302）                   ★ 核心技巧
 ├── Commands 視窗設斷點：b el2:0x80080000（DRAM 0x80000000 + TEXT_OFFSET 0x80000）
 ├── 按 F8 Continue → 停在 EL2:0x80080000（此時無符號表，MMU 未開）
 ├── 算偏移量：0x80080000 - 0xffff000010080000 = -0xfffeffff90000000
 └── add-symbol-file .../vmlinux -0xfffeffff90000000 → info files 驗證 .head.text 落於 0x80080000

A.4.3 從 EL2 切換至 EL1（卷2 p.302–303）                              ★ 易踩坑
 ├── 於 arch/arm64/kernel/head.S:646（el2_setup 返回前）設斷點並 Continue
 ├── 單步 Step Source Line 執行 eret → 異常等級變為 EL1（原 EL2 符號失效！）
 ├── 在 EL1 下重載物理位址符號：add-symbol-file .../vmlinux -0xfffeffff90000000
 └── 再預載虛擬位址符號：add-symbol-file .../vmlinux（為開啟 MMU 後的重定位做準備）

A.4.4 開啟 MMU 與重定位（卷2 p.303–304）
 ├── 於 __primary_switch 設斷點，單步進 __enable_mmu 觀察 Registers 中 SCTLR_EL1.M 變化
 └── 執行 head.S:872 blr 指令 → Disassembly 正式跳轉至核心虛擬位址（0xffff00001008xxxx）

A.4.5 除錯 C 語言核心程式碼（卷2 p.304–305）
 └── Commands 視窗輸入 b start_kernel → Continue 停在 C 入口（隨後可對 _do_fork 等設斷點）
```

---

## 4. 詳細分析

### 4.1 編譯 `linux-system.axf` 與 FVP 驗證啟動

> 原文摘錄：「要在FVP平台上运行Linux内核需要对内核映像文件做一个引导程序……编译好的内核文件存放在boot-wrapper-aarch64目录下面的linux-system.axf文件中……该文件在原始的内核映像文件中加了一层引导程序。」（卷2 p.295）

```bash
# 步驟 1：使用實驗腳本編譯 Linux 5.0 核心並封裝 boot-wrapper-aarch64（卷2 p.295）
cd runninglinuxkernel_5.0
./build_ds5_arm64.sh

# 步驟 2：直接呼叫 DS-5 隨附之 FVP 模擬器驗證映像可正常開機（卷2 p.295）
cd boot-wrapper-aarch64
/usr/local/DS-5_CE_v5.29.1/sw/models/bin/Foundation_Platform --image linux-system.axf
```

執行後會同時彈出兩個視窗：**Fast Models-CLCD Foundation Platform**（關閉它即可結束模擬器）與 **FVP terminal_0**（輸出 Linux 核心開機日誌）。確認可順利啟動後先關閉 FVP，避免與後續 DS-5 Debugger 啟動的 FVP 實例衝突。

### 4.2 Debug Configurations 與 EL3 入口停駐

> 原文摘錄：「在Debug Control窗口里可以看到我们刚才创建的连接——Linux_ds5，现在连接的状态是connected。处理器的型号为ARMv8-A。现在处理器运行的状态是stopped （EL3h）。这说明现在处理器停在断点上，并且处理器运行在EL3。」（卷2 p.298）

完成 Connection（`Debug ARM v8-A`）、Files（`linux-system.axf`）與 Debugger（`Debug from entry point` + 原始碼根目錄 `runninglinuxkernel_5.0`）三項設定並按下 Debug 後，DS-5 會自動拉起 FVP 並停在 `EL3:0x0`——即 `boot-wrapper-aarch64/arch/aarch64/boot.S` 的 `_start` 函式。這正是 ARMv8 上電復位後的最高異常等級起點。

### 4.3 EL2 彙編除錯：`add-symbol-file` 負偏移量技巧

> 原文摘錄：「在DS-5终极版（Ultimate）中可以使用set os physical-address 0x80080000命令来设置物理地址，但是在DS-5社区版中这个功能被删除了。为此，我们需要使用小技巧来解决这个问题……计算偏移量的方式如下。0x80080000− 0xffff000010080000 = −0xfffeffff90000000」（卷2 p.301）

FVP 平台實體記憶體起點為 `0x80000000`，加上 ARM64 核心預留偏移 `TEXT_OFFSET = 0x80000`，故核心真正入口物理位址為 **`0x80080000`**。但透過 `aarch64-linux-gnu-readelf -S vmlinux` 可見 `.head.text` 的連結虛擬位址為 **`0xffff000010080000`**。注意 DS-5 與 GDB 的 `add-symbol-file` 第二參數語義完全不同（卷2 p.301）：

| 除錯器 | 命令格式 | 第二參數意義 |
| --- | --- | --- |
| **DS-5** | `add-symbol-file filename [offset]` | 相對於 ELF 連結位址的**偏移量（可為負數）** |
| **GDB** | `add-symbol-file filename [textaddress]` | 檔案映像即將載入的**目標絕對位址** |

```bash
# 1. 在 EL3 時先於核心實體入口設 EL2 斷點，按 F8 Continue 停在 0x80080000（卷2 p.300）
b el2:0x80080000

# 2. 用負偏移將 vmlinux 各區段符號平移到實體位址（卷2 p.301）
add-symbol-file /home/rlk/rlk_basic/runninglinuxkernel_5.0/vmlinux -0xfffeffff90000000

# 3. 驗證 .head.text / .text / .rodata 已全數對應到 0x8008xxxx 實體位址（卷2 p.301）
info files
# Entry point: EL2N:0x0000000080080000.
# EL2N:0x0000000080080000 - EL2N:0x0000000080080FFF is .head.text
# EL2N:0x0000000080081000 - EL2N:0x0000000081646137 is .text
```

重載完畢後，程式碼視窗就會立刻將 `0x80080000` 對應回 `arch/arm64/kernel/head.S` 的原始彙編行。

### 4.4 `el2_setup` 切換至 EL1 與雙重符號重載

> 原文摘錄：「当执行完eret指令之后，处理器的异常等级变成了EL1。由于刚才加载的符号表基于EL2，因此代码窗口无法正确显示代码。解决办法是在EL1 下重新加载 vmlinux 的符号表……由于接下来的汇编代码会打开MMU并且重定位到内核空间的虚拟地址上，因此我们需要再一次加载vmlinux符号表」（卷2 p.303）

```bash
# 1. 在 head.S 第 646 行（el2_setup 的 eret 前）設斷點（卷2 p.302）
break -p "/home/rlk/rlk_basic/runninglinuxkernel_5.0/arch/arm64/kernel/head.S":646
# Breakpoint 3.1 at EL2N:0x0000000081641178 on file head.S, line 646

# 2. Continue 停住後，按 Step Source Line 執行 eret 落入 EL1
# 3. 在 EL1 下重新載入實體位址符號（供開 MMU 前的 head.S 單步使用，卷2 p.303）
add-symbol-file /home/rlk/rlk_basic/runninglinuxkernel_5.0/vmlinux -0xfffeffff90000000

# 4. 再補載一次不帶偏移的原始連結位址符號（供開 MMU 並重定位後自動無縫接軌，卷2 p.303）
add-symbol-file /home/rlk/rlk_basic/runninglinuxkernel_5.0/vmlinux
```

這一步是整篇附錄最容易卡住的細節：DS-5 會把符號表綁定在載入當下的異常等級位址空間（例如 `EL2N:` vs `EL1N:`），因此跨越 `eret` 之後一定要在 EL1 重載一次；而連下兩條 `add-symbol-file`（一帶負偏移、一不帶偏移）即可同時覆蓋開 MMU 前（PA）與開 MMU 後（VA）的 `head.S` 程式碼。

### 4.5 開啟 MMU、重定位與進入 `start_kernel()`

> 原文摘錄：「当程序运行到第871行的断点时，通过查看Disassembly窗口可知当前运行在物理地址上，当执行完第872行的blr指令之后，程序实现了重定位功能，即程序跳转到链接地址上了。」（卷2 p.304）

```bash
# 1. 在 __primary_switch 設斷點，單步進入 __enable_mmu 觀察 Registers -> System -> SCTLR_EL1.M（0 -> 1）
# 2. 跨過 head.S:872 的 blr 指令，於 Disassembly 視窗確認 PC 跳轉至 0xffff00001008xxxx 虛擬位址
# 3. 對 C 語言入口或任何核心函式設斷點並 Continue（卷2 p.304–305）
b start_kernel
# 後續同樣可直接對 _do_fork 等核心函式下斷點
```

---

## 5. 名詞表

| 術語 | 說明 |
| --- | --- |
| **DS-5（Development Studio 5）** | ARM 官方基於 Eclipse 打造的硬體／模擬器整合除錯環境，分為社群版、專業版與終極版 |
| **FVP（Fixed Virtual Platform）** | ARM 官方固定虛擬平台模擬器（命令列執行檔為 `Foundation_Platform`），取代 QEMU 模擬 ARMv8 晶片 |
| **`linux-system.axf`** | 由 `build_ds5_arm64.sh` 產出，在核心映像外包覆 `boot-wrapper-aarch64` 引導層的 FVP 映像檔 |
| **`TEXT_OFFSET`** | ARM64 Linux 核心映像相對於實體 DRAM 起點（`0x80000000`）的固定偏移 `0x80000` |
| **`add-symbol-file`（DS-5 語義）** | DS-5 載入 ELF 符號表的命令，第二參數為**相對連結位址的偏移量**（社群版藉此繞過缺少 `set os physical-address` 的限制） |

---

## 6. 重點整理

1. **DS-5 的殺手級優勢是硬體可視化**：系統暫存器（`PSTATE`、`SCTLR_EL1`、GIC 等）逐位元自動解析，且直接內建 ARMv8 晶片手冊，對學習 ARM64 開機與系統暫存器效率遠勝純 GDB。
2. **FVP 跑核心必備引導殼**：須用 `build_ds5_arm64.sh` 編出 `boot-wrapper-aarch64/linux-system.axf`，復位後會先在 `EL3:0x0` 執行 `boot.S` 的 `_start`，再切到 `EL2:0x80080000` 進入核心。
3. **社群版少了一個命令，靠負偏移量完美補齊**：俗話說「**沒開 MMU 先把符號拉回物理地，過了 `eret` 換級再補載**」——透過 `add-symbol-file vmlinux -0xfffeffff90000000` 把 `.head.text` 從 `0xffff000010080000` 平移回 `0x80080000`。
4. **兩道必重載符號的關卡**：一是 `el2_setup` 執行 `eret` 從 EL2 進 EL1 時（異常等級位址空間切換）；二是 `__enable_mmu` 開啟 `SCTLR_EL1.M` 並經 `blr` 重定位到虛擬位址前，須再補載一次不帶偏移的 `vmlinux`。

> **原書勘誤筆記**：卷2 p.291 啟動選單文字誤印版本號 `v5.19.1`（p.295 預設安裝路徑實為 `v5.29.1`）；p.294 圖 A.6 標題將 `SCTLR_EL1` 誤拼為 `SCTRL_EL1`；p.304 圖 A.29 標題將 `__primary_switch` 漏印一條底線作 `_primary_switch`。

**所以呢？** 學會用 DS-5 精準單步觀察 `head.S`、系統暫存器與 MMU 切換後，搭配 [卷1 2.6 Linux 核心彙編程式碼分析](../../vol1/ch02/2.6-linux-kernel-assembly.md) 閱讀能把開機每一條彙編指令都親眼驗證；接著在 [附錄 B：ARM64 中的獨占訪問指令](B-arm64-exclusive-access.md) 中，我們會深入硬體內部看為什麼連硬體仿真器都無法單步拆開 `ldxr`/`stxr` 原子指令對。
