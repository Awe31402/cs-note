# 附錄 B 開機參數會出賣你

> 原書 p.217–236（Appendix B: Securing Secrets Across Booting Stages）
> 涵蓋小節：章首／B.1 Fixing the Kernel Command line／B.2 Embedding Secrets in the Kernel

每一棒都有簽章，看起來很完美。但 U-Boot 傳給 kernel 的**參數沒有簽章**。改一個字，就能拿到金鑰。

---

## 1. 基本概念

- **U-Boot environment**：U-Boot 的變數，存在儲存裝置上，通常沒簽章也沒加密。
- **`init=`**：真的 rootfs 裡，第一個要跑的程式。
- **`rdinit=`**：**initramfs** 裡，第一個要跑的程式。
- **`.ko`**：kernel 模組檔。

---

## 2. 框架與元件地圖

![攻擊流程](figs/B-rdinit.png)

### 2.1 元件地圖

```text
fw_printenv / fw_setenv     ---- 從 Linux 看／改 U-Boot 變數
init/main.c rdinit_setup()  ---- 處理 rdinit= 的地方
key_injector.ko             ---- 作者的示範模組，把金鑰放進 keyring
nm、objdump                 ---- 拿來拆 .ko 找金鑰
```

---

## 3. 總流程

入口：攻擊者從網路拿到 root，或摸得到序列埠。

```text
攻擊->
    改 kernelargs，加 rdinit=/bin/sh     ## 1、
    重開，在序列埠拿到 initramfs 的 shell
    cat /etc/rootfs.key                  ## 2、全部裝置共用的那把！
防守->
    讓 rdinit= 失效                      ## 3、（重點關注）
    金鑰不放檔案，放 kernel 裡           ## 4、
```

---

## 4. 詳細分析

### 4.1 為什麼很嚴重（p.218、223–224）

被偷的是 `rootfs.key`，也就是**更新包金鑰**，每台都一樣。偷一台等於偷全部。

書提到一個巧合：BusyBox 的 `/bin/sh` 當第一個程式時會出錯，剛好擋住。但攻擊者只要找得到別的 script 就能繞過。

### 4.2 防守一：關掉 `rdinit=`（p.224–225，重點關注）

改 kernel 的 `rdinit_setup()`，讓它不理這個參數。`init=` 也可以一起關。

### 4.3 防守二：金鑰放 kernel（p.226–236）

作者寫了一個模組，開機時用 `key_create_or_update()` 放一把 `logon` 金鑰，這樣 initramfs 裡就沒有金鑰檔。

但如果做成 `.ko` 檔，反而更糟：

> "the embedded secret can be easily extracted from the .ko file" — p.226

`nm` 找到 `key_payload` 的位置，`objdump` 印出來，32 個 byte 就在那裡（p.235–236）。所以一定要**編進 kernel**，而且 kernel 要加密。作者也提醒，正式產品不該把金鑰寫在程式碼裡。

---

## 5. 本板對照（Genio 720）

| 項目 | 本板 | 證據 |
| --- | --- | --- |
| U-Boot 變數能改嗎 | 能，平常在 UFS LU1 | `gap-table.md` GB.1 |
| 改了會傳給 kernel 嗎 | **會**，`boot.script` 會接上原本的 `bootargs` | `gap-table.md` GB.2 |
| 一般使用者看得到參數嗎 | 看得到 `/proc/cmdline` | `experiments-results.md` E5 |
| 鎖住參數的設定 | `CMDLINE_FORCE` 沒開 | `gap-table.md` GB.3 |
| 開了 `secure-boot` 之後 | 變數不存檔了（`ENV_IS_NOWHERE`），但 **console 還能打指令** | `yocto-notes/verified-boot-notes/vb-brief.md` |

`gap-table.md`、`experiments-results.md` 在 `yocto-notes/secure-devices-notes/`。

本板實測過更直接的洞：在 U-Boot 打 `setenv verify n`，被改過的 kernel 就照跑。所以 console 一定要關。

---

## 6. 重點整理

- 程式有簽章，**參數沒有**，這就是洞。
- 關掉 `rdinit=`、`init=`。
- 金鑰不要放檔案，更不要放 `.ko`。
- 共用金鑰外洩，全部裝置一起倒。
- 最好的答案還是第 1 章：讓**硬體**保管金鑰。
- 一句話：**「保全很盡責，可是紙條上寫什麼他都照做。」**
- **所以呢**：全書看完了，回 [目錄](../../README.md)。
