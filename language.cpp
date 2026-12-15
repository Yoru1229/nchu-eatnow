#include "language.h"
#include <algorithm>
#include <vector>
#include "util.h"
using namespace std;

bool english = true;

string tr(const string& zh, const string& en) { return english ? en : zh; }

string dayName(int day) {
    static const string zh[] = {"", "週一", "週二", "週三", "週四", "週五", "週六", "週日"};
    static const string en[] = {"", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
    if (day < 1 || day > 7) return "?";
    return english ? en[day] : zh[day];
}

string timeText(int minute) {
    if (minute == 1440) return "24:00";
    if (minute > 1440) return tr("次日 ", "Next day ") + fmtTime(minute - 1440);
    return fmtTime(minute);
}

string hoursText(const Restaurant& r, int day) {
    if (r.slots.empty()) return tr("營業時間未知", "Hours unavailable");
    vector<Slot> slots;
    for (const auto& s : r.slots) if (s.weekday == day) slots.push_back(s);
    if (slots.empty()) return tr("公休", "Closed");
    sort(slots.begin(), slots.end(), [](const Slot& a, const Slot& b) { return a.open < b.open; });
    string out;
    for (const auto& s : slots) {
        if (!out.empty()) out += " / ";
        out += timeText(s.open) + " - " + timeText(s.close);
    }
    return out;
}

string nameOf(const Restaurant& r) { return english && !r.nameEn.empty() ? r.nameEn : r.name; }
string typeOf(const Restaurant& r) { return english && !r.typeEn.empty() ? r.typeEn : r.foodType; }
string areaOf(const Restaurant& r) { return english && !r.areaEn.empty() ? r.areaEn : r.area; }

string priceOf(const Restaurant& r) {
    if (r.priceMin >= 0 && r.priceMax >= 0) {
        string p = "NT$" + to_string(r.priceMin);
        if (r.priceMax != r.priceMin) p += "-" + to_string(r.priceMax);
        return p;
    }
    switch (r.priceLevel) {
        case 1: return "~NT$100";
        case 2: return "~NT$200";
        case 3: return ">NT$200";
    }
    return tr("未知", "Unknown");
}

string noteOf(const Restaurant& r) { return english ? r.noteEn : r.note; }

string sortModeName(SortMode mode) {
    switch (mode) {
        case SortMode::ById:          return tr("餐廳代號", "Restaurant ID");
        case SortMode::ByPrice:       return tr("價格低到高", "Price: Low to High");
        case SortMode::ByPriceDesc:   return tr("價格高到低", "Price: High to Low");
        case SortMode::ByType:        return tr("餐點類型", "Food Category");
        case SortMode::ByClosingSoon: return tr("即將打烊", "Closing Soon");
    }
    return "";
}
