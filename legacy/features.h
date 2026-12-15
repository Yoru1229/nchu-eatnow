// features.h — 選單上的各項功能（組合 schedule 的邏輯與 ui 的輸入輸出）
#pragma once
#include <random>
#include <vector>
#include "types.h"

// 以下需要輸入的函式，使用者輸入 b 時會丟出 GoBack（見 ui.h），由主選單接住並回到主選單。
Filter filterNow();                 // 條件：現在有營業
Filter filterAtPromptedTime();      // 條件：詢問星期與時間後營業
// 詢問使用者完整條件。askTime：是否詢問時間；askSort：是否詢問排序方式。
// 每一題都可以輸入 b 回到上一題。
Filter buildFilter(const std::vector<Restaurant>& all, bool askTime, bool askSort);

// 分頁列出符合的店家；列完後可以直接從結果隨機挑一間
void listMatches(const std::vector<Restaurant>& all, const Filter& f, std::mt19937& rng);
// 從符合條件的店隨機推薦，可以一直重抽（不會抽到重複的店）
void randomPick(const std::vector<Restaurant>& all, const Filter& f, std::mt19937& rng);
void lookupShop(const std::vector<Restaurant>& all);

// 清空「今天不想吃」名單（抽籤時輸入 x 加入），回傳原本有幾間
int resetExcluded();
