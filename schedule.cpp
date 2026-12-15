#include "schedule.h"
#include <algorithm>
#include <climits>
#include "util.h"
using namespace std;

int openRemaining(const Restaurant& r, int d, int t) {
    int prev = d == 1 ? 7 : d - 1;
    for (const Slot& s : r.slots) {
        if (s.weekday == d && s.open <= t && t < s.close) return s.close - t;       // 當天時段
        if (s.weekday == prev && s.close > 1440 && t + 1440 < s.close)              // 前一天跨午夜延續過來
            return s.close - (t + 1440);
    }
    return -1;
}

bool isOpenAt(const Restaurant& r, int d, int t) { return openRemaining(r, d, t) >= 0; }

bool matches(const Restaurant& r, const Filter& f) {
    if (f.timed && !isOpenAt(r, f.day, f.minute)) return false;   // 沒有營業時間資料的店也不會被列入
    if (f.maxLevel > 0 && r.priceLevel > f.maxLevel) return false; // 價位未知(0)的店保留，列表會標示「價位未知」
    if (f.minLevel > 0 && r.priceLevel < f.minLevel) return false; // 只看高價位時，未知的店不列入
    if (!f.type.empty() && r.foodType != f.type) return false;
    if (!f.area.empty() && r.area != f.area) return false;
    return true;
}

vector<const Restaurant*> findMatches(const vector<Restaurant>& all, const Filter& f) {
    vector<const Restaurant*> hits;
    for (const auto& r : all) if (matches(r, f)) hits.push_back(&r);
    return hits;
}

// 排序用的價位估計值：有價格區間用平均，否則用價位等級的代表值，未知排最後
static int priceKey(const Restaurant& r) {
    if (r.priceMin >= 0 && r.priceMax >= 0) return (r.priceMin + r.priceMax) / 2;
    switch (r.priceLevel) {
        case 1: return 100;
        case 2: return 200;
        case 3: return 300;
        default: return INT_MAX;
    }
}

void sortResults(vector<const Restaurant*>& hits, const Filter& f) {
    
    if (f.sort == SortMode::ById) {
        stable_sort(
            hits.begin(),
            hits.end(),
            [](const Restaurant* a,
               const Restaurant* b) {
                return a->id < b->id;
            }
        );
    }
    else if (f.sort == SortMode::ByPriceDesc) {

        // 貴到便宜；價位未知的永遠排最後
        stable_sort(hits.begin(), hits.end(), [](const Restaurant* a, const Restaurant* b) {
            int ka = priceKey(*a), kb = priceKey(*b);
            if (ka == INT_MAX || kb == INT_MAX) return ka != INT_MAX && kb == INT_MAX;
            return ka > kb;
        });
    } else if (f.sort == SortMode::ByType) {
        stable_sort(hits.begin(), hits.end(),
                    [](const Restaurant* a, const Restaurant* b) { return a->foodType < b->foodType; });
    } else if (f.sort == SortMode::ByPrice) {
        stable_sort(hits.begin(), hits.end(),
                    [](const Restaurant* a, const Restaurant* b) { return priceKey(*a) < priceKey(*b); });
    } else if (f.sort == SortMode::ByClosingSoon && f.timed) {
        stable_sort(hits.begin(), hits.end(), [&](const Restaurant* a, const Restaurant* b) {
            return openRemaining(*a, f.day, f.minute) < openRemaining(*b, f.day, f.minute);
        });
    }
}

string hoursOfDay(const Restaurant& r, int d) {
    if (r.slots.empty()) return "營業時間未知";
    vector<Slot> v;
    for (const auto& s : r.slots) if (s.weekday == d) v.push_back(s);
    if (v.empty()) return "公休";
    sort(v.begin(), v.end(), [](const Slot& a, const Slot& b) { return a.open < b.open; });
    string out;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) out += "、";
        out += fmtTime(v[i].open) + "–" + fmtTime(v[i].close);
    }
    return out;
}
