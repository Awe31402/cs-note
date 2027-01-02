# Engineering Secure Devices 讀書筆記

《*Engineering Secure Devices: A Practical Guide for Embedded System Architects and Developers*》（Dominik Merli，No Starch Press，2024）的中文重點筆記。教你從流程、密碼學、開機、更新，一路做到一台安全的嵌入式 Linux 裝置。書的實驗板是 STM32MP157F。

每篇都用很短的白話寫，最後會對照手上的板子（MediaTek Genio 720）：書這樣做，我們的板子現在怎樣。

> 目前進度：**38 / 38 篇**（全部完成）。

> 舊的單檔版 `reading-notes.md` 已在 2027-01-02 刪掉（git 歷史還找得到），不要引用它：用程式檢查 49 句「原文引用」，46 句在書裡找不到、或頁碼不對。這次是照書重新寫的，不是從舊檔改的。

---

## 怎麼讀

| 你想做什麼 | 從哪裡開始 |
| --- | --- |
| 先懂為什麼要做安全流程 | [1.1](notes/ch01/1.1-guidelines-people.md) → [1.4](notes/ch01/1.4-vulnerability-response.md) |
| 搞懂加密、雜湊、簽章 | [2.1](notes/ch02/2.1-symmetric.md) → [2.3](notes/ch02/2.3-asymmetric.md) |
| 知道亂數為什麼重要 | [3.1](notes/ch03/3.1-randomness-trng-prng.md) → [3.3](notes/ch03/3.3-quick-check.md) |
| 選演算法、看硬體加速快不快 | [4.1](notes/ch04/4.1-choosing-and-aes.md) → [4.3](notes/ch04/4.3-case-performance.md) |
| 把祕密存好（LUKS） | [5.1](notes/ch05/5.1-dilemma-and-filesystems.md) → [5.3](notes/ch05/5.3-case-luks.md) |
| 給每台裝置一張身分證 | [6.1](notes/ch06/6.1-identity-authentication.md) → [6.3](notes/ch06/6.3-case-csr-rsa.md) |
| 設定 TLS／MQTT | [7.1](notes/ch07/7.1-tls.md) → [7.3](notes/ch07/7.3-without-tls-redundancy.md) |
| 做 Secure Boot | [8.1](notes/ch08/8.1-secure-boot-concepts.md) → [8.4](notes/ch08/8.4-beyond-boot.md) |
| 做安全更新（SWUpdate） | [9.1](notes/ch09/9.1-update-requirements.md) → [9.3](notes/ch09/9.3-case-swupdate.md) |
| 被網路灌爆也不當機 | [10.1](notes/ch10/10.1-stress-essential-functions.md) → [10.3](notes/ch10/10.3-case-latency.md) |
| 限制程式權限（DAC、AppArmor） | [11.1](notes/ch11/11.1-threats-and-dac.md) → [11.3](notes/ch11/11.3-mac-apparmor.md) |
| 記 log、抓怪事 | [12.1](notes/ch12/12.1-what-to-monitor.md) → [12.3](notes/ch12/12.3-case-journald-auditd.md) |

另一本相關的書：[Secure Boot Encryption with Linux](../secure-boot/README.md)。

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

> 頁碼是書上印的頁碼（PDF 頁＝書本頁＋1）。

### Chapter 1: Secure Development Process

- [1.1 規範、負責人、訓練：安全流程靠人撐](notes/ch01/1.1-guidelines-people.md)（p.34–39）
- [1.2 資產、攻擊者、風險：先知道要保護什麼](notes/ch01/1.2-assets-threats-risks.md)（p.39–53）
- [1.3 架構、實作、測試：把錯誤往左邊抓](notes/ch01/1.3-architecture-implementation-testing.md)（p.54–63）
- [1.4 漏洞監控與回應：出事之前先想好怎麼接](notes/ch01/1.4-vulnerability-response.md)（p.63–68）

### Chapter 2: Cryptography

- [2.1 對稱加密：金鑰要保密，演算法不用](notes/ch02/2.1-symmetric.md)（p.69–81）
- [2.2 雜湊、MAC、AEAD：加密擋不住竄改](notes/ch02/2.2-hash-mac-aead.md)（p.81–88）
- [2.3 非對稱加密：RSA、DH、ECC](notes/ch02/2.3-asymmetric.md)（p.88–100）

### Chapter 3: Random Number Generators

- [3.1 亂數從哪來：TRNG 和 PRNG](notes/ch03/3.1-randomness-trng-prng.md)（p.102–111）
- [3.2 從硬體到 Python：每一層都可能出錯](notes/ch03/3.2-hw-to-python.md)（p.111–118）
- [3.3 快速檢查：畫直方圖、拿去壓縮](notes/ch03/3.3-quick-check.md)（p.118–124）

### Chapter 4: Cryptographic Implementations

- [4.1 選加密函式庫，和 AES 的取捨](notes/ch04/4.1-choosing-and-aes.md)（p.125–132）
- [4.2 RSA 和 ECDSA 的速度從哪來](notes/ch04/4.2-rsa-ecdsa.md)（p.132–134）
- [4.3 實測：硬體加速不一定比較快](notes/ch04/4.3-case-performance.md)（p.134–144）

### Chapter 5: Confidential Data Storage and Secure Memory

- [5.1 祕密的兩難，和三種檔案加密](notes/ch05/5.1-dilemma-and-filesystems.md)（p.145–151）
- [5.2 金鑰放哪：安全晶片、OTP、混淆、密碼雜湊](notes/ch05/5.2-secure-memory-passwords.md)（p.151–157、163–164）
- [5.3 實作：用 LUKS 容器保護檔案](notes/ch05/5.3-case-luks.md)（p.157–165）

### Chapter 6: Secure Device Identity

- [6.1 說自己是誰，和證明自己是誰](notes/ch06/6.1-identity-authentication.md)（p.166–175）
- [6.2 身分的一生：產生、配置、使用、報廢](notes/ch06/6.2-lifecycle.md)（p.176–180）
- [6.3 實作：做一張裝置憑證，量 RSA 產生時間](notes/ch06/6.3-case-csr-rsa.md)（p.181–191）

### Chapter 7: Secure Communication

- [7.1 TLS：預設就用 1.3](notes/ch07/7.1-tls.md)（p.192–202）
- [7.2 實作：安全的 MQTT，設完還要掃](notes/ch07/7.2-case-mqtt.md)（p.202–210）
- [7.3 不能用 TLS 時，和線斷掉時](notes/ch07/7.3-without-tls-redundancy.md)（p.210–213）

### Chapter 8: Secure Boot and System Integrity

- [8.1 安全開機：一棒驗一棒](notes/ch08/8.1-secure-boot-concepts.md)（p.215–223）
- [8.2 真的要開：金鑰、工廠、授權](notes/ch08/8.2-implementing-and-license.md)（p.223–227）
- [8.3 實作：STM32MP1 的安全開機，對照本板](notes/ch08/8.3-case-stm32mp1.md)（p.227–235）
- [8.4 開機之後：模組、檔案系統、低成本做法](notes/ch08/8.4-beyond-boot.md)（p.235–239）

### Chapter 9: Secure Firmware Update

- [9.1 更新：一定要有，而且要安全](notes/ch09/9.1-update-requirements.md)（p.240–246）
- [9.2 更新包格式、分區、bootloader](notes/ch09/9.2-formats-partitioning.md)（p.246–256）
- [9.3 實作：SWUpdate 加 A/B](notes/ch09/9.3-case-swupdate.md)（p.256–268）

### Chapter 10: Robust Device Architecture

- [10.1 被灌爆時，什麼一定要活著？](notes/ch10/10.1-stress-essential-functions.md)（p.269–276）
- [10.2 怎麼不被灌爆：硬體、OS、應用程式](notes/ch10/10.2-prevention-strategies.md)（p.276–285）
- [10.3 實作：灌封包，量延遲](notes/ch10/10.3-case-latency.md)（p.285–292）

### Chapter 11: Access Control and Management

- [11.1 誰能做什麼：把傷害關在小房間](notes/ch11/11.1-threats-and-dac.md)（p.293–303）
- [11.2 實作：Yocto 建帳號、鎖 SSH](notes/ch11/11.2-case-yocto-ssh.md)（p.304–309）
- [11.3 連 root 也管得住：MAC 和 AppArmor](notes/ch11/11.3-mac-apparmor.md)（p.309–322）

### Chapter 12: System Monitoring

- [12.1 監控：為什麼看、看什麼](notes/ch12/12.1-what-to-monitor.md)（p.323–330）
- [12.2 設計監控：資源少，還要防人動手腳](notes/ch12/12.2-monitoring-scheme.md)（p.330–335）
- [12.3 實作：journald、auditd、syslog](notes/ch12/12.3-case-journald-auditd.md)（p.335–342）
