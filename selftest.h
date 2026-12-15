// selftest.h — 自我測試（執行 eatnow --test）
#pragma once
#include <vector>
#include "types.h"

// 前半段用程式內建的假資料測試邏輯（不受 CSV 內容影響），後半段檢查實際載入的資料。
// 全部通過回傳 0。
int runSelfTests(const std::vector<Restaurant>& real);
