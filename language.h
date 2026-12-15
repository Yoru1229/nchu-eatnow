// language.h — 中英文切換與各種「顯示文字」
#pragma once
#include <string>
#include "types.h"

extern bool english;   // true = English（預設），false = 繁體中文

std::string tr(const std::string& zh, const std::string& en);

std::string dayName(int day);
std::string timeText(int minute);            // 1500 → "次日 01:00" / "Next day 01:00"
std::string hoursText(const Restaurant& r, int day);

std::string nameOf(const Restaurant& r);
std::string typeOf(const Restaurant& r);
std::string areaOf(const Restaurant& r);
std::string priceOf(const Restaurant& r);
std::string noteOf(const Restaurant& r);    // 英文介面且沒有英文備註時回傳空字串
std::string sortModeName(SortMode mode);
