#include "selftest.h"
#include <iostream>
#include "data.h"
#include <set>
#include "query.h"
#include "schedule.h"
#include "util.h"
using namespace std;

static int g_total = 0, g_fail = 0;
static void check(const string& label, bool ok) {
    ++g_total;
    if (!ok) { ++g_fail; cout << "失敗：" << label << "\n"; }
}

// 建立一間每天都有同樣時段的店；skipDay 為公休日（0 = 無）
static Restaurant makeShop(int open, int close, int skipDay = 0) {
    Restaurant r;
    for (int d = 1; d <= 7; ++d) if (d != skipDay) r.slots.push_back({d, open, close});
    return r;
}

int runSelfTests(const vector<Restaurant>& real) {
    // ---- 時間解析與顯示 ----
    check("parseTime 08:30", parseTime("08:30") == 510);
    check("parseTime 25:00", parseTime("25:00") == 1500);
    check("parseTime 壞格式", parseTime("abc") == -1 && parseTime("") == -1 && parseTime("12:60") == -1);
    check("fmtTime 一般", fmtTime(510) == "08:30");
    check("fmtTime 24:00", fmtTime(1440) == "24:00");
    check("fmtTime 次日", fmtTime(1500) == "次日01:00");

    // ---- CSV ----
    auto f = splitCsv("a,\"b,c\",\"d\"\"e\",");
    check("splitCsv 欄位數", f.size() == 4);
    check("splitCsv 引號內逗號", f.size() > 1 && f[1] == "b,c");
    check("splitCsv 跳脫引號", f.size() > 2 && f[2] == "d\"e");

    // ---- 時段解析 ----
    Slot s{};
    check("makeSlot 一般", makeSlot(1, "09:00", "14:00", s) && s.open == 540 && s.close == 840);
    check("makeSlot 27:00 寫法", makeSlot(1, "13:30", "27:00", s) && s.close == 1620);
    check("makeSlot 22:00–02:00 自動跨午夜", makeSlot(5, "22:00", "02:00", s) && s.close == 1560);
    check("makeSlot 開關同時間無效", !makeSlot(1, "09:00", "09:00", s));
    check("makeSlot 壞星期", !makeSlot(8, "09:00", "10:00", s) && !makeSlot(0, "09:00", "10:00", s));
    check("makeSlot 壞時間", !makeSlot(1, "09:00", "abc", s));

    // ---- 營業判斷 ----
    Restaurant night = makeShop(13 * 60 + 30, 27 * 60);      // 每天 13:30–次日 03:00
    check("跨午夜：週二 02:00 營業", isOpenAt(night, 2, 120));
    check("跨午夜：週二 03:00 剛好打烊", !isOpenAt(night, 2, 180));
    check("跨午夜：週二 10:00 還沒開", !isOpenAt(night, 2, 600));
    check("跨午夜：週一 13:30 開門", isOpenAt(night, 1, 13 * 60 + 30));
    check("跨午夜：週一 02:00（週日延續）營業", isOpenAt(night, 1, 120));
    check("剩餘分鐘", openRemaining(night, 3, 120) == 60);

    Restaurant tueOff = makeShop(16 * 60, 24 * 60, 2);       // 週二公休，其他 16:00–24:00
    check("週二公休：週三 00:00 不算跨午夜", !isOpenAt(tueOff, 3, 0));
    check("週二公休：週二 20:00 沒開", !isOpenAt(tueOff, 2, 20 * 60));
    check("週一 23:59 營業", isOpenAt(tueOff, 1, 23 * 60 + 59));

    Restaurant late = makeShop(15 * 60, 24 * 60 + 45);       // 15:00–24:45
    check("24:45 打烊：週三 00:30 營業", isOpenAt(late, 3, 30));
    check("24:45 打烊：週三 00:45 已打烊", !isOpenAt(late, 3, 45));

    // ---- 營業時間文字 ----
    Restaurant none;
    check("沒有資料 → 營業時間未知", hoursOfDay(none, 1) == "營業時間未知");
    check("某天沒時段 → 公休", hoursOfDay(tueOff, 2) == "公休");
    check("跨午夜文字", hoursOfDay(night, 1) == "13:30–次日03:00");
    check("沒有資料的店不會出現在時間查詢中", [&] { Filter q; q.timed = true; return !matches(none, q); }());

    // ---- 篩選 ----
    Restaurant a = makeShop(0, 1440); a.priceLevel = 1; a.foodType = "飯類"; a.area = "甲";
    Restaurant b = makeShop(0, 1440); b.priceLevel = 3; b.foodType = "西式"; b.area = "乙";
    Restaurant c = makeShop(0, 1440); c.priceLevel = 0; c.foodType = "飯類"; c.area = "乙";
    Filter fl; fl.maxLevel = 1;
    check("預算 100 內：便宜的符合", matches(a, fl));
    check("預算 100 內：貴的排除", !matches(b, fl));
    check("預算 100 內：價位未知保留", matches(c, fl));
    fl = Filter(); fl.type = "飯類"; fl.area = "乙";
    check("類型＋區域同時符合", !matches(a, fl) && !matches(b, fl) && matches(c, fl));

    fl = Filter(); fl.minLevel = 3;
    check("只看200元以上：高價符合", matches(b, fl));
    check("只看200元以上：便宜與未知排除", !matches(a, fl) && !matches(c, fl));

    // ---- 排序 ----
    Restaurant p1 = a; p1.priceMin = 100; p1.priceMax = 100;
    Restaurant p2 = a; p2.priceMin = 40;  p2.priceMax = 60;
    Restaurant p3 = c;                                         // 價位未知
    vector<const Restaurant*> v = {&p3, &p1, &p2};
    Filter byPrice; byPrice.sort = SortMode::ByPrice;
    sortResults(v, byPrice);
    check("價位排序：便宜→貴→未知", v[0] == &p2 && v[1] == &p1 && v[2] == &p3);

    vector<const Restaurant*> vd = {&p3, &p2, &p1};
    Filter byDesc; byDesc.sort = SortMode::ByPriceDesc;
    sortResults(vd, byDesc);
    check("價位排序（高到低）：貴→便宜→未知仍在最後", vd[0] == &p1 && vd[1] == &p2 && vd[2] == &p3);

    vector<const Restaurant*> vt = {&b, &a, &c};   // 西式、飯類、飯類
    Filter byType; byType.sort = SortMode::ByType;
    sortResults(vt, byType);
    check("依類型排序：相同類型相鄰", vt[0]->foodType == vt[1]->foodType || vt[1]->foodType == vt[2]->foodType);

    Restaurant early = makeShop(600, 21 * 60);                 // 21:00 打烊
    Restaurant lateR = makeShop(600, 22 * 60);                 // 22:00 打烊
    vector<const Restaurant*> w = {&lateR, &early};
    Filter soon; soon.timed = true; soon.day = 1; soon.minute = 20 * 60; soon.sort = SortMode::ByClosingSoon;
    sortResults(w, soon);
    check("快打烊排序", w[0] == &early && w[1] == &lateR);

    // ---- 表格對齊 ----
    check("displayWidth 中英混合", displayWidth("abc") == 3 && displayWidth("魯肉飯") == 6 && displayWidth("50嵐") == 4);
    check("fitWidth 補空白", fitWidth("飯類", 8) == "飯類    ");
    check("fitWidth 截斷", fitWidth("中興大學學生餐廳", 10) == "中興大學..");

    // ---- 2.1 進階查詢（query.cpp）----
    {
        set<string> favorites, excluded;
        Restaurant shop = makeShop(10 * 60, 20 * 60);
        shop.id = "TEST001"; shop.name = "Test Restaurant";
        shop.priceMin = 80; shop.priceMax = 150; shop.priceLevel = 2; shop.verified = true;

        Query q;
        check("Query: 預設條件", matchesQuery(shop, q, favorites, excluded));
        q.budget = 100;
        check("Query: 最低價在自訂預算內", matchesQuery(shop, q, favorites, excluded));
        q.budget = 79;
        check("Query: 超過自訂預算", !matchesQuery(shop, q, favorites, excluded));
        q.budget = 80;
        check("Query: 預算剛好等於最低價", matchesQuery(shop, q, favorites, excluded));

        q = Query(); q.verifiedOnly = true;
        check("Query: 已確認店家", matchesQuery(shop, q, favorites, excluded));
        shop.verified = false;
        check("Query: 未確認店家被排除", !matchesQuery(shop, q, favorites, excluded));
        shop.verified = true;

        q = Query(); q.favoriteOnly = true;
        check("Query: 收藏清單是空的", !matchesQuery(shop, q, favorites, excluded));
        favorites.insert(shop.id);
        check("Query: 收藏的店家", matchesQuery(shop, q, favorites, excluded));
        excluded.insert(shop.id);
        check("Query: 排除優先於收藏", !matchesQuery(shop, q, favorites, excluded));
        excluded.clear();
        check("Query: 恢復後可再被搜尋", matchesQuery(shop, q, favorites, excluded));

        q = Query(); q.filter.timed = true; q.filter.day = 1; q.filter.minute = 19 * 60 + 30; q.minimumRemaining = 30;
        check("Query: 剛好剩 30 分鐘", matchesQuery(shop, q, favorites, excluded));
        q.minimumRemaining = 31;
        check("Query: 剩餘時間不夠", !matchesQuery(shop, q, favorites, excluded));

        check("Time: 拒絕 49:00", parseTime("49:00") == -1);
        check("Time: 拒絕 48:01", parseTime("48:01") == -1);

        Restaurant unknownPrice = shop; unknownPrice.priceMin = -1; unknownPrice.priceMax = -1;
        q = Query(); q.budget = 100;
        check("Query: 價格未知不符合自訂預算", !matchesQuery(unknownPrice, q, favorites, excluded));

        // searchRestaurants：過濾 + 排序一次完成
        Restaurant x1 = shop; x1.id = "A1"; x1.priceMin = 120; x1.priceMax = 120; x1.foodType = "飯類"; x1.typeEn = "Rice Meals";
        Restaurant x2 = shop; x2.id = "A2"; x2.priceMin = 50;  x2.priceMax = 50;  x2.foodType = "西式"; x2.typeEn = "Western";
        Restaurant x3 = shop; x3.id = "A3"; x3.priceMin = 90;  x3.priceMax = 90;
        vector<Restaurant> pool = {x1, x2, x3};
        set<string> none, skip = {"A3"};
        Query byPriceQuery; byPriceQuery.filter.sort = SortMode::ByPrice;
        Results found = searchRestaurants(pool, byPriceQuery, none, skip);
        check("searchRestaurants: 排除 + 價格排序", found.size() == 2 && found[0]->id == "A2" && found[1]->id == "A1");

        Query byTypeQuery; byTypeQuery.filter.sort = SortMode::ByType;
        Results zh = searchRestaurants(pool, byTypeQuery, none, skip, false);
        Results en = searchRestaurants(pool, byTypeQuery, none, skip, true);
        check("類型排序（中文）：西式在飯類前", zh.size() == 2 && zh[0]->id == "A2");
        check("類型排序（英文）：Rice 在 Western 前", en.size() == 2 && en[0]->id == "A1");
    }

    // ---- 實際資料檢查 ----
    bool slotsOk = true;
    for (const auto& r : real)
        for (const auto& sl : r.slots)
            if (sl.weekday < 1 || sl.weekday > 7 || sl.open < 0 || sl.open >= 1440 || sl.close <= sl.open || sl.close > 2880)
                { slotsOk = false; cout << "資料異常：" << r.id << " " << r.name << "\n"; }
    check("所有營業時段格式合理", slotsOk);

    // 使用者看得到的備註不可以出現內部管理用語
    bool notesOk = true;
    for (const auto& r : real)
        for (const char* bad : {"測試店家", "自動補齊", "下拉選單", "分級3"})
            if (r.note.find(bad) != string::npos || r.noteEn.find(bad) != string::npos)
                { notesOk = false; cout << "公開備註含內部用語：" << r.id << " " << r.name << "\n"; }
    check("公開備註沒有內部管理用語", notesOk);

    cout << "測試結果：" << (g_total - g_fail) << "/" << g_total << " 通過\n";
    return g_fail ? 1 : 0;
}
