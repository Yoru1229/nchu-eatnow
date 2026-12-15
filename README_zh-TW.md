# 中興大學雙語美食搜尋系統 2.1（Final Edition）

## 開啟與編譯

使用 Code::Blocks 開啟 `eatnow.cbp`，按 F9 編譯及執行。
也可以用 `make`，或：`g++ -std=c++17 -O2 -Wall -Wextra *.cpp -o eatnow`

編譯完成後，可雙擊 `Start_English.bat`（英文）或 `Start_Chinese.bat`（中文）。

## 2.1 更新重點

- 「今天吃什麼？」改為三種模式：快速推薦（0 個問題）、條件推薦（不再問排序）、收藏推薦。
- 所有列表改為表格，每間店一行，並可隨時按 `S` 更換排序。
- 公開備註不再出現「自動補齊」「測試店家」等內部用語；原文保留在 `internal_note`。
- 英文介面只顯示英文備註，不會跳出中文維護文字。
- 新增「興大校內」區域；仍需核對的店家顯示「需核對」。
- 查詢邏輯獨立為 `query.cpp`，並有自動測試（`eatnow --test`）。
- 補上無效輸入提示、空白地址顯示「未知」、啟動警告最多 8 則。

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
| tools/ | clean_data.py、export_web.py、index_template.html |

## 資料維護

- 餐廳資料：`data/restaurants.csv`；營業時間：`data/hours.csv`
- `note`：中文公開備註　`note_en`：英文公開備註　`internal_note`：內部紀錄（使用者看不到）
- `last_verified` 請只填「真的核對過」的日期；`verification_method` 可填
  Field visit / Phone confirmation / Google Maps / Official website / Official social media
- 請勿將尚未確認的店家標記為已確認。
- 修改 CSV 後：重新執行 C++ 程式即可讀到新資料；網站需執行 `py tools/export_web.py` 重新匯出。
- `py tools/clean_data.py` 可重新產生 `reports/` 內的資料檢查報告。

## 還需要人工確認的事（程式無法代替）

1. `reports/verification_todo.csv`：三組重複電話（R026/R097、R030/R038、R031/R037）與
   已標記確認但沒有來源的 R158、R159、R160，請實際查證後填入 `last_verified`。
2. 「興大校內」區域是依地址（興大路145號）與備註（校內、圓廳、男宿等）判斷，
   R021 雙醬咖哩改為「忠孝路夜市」是因為與 135-1 號相鄰，請在展示前再看一次是否合理。
3. 網頁畫面（手機版、深色模式、語言切換）需要在瀏覽器實際操作確認。
4. 英文備註目前只補了部分店家，其餘店家在英文介面不顯示備註。

## 測試

執行 `eatnow --test`。
