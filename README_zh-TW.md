# NCHU EatNow 興大美食地圖

**找美食、省時間、馬上吃。**

給國立中興大學（台中）學生使用的中英雙語餐廳查詢系統，幫你回答一個問題：**今天吃什麼？**

**🌐 線上網站：** https://YOUR-ACCOUNT.github.io/nchu-eatnow/
（用手機直接打開就能用，不用安裝）

[English](README.md)

---

## 功能

- 收錄 **169 間**餐廳，分成三個區域：興大周邊、忠孝路夜市、興大校內
- 顯示**現在有沒有營業**、價格範圍和每週營業時間
- **隨機推薦**：不知道吃什麼，按一下幫你決定
- 可依區域、類型、價位篩選
- 中文／English 雙語介面
- 支援手機版與深色模式

專案有兩個版本，**共用同一份 CSV 資料**：

| 版本 | 技術 | 用途 |
|---|---|---|
| 網站 | HTML + JavaScript（靜態，GitHub Pages） | 手機或電腦日常使用 |
| 終端機程式 | C++17 | 查詢、推薦、收藏、營業時間判斷、自動測試 |

## 使用網站

打開上面的連結，或掃簡報上的 QR Code。按 **🎲 隨機推薦** 抽一間店，或用篩選縮小範圍。點進店家可看地址、電話和每週營業時間。

## 執行 C++ 版

需要支援 C++17 的編譯器（GCC 或 MinGW）。執行程式**不需要** Python。

    make                      # 或：g++ -std=c++17 -O2 -Wall -Wextra *.cpp -o eatnow
    ./eatnow --zh             # 繁體中文
    ./eatnow --en             # 英文
    ./eatnow --test           # 執行 63 項內建自動測試
    ./eatnow --plain          # 關閉顏色

Windows 可用 Code::Blocks 開啟 `eatnow.cbp` 編譯，再雙擊 `Start_Chinese.bat`（中文）或 `Start_English.bat`（英文）。

## 檔案說明

| 檔案 | 用途 |
|---|---|
| main.cpp | 啟動與主選單 |
| features.* | 查詢精靈、結果表格、詳細資料、隨機推薦 |
| query.* | 篩選與排序邏輯（有自動測試） |
| profile.* | 收藏、排除名單、語言偏好 |
| language.* | 中英文顯示文字 |
| ui.* | 終端機輸入輸出 |
| data.* / schedule.* / util.* | CSV 讀取、營業時間判斷、小工具 |
| selftest.* | 自動測試 |
| data/ | restaurants.csv、hours.csv |
| docs/ | 網站（由 GitHub Pages 發佈） |
| tools/ | clean_data.py、export_web.py、index_template.html |
| reports/ | 資料品質報告 |
| original_data/ | 原始資料備份 |
| legacy/ | 舊版 1.0 介面程式（不參與編譯） |

## 關於資料（請務必閱讀）

餐廳資料來自公開網路來源（報導、部落格、美食網站），經我們整理清理。**沒有經過電話或現場確認。** 營業時間、價格甚至位置都可能改變，出發前請向店家確認。網站首頁也有這項提醒。

目前狀態（2026 年 12 月）：

| | 數量 |
|---|---|
| 餐廳 | 169 |
| 營業時間紀錄 | 1,401 |
| 標記為已確認 | 32（30 間沿用原始資料，2 間由官方來源確認） |
| 標記為需核對 | 39 |
| 已用網路來源查核並有日期 | 29（僅網路查核，非電話或現場） |

我們怎麼處理「確認」：

- `verified = 1` 只在**官方來源**（店家官網、學校廠商表）支持資料時才使用。
- `last_verified` 只填真的查過的日期，`verification_method` 說明查證方式（例如「網路資料查核，非電話／現場確認」）。
- 來源互相矛盾時，保留原值、標記 `review_required`，並把各來源記在 `internal_note`（使用者看不到）。
- **不會**因為網路搜尋不到就刪除店家，因為小店和攤位常常沒有網路資料。

常用 CSV 欄位：`note` / `note_en`（公開備註）、`internal_note`（維護紀錄）、`last_verified`、`verification_method`、`review_required`。

英文店名可能是描述性翻譯，不一定是店家正式名稱。

## 更新餐廳資料

1. 編輯 `data/restaurants.csv` 和 `data/hours.csv`，存成 **CSV UTF-8**。
   - 新店使用下一個編號（R170、R171……）。
   - `area` 和 `food_type` 必須和現有值完全一致。
   - `hours.csv` 格式：`restaurant_id,weekday,open,close`（weekday 1 = 週一，7 = 週日）。
2. **C++ 程式**：重新執行即可讀到新資料。
3. **網站**：重新產生網站檔案，再推上 GitHub：

        py tools/export_web.py

   這會重寫 `docs/index.html` 和 `docs/restaurants.json`。**只上傳 CSV 不會更新網站。**

> ⚠️ `py tools/clean_data.py` 會改寫 `data/restaurants.csv` 並重新計算需核對標記。執行前請先備份 `data/`，否則可能覆蓋手動填寫的查證結果。

## 部署到 GitHub Pages

把專案推上 GitHub，到 **Settings → Pages**，選 `main` 分支和 `/docs` 資料夾。一兩分鐘後網站會出現在 `https://YOUR-ACCOUNT.github.io/REPOSITORY-NAME/`。

## 測試

`./eatnow --test` 會執行 63 項自動測試，涵蓋查詢邏輯、營業時間判斷和資料讀取。

## 已知限制

- 資料來自網路，可能已過時，大部分餐廳沒有直接確認過。
- 仍有店家待確認：兩組重複電話（R026/R097、R031/R037，R030/R038 已解決），R013 可能已歇業或更名。詳見 `reports/verification_todo.csv`。
- C++ 程式的排除名單只在本次執行期間保留。
- 網站是資料快照，不會自動更新。
- 網站版與 C++ 版各有自己的篩選邏輯，改規則時兩邊都要改。

## 團隊

[組別] · [成員 A] · [成員 B] · [成員 C]
