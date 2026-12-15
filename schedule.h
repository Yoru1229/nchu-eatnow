// schedule.h — 營業時間判斷與篩選、排序（純邏輯，不做任何輸出）
#pragma once
#include <string>
#include <vector>
#include "types.h"

// 週 day 的第 minute 分鐘（0~1439）是否營業？回傳「距離打烊還有幾分鐘」，沒開回傳 -1。
int openRemaining(const Restaurant& r, int day, int minute);
bool isOpenAt(const Restaurant& r, int day, int minute);

bool matches(const Restaurant& r, const Filter& f);
std::vector<const Restaurant*> findMatches(const std::vector<Restaurant>& all, const Filter& f);
void sortResults(std::vector<const Restaurant*>& hits, const Filter& f);

// 某天的營業時間文字：「09:00–14:00、17:00–21:00」／「公休」／「營業時間未知」
std::string hoursOfDay(const Restaurant& r, int day);
