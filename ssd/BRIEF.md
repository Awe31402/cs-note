# 任務說明：Modern SSDs（ETH Zürich P&S，Spring 2023）隨堂筆記

> 建立：2026-12-31。格式照 `/home/awe/disk/math-note/wavelet/`；通用規則在 `/home/awe/disk/math-note/.claude/skills/lecture-notes/`（`SKILL.md`、`TEMPLATE.md`）。

## 範圍

- 課：**Understanding and Designing Modern NAND Flash-Based SSDs**（P&S Modern SSDs），ETH Zürich，2023 春，Prof. Onur Mutlu、Dr. Mohammad Sadrosadati 等。
- 播放清單：<https://www.youtube.com/playlist?list=PL5Q2soXY2Zi_8qOM5Icpp8hB2SHtm4z57>，共 **10** 部（清單在 `_work/videos.txt`）。
- 課程網頁：<https://safari.ethz.ch/projects_and_seminars/spring2023/doku.php?id=modern_ssds>
- 一部影片 = 一份筆記，檔名 `NN-<英文主題>.md`。

### 投影片對照

下表省略共同檔名前綴 `pns_modern_ssds_spring2023_`（標 * 的是完整檔名）。投影片檔名的「第 N 次聚會」比影片的 Lecture 編號多 1。第 02 集以後是依檔名與標題對的，做到該集時再核對。

| 集 | 投影片（`講義/`） | 頁數 | 備註 |
|---|---|---|---|
| 01 | `2nd_before_meeting.pdf` | 56 | 本集只講到 p. 24 |
| 02 | `3rd_after_meeting.pdf` | 51 | |
| 03 | `4th_after_meeting.pdf` | 56 | |
| 04 | `flash_cosmos_pns_modern_ssd_21_apr_2023.pdf`* | 94 | |
| 05 | `genstore_pands-ssd-talk.pdf`* | 66 | |
| 06 | `intro_to_mqsim.pdf` | 35 | |
| 07 | `8th_after_meeting.pdf` | 83 | |
| 08 | `m8a`～`m8d_before_meeting.pdf` | 9＋33＋35＋40 | 四份 |
| 09 | `9th_after_meeting.pdf` | 37 | FLIN |
| 10 | `m10_before_meeting.pdf` | 306 | 影片 3 小時 40 分 |

`1st_after_meeting.pdf`（24 頁）是課程介紹，那次聚會不在播放清單裡。

## 1. Purpose（用途）

自學、複習用。看完筆記就懂這一集，不用重看影片。重點是**為什麼這樣設計**、機制的步驟、數字怎麼算出來。

## 2. Situation（背景）

- **英文授課**，筆記用繁體中文，術語第一次出現附英文。
- **逐字稿**：YouTube 英文自動字幕（`_work/scripts/fetch.sh` 抓，`json3_to_txt.py` 轉成每 30 秒一段的 `_work/txt/NN.txt`）。
- 自動字幕常聽錯術語（例：NAND flash → non slash／net flash／name selection；SSD → assist／SSC；plane → playing）→ 依投影片修正，開頭統一聲明。
- **讀者**：懂基本電腦架構與作業系統，沒學過 SSD 內部。

## 3. Inputs（資料）

1. 主要：該集逐字稿，骨架照影片順序。
2. 次要：對應投影片，標 `【講義補充】`，引用寫檔名＋頁碼。
3. 不用網路上其他筆記或文章。查不到寫「待補」。來源衝突兩邊都寫。

## 4. Limits（不能做）

- 只寫該集講到的；投影片有、課堂沒講的只寫一行說明。
- `【Q&A】` 只寫逐字稿裡真的有的提問。
- 數學語法照 `lecture-notes` skill 的 Typst 相容規則。
- 適時畫示意圖：`figs/epNN-*.svg` 轉成同名 `.png`，筆記連 `.png`；產生腳本 `figs/gen_epNN.py` 一起留著。
- `講義/`、`_work/` 不進 git（`.gitignore`）。沒問過不 commit、不 push。

## 5. Done-when（完成條件）

- 第 01 集先交大綱 → 使用者 OK 才寫全文，當樣品 → 樣品 OK 才做後面 9 集。
- 結構照 `TEMPLATE.md`；每集做完更新 `PROGRESS.md`。10 集都完成 = 任務完成。
