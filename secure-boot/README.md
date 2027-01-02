# Secure Boot Encryption with Linux 讀書筆記

《*Secure Boot Encryption with Linux: Implementation for Embedded Developers*》（Rodolfo Giometti，Apress，2026）的中文重點筆記。教你把 rootfs 加密、把開機每一棒簽章，還有工廠生產和更新怎麼做。書的實驗板是 NXP i.MX 和 ST STM32MP1。

每篇都用很短的白話寫，最後會對照手上的板子（MediaTek Genio 720）：書這樣做，我們的板子現在怎樣。

> 目前進度：**20 / 20 篇**（全部完成）。

> 舊的單檔版 `reading-notes.md` 已在 2027-01-02 刪掉（git 歷史還找得到），不要引用它：用程式檢查 51 句「原文引用」，47 句在書裡找不到、或頁碼不對。這次是照書重新寫的，不是從舊檔改的。

---

## 怎麼讀

| 你想做什麼 | 從哪裡開始 |
| --- | --- |
| 分清楚簽章和加密 | [1.1](notes/ch01/1.1-signature-vs-encryption.md) |
| 把金鑰藏在 kernel | [1.3.1](notes/ch01/1.3.1-plain-keys.md) → [1.3.3](notes/ch01/1.3.3-vendor-keys.md) |
| 加密檔案或整個分區 | [1.4.1](notes/ch01/1.4.1-filesystem-encryption.md) → [1.4.2](notes/ch01/1.4.2-block-encryption.md) |
| 懂 Secure Boot 管什麼、不管什麼 | [2.1](notes/ch02/2.1-chain-of-trust.md) → [2.2](notes/ch02/2.2-boot-sequence.md) |
| 想工廠生產和更新流程 | [2.3](notes/ch02/2.3-factory-production.md) → [2.4](notes/ch02/2.4-system-update.md) |
| 做「有原廠備份」的系統 | [3.1.1](notes/ch03/3.1.1-rescue-normal-boot.md) → [3.1.3](notes/ch03/3.1.3-rescue-system-update.md) |
| 做 A/B 雙系統 | [3.2.1](notes/ch03/3.2.1-ab-boot.md) → [3.2.3](notes/ch03/3.2.3-ab-update.md) |
| 燒金鑰、處理 GPLv3 | [4.1](notes/ch04/4.1-generating-keys.md) → [4.2](notes/ch04/4.2-licensing.md) |
| 防拆機、防偷改開機參數 | [A](notes/appA/A-tamper-detection.md) → [B](notes/appB/B-secrets-across-stages.md) |

另一本相關的書：[Engineering Secure Devices](../engineering-secure-devices/README.md)。

---

## 筆記長什麼樣

| 區塊 | 內容 |
| --- | --- |
| **開頭** | 為什麼要學這個，不做會怎樣 |
| **1. 基本概念** | 名詞白話解釋 |
| **2. 框架與元件地圖** | 一張自己畫的圖，加上「誰管什麼」 |
| **3. 總流程** | 有編號的步驟，標出最重要的一步 |
| **4. 詳細分析** | 一步一步講，附頁碼和英文原文 |
| **5. 本板對照** | 書跟 Genio 720 的差別，附證據在哪 |
| **6. 重點整理** | 幾句話收尾，加一句俗話，再接下一篇 |
| **7. 本章收尾** | 只有每章最後一篇有：作者的總結 |

完整規則在 [`notes/BRIEF.md`](notes/BRIEF.md)。

檢查引用、頁碼、連結有沒有錯：

```bash
python3 scripts/check_notes.py <書的 PDF>
```

---

# 目錄

> 頁碼是書上印的頁碼（書上印的頁碼跟 PDF 頁差 16～20 頁，每章不一定一樣；筆記寫的是書上印的）。

### Chapter 1: Linux Cryptography

- [1.1 簽章金鑰和加密金鑰](notes/ch01/1.1-signature-vs-encryption.md)（p.1–5）
- [1.2 Linux Crypto API：請 kernel 幫你加密](notes/ch01/1.2-crypto-api.md)（p.5–18）
- [1.3.1 Keyring 和明文金鑰：`user` 跟 `logon`](notes/ch01/1.3.1-plain-keys.md)（p.18–31）
- [1.3.2 封裝金鑰：`trusted` 和 `encrypted`](notes/ch01/1.3.2-sealed-keys.md)（p.31–41）
- [1.3.3 廠商金鑰：明文不出硬體](notes/ch01/1.3.3-vendor-keys.md)（p.41–47）
- [1.4.1 檔案系統層加密：只鎖某個資料夾](notes/ch01/1.4.1-filesystem-encryption.md)（p.47–63）
- [1.4.2 區塊層加密：dm-crypt 鎖整個分區](notes/ch01/1.4.2-block-encryption.md)（p.63–75）

### Chapter 2: What Secure Boot Is (and What It Is NOT)

- [2.1 Secure Boot 是什麼、不是什麼](notes/ch02/2.1-chain-of-trust.md)（p.77–81）
- [2.2 開機順序，和 `switch_root`](notes/ch02/2.2-boot-sequence.md)（p.82–96）
- [2.3 工廠怎麼做第一台（Factory-Reset）](notes/ch02/2.3-factory-production.md)（p.97–105）
- [2.4 更新系統：兩把金鑰別搞混](notes/ch02/2.4-system-update.md)（p.105–107）

### Chapter 3: Real Implementations

- [3.1.1 Rescue 架構和正常開機](notes/ch03/3.1.1-rescue-normal-boot.md)（p.109–128）
- [3.1.2 Rescue：還原原廠](notes/ch03/3.1.2-rescue-factory-reset.md)（p.116–118、128–143）
- [3.1.3 Rescue：更新系統](notes/ch03/3.1.3-rescue-system-update.md)（p.143–160）
- [3.2.1 A/B 架構：正常開機和第一次安裝](notes/ch03/3.2.1-ab-boot.md)（p.161–181）
- [3.2.3 A/B：不停機更新](notes/ch03/3.2.3-ab-update.md)（p.181–189）

### Chapter 4: Final Considerations

- [4.1 產生金鑰：全燒 fuse，或只燒一半](notes/ch04/4.1-generating-keys.md)（p.191–201）
- [4.2 GPLv3：鎖住使用者可以嗎？](notes/ch04/4.2-licensing.md)（p.201–204）

### Appendix A: Notes on Tamper Detection

- [附錄 A 防拆偵測](notes/appA/A-tamper-detection.md)（p.205–215）

### Appendix B: Securing Secrets Across Booting Stages

- [附錄 B 開機參數會出賣你](notes/appB/B-secrets-across-stages.md)（p.217–236）
