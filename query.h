// query.h — 進階查詢條件與搜尋（純邏輯，不做任何輸出，方便自動測試）
#pragma once
#include <set>
#include <string>
#include <vector>
#include "types.h"

struct Query {
    Filter filter;
    bool verifiedOnly = false;
    bool favoriteOnly = false;
    int minimumRemaining = 0;   // 至少還要營業幾分鐘（需 filter.timed）
    int budget = 0;             // 自訂可負擔金額，以已知最低價判斷；0 = 不限
};

using Results = std::vector<const Restaurant*>;

bool matchesQuery(const Restaurant& restaurant, const Query& query,
                  const std::set<std::string>& favorites,
                  const std::set<std::string>& excluded);

// englishLabels = true 時，「依餐點類型排序」改用英文類型名稱排序
void sortResultsLocalized(Results& results, const Filter& filter, bool englishLabels);

Results searchRestaurants(const std::vector<Restaurant>& all, const Query& query,
                          const std::set<std::string>& favorites,
                          const std::set<std::string>& excluded,
                          bool englishLabels = false);
