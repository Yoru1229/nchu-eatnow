// features.h — 各項功能的操作流程（查詢精靈、列表、詳細資料、隨機推薦…）
#pragma once
#include <random>
#include <string>
#include <vector>
#include "profile.h"
#include "query.h"
#include "types.h"

Query currentQuery();                                   // 「現在營業中」
void askTime(Query& q);                                 // 問星期與時間
Query advancedQuery(const std::vector<Restaurant>& all, bool askSort = true);
Query recommendationQuery(const std::vector<Restaurant>& all);   // 隨機推薦的三種模式
SortMode selectSortMode(bool timed);

void details(const Restaurant& r, UserProfile& profile);
void randomPick(Results pool, const Query& q, UserProfile& profile, std::mt19937& rng);

// customOrder = true 表示列表目前不是照排序條件排的（例如關鍵字搜尋的「最相符」順序）
void showResults(Results results, const Query& q, UserProfile& profile, std::mt19937& rng,
                 bool hideExcluded = true, bool customOrder = false);

void keywordSearch(const std::vector<Restaurant>& all, UserProfile& profile, std::mt19937& rng);
void manageExcluded(const std::vector<Restaurant>& all, UserProfile& profile);
void statistics(const std::vector<Restaurant>& all, const UserProfile& profile);
