#include "features.h"
#include <algorithm>
#include <iostream>
#include <map>
#include "language.h"
#include "schedule.h"
#include "ui.h"
#include "util.h"
using namespace std;

// ============================================================
// 查詢條件
// ============================================================

Query currentQuery() {
    Query q;
    q.filter.timed = true;
    now(q.filter.day, q.filter.minute);
    return q;
}

void askTime(Query& q) {
    while (true) {
        q.filter.day = number(tr("星期 (1-7)：", "Day (1=Mon, 7=Sun): "), 1, 7);
        try {
            while (true) {
                int minute = parseTime(input(tr("時間 HH:MM：", "Time HH:MM: ")));
                if (minute >= 0 && minute < 1440) {
                    q.filter.minute = minute;
                    q.filter.timed = true;
                    return;
                }
                cout << paint(tr("時間格式錯誤，請輸入 00:00 到 23:59。\n",
                                 "Invalid time. Enter 00:00 to 23:59.\n"), "31");
            }
        }
        catch (const Back&) { continue; }   // 在時間這步按 B：回到重新選星期
    }
}

static string chooseOption(const map<string, string>& values, const string& label) {
    title(label);
    cout << "  [0] " << tr("不限", "Any") << '\n';
    vector<string> keys;
    for (const auto& item : values) {
        keys.push_back(item.first);
        cout << "  [" << keys.size() << "] " << item.second << '\n';
    }
    int choice = number("> ", 0, static_cast<int>(keys.size()));
    return choice == 0 ? "" : keys[choice - 1];
}

SortMode selectSortMode(bool timed) {
    title(tr("選擇排序方式", "SORT RESULTS"));
    cout << tr("  [1] 餐廳代號\n  [2] 價格低到高\n  [3] 價格高到低\n  [4] 餐點類型\n",
               "  [1] Restaurant ID\n  [2] Price: Low to High\n  [3] Price: High to Low\n  [4] Food Category\n");
    if (timed) cout << tr("  [5] 即將打烊\n", "  [5] Closing Soon\n");
    cout << tr("\n  [B] 取消\n", "\n  [B] Cancel\n");

    int choice = number("> ", 1, timed ? 5 : 4);
    static const SortMode modes[] = {SortMode::ById, SortMode::ByPrice, SortMode::ByPriceDesc,
                                     SortMode::ByType, SortMode::ByClosingSoon};
    return modes[choice - 1];
}

Query advancedQuery(const vector<Restaurant>& all, bool askSort) {
    Query q;
    map<string, string> types, areas;
    for (const auto& r : all) { types[r.foodType] = typeOf(r); areas[r.area] = areaOf(r); }

    const int totalSteps = askSort ? 7 : 6;   // 隨機推薦（Smart Pick）不問排序
    int step = 0;

    while (step < totalSteps) {
        try {
            if (step == 0) {
                title(tr("查詢時間", "SEARCH TIME"));
                cout << tr("1. 現在\n2. 指定時間\n3. 不限\n",
                           "1. Now\n2. Specify day and time\n3. Any time\n");
                int choice = number("> ", 1, 3);
                q.filter.timed = false;
                if (choice == 1) { q.filter.timed = true; now(q.filter.day, q.filter.minute); }
                else if (choice == 2) {
                    try { askTime(q); } catch (const Back&) { continue; }
                }
            }
            else if (step == 1) {
                title(tr("預算", "BUDGET"));
                cout << tr("0. 不限\n1. 平均約100元內\n2. 平均約200元內\n3. 平均超過200元\n4. 自訂可負擔金額\n",
                           "0. Any budget\n1. Average up to NT$100\n2. Average up to NT$200\n"
                           "3. Average over NT$200\n4. Custom affordable amount\n");
                int choice = number("> ", 0, 4);
                q.filter.maxLevel = 0; q.filter.minLevel = 0; q.budget = 0;
                if (choice == 1 || choice == 2) q.filter.maxLevel = choice;
                if (choice == 3) q.filter.minLevel = 3;
                if (choice == 4) {
                    cout << tr("以已知最低價格判斷。\n", "Uses the known minimum price.\n");
                    q.budget = number("NT$: ", 1, 100000);
                }
            }
            else if (step == 2) q.filter.type = chooseOption(types, tr("餐點類型", "CATEGORY"));
            else if (step == 3) q.filter.area = chooseOption(areas, tr("區域", "AREA"));
            else if (step == 4) {
                q.minimumRemaining = 0;
                if (q.filter.timed) {
                    title(tr("最少剩餘營業時間", "MINIMUM TIME BEFORE CLOSING"));
                    q.minimumRemaining = number(tr("分鐘 (0=不限)：", "Minutes (0=any): "), 0, 1440);
                }
            }
            else if (step == 5) {
                title(tr("資料可信度", "DATA VERIFICATION"));
                cout << tr("0. 所有店家\n1. 僅原資料已標記確認的店家\n",
                           "0. All restaurants\n1. Verified records only\n");
                q.verifiedOnly = number("> ", 0, 1) == 1;
            }
            else if (step == 6) q.filter.sort = selectSortMode(q.filter.timed);

            ++step;
        }
        catch (const Back&) {
            if (step == 0) throw;
            --step;
            if (step == 4 && !q.filter.timed) --step;
        }
    }
    return q;
}

Query recommendationQuery(const vector<Restaurant>& all) {
    title(tr("今天吃什麼？", "SURPRISE ME!"));
    cout << paint(tr("  讓我們幫你決定今天吃什麼！\n\n", "  Can't decide what to eat?\n\n"), "1;33");
    cout << tr(
        "  [1] 快速推薦\n      從目前營業中的餐廳直接抽選。\n\n"
        "  [2] 條件推薦\n      自訂預算、餐點類型與其他偏好。\n\n"
        "  [3] 收藏推薦\n      從目前營業中的收藏店家抽選。\n\n"
        "  [B] 返回\n",
        "  [1] Quick Pick\n      Pick a restaurant open now.\n\n"
        "  [2] Smart Pick\n      Set your budget and preferences.\n\n"
        "  [3] Favorite Pick\n      Pick from your open favorites.\n\n"
        "  [B] Back\n");
    rule();

    int choice = number(tr("請選擇：", "Your choice: "), 1, 3);
    if (choice == 1) return currentQuery();
    if (choice == 2) return advancedQuery(all, false);

    Query q = currentQuery();
    q.favoriteOnly = true;
    return q;
}

// ============================================================
// 詳細資料
// ============================================================

void details(const Restaurant& r, UserProfile& profile) {
    while (true) {
        title(nameOf(r) + "  [" + r.id + "]");
        if (english && !r.nameEn.empty()) cout << "  " << r.name << "\n\n";

        cout << tr("區域：", "Area: ") << areaOf(r) << '\n';
        cout << tr("種類：", "Category: ") << typeOf(r) << '\n';
        cout << tr("價格：", "Price: ") << priceOf(r) << '\n';
        cout << tr("地址：", "Address: ") << (r.address.empty() ? tr("未知", "Unknown") : r.address) << '\n';
        cout << tr("電話：", "Phone: ") << (r.phone.empty() ? tr("未知", "Unknown") : r.phone) << '\n';

        cout << tr("\n每週營業時間\n", "\nWEEKLY OPENING HOURS\n");
        for (int d = 1; d <= 7; ++d)
            cout << "  " << padRight(dayName(d), 12) << hoursText(r, d) << '\n';
        cout << '\n';

        int d, m;
        now(d, m);
        cout << tr("目前狀態：", "Current status: ") << statusOf(r, d, m) << '\n';
        cout << tr("資料狀態：", "Data status: ")
             << (r.verified ? paint(tr("原資料已確認", "Marked as verified"), "32")
                            : paint(tr("尚未確認", "Not yet verified"), "33")) << '\n';
        if (!r.lastVerified.empty())
            cout << tr("最後核對：", "Last checked: ") << r.lastVerified << '\n';

        string note = noteOf(r);   // 英文介面沒有英文備註時不顯示，避免出現中文備註
        if (!note.empty()) cout << tr("備註：", "Notes: ") << note << '\n';
        if (r.reviewRequired)
            cout << paint(tr("部分資料仍待核對，出發前請再次確認。",
                             "Some information requires further verification."), "33") << '\n';
        if (!r.source.empty()) cout << tr("資料來源：", "Source: ") << r.source << '\n';

        rule();
        cout << (profile.favorites.count(r.id) ? tr("[F] 取消收藏", "[F] Remove favorite")
                                               : tr("[F] 加入收藏", "[F] Add favorite"));
        cout << tr("  [G] 地圖連結  [B] 返回\n", "  [G] Map URL  [B] Back\n");

        string a = toLowerAscii(lineInput("> "));
        if (a == "b" || a.empty()) return;
        if (a == "f") profile.toggleFavorite(r);
        else if (a == "g") {
            cout << (r.mapsUrl.empty() ? tr("沒有連結", "No map URL") : r.mapsUrl) << '\n';
            lineInput(tr("按 Enter 繼續...", "Press Enter to continue..."));
        }
        else cout << paint(tr("無效選項。\n", "Invalid option.\n"), "31");
    }
}

// ============================================================
// 隨機推薦
// ============================================================

void randomPick(Results pool, const Query& q, UserProfile& profile, mt19937& rng) {
    pool.erase(remove_if(pool.begin(), pool.end(),
                         [&](const Restaurant* r) { return profile.excluded.count(r->id) > 0; }),
               pool.end());

    if (pool.empty()) {
        cout << tr("目前沒有符合條件的店家。\n", "No matching restaurants.\n");
        return;
    }
    shuffle(pool.begin(), pool.end(), rng);

    while (!pool.empty()) {
        const Restaurant& r = *pool.back();
        pool.pop_back();

        title(tr("今天就吃這間吧！", "YOUR NEXT MEAL!"));
        cout << "  " << paint(nameOf(r), "1;33") << '\n';
        if (english && !r.nameEn.empty()) cout << "  " << r.name << '\n';
        cout << "\n  " << typeOf(r) << " | " << areaOf(r) << " | " << priceOf(r) << '\n';
        cout << "  " << tr("地址：", "Address: ")
             << (r.address.empty() ? tr("未知", "Unknown") : r.address) << '\n';

        int d, m;
        if (q.filter.timed) { d = q.filter.day; m = q.filter.minute; } else now(d, m);

        cout << "  " << statusOf(r, d, m) << '\n';
        if (isOpenAt(r, d, m)) cout << "  " << activeHours(r, d, m) << '\n';

        if (!r.verified || r.reviewRequired)
            cout << paint(tr("  資料未完全確認，出發前請再次查詢。",
                             "  Not fully verified: check before visiting."), "33") << '\n';

        cout << tr("\n剩餘候選：", "\nRemaining candidates: ") << pool.size() << '\n';

        while (true) {
            cout << tr("\n[Y] 就吃這間  [F] 收藏\n[X] 排除  [Enter] 重抽  [B] 返回\n",
                       "\n[Y] Choose this  [F] Favorite\n[X] Exclude  [Enter] Next  [B] Back\n");
            string a = toLowerAscii(lineInput("> "));
            if (a == "b") return;
            if (a == "y") { cout << paint(tr("用餐愉快！", "Enjoy your meal!"), "32") << '\n'; return; }
            if (a == "f") { profile.toggleFavorite(r); continue; }
            if (a == "x") { profile.excluded.insert(r.id); break; }
            if (a.empty()) break;
            cout << paint(tr("無效選項。\n", "Invalid option.\n"), "31");
        }
    }
    cout << tr("所有候選店家都已抽過。\n", "All candidates have been shown.\n");
}

// ============================================================
// 表格式分頁列表
// ============================================================

static void printResultHeader() {
    string h = padRight(tr("編號", "No."), 5) + padRight("ID", 7) + padRight(tr("餐廳名稱", "Restaurant"), 26) +
               padRight(tr("價格", "Price"), 13) + padRight(tr("資料", "Data"), 11) + tr("營業狀態", "Status");
    cout << paint(h, "1;36") << '\n';
    cout << paint(string(78, '-'), "90") << '\n';
}

static void printResultRow(const Restaurant& r, int index, int day, int minute, const UserProfile& profile) {
    string dataText = r.reviewRequired ? tr("需核對", "Check info")
                    : r.verified       ? tr("已確認", "Verified")
                                       : tr("未確認", "Unverified");
    const char* dataColor = r.reviewRequired ? "33" : r.verified ? "32" : "90";

    cout << padRight(to_string(index) + ".", 5)
         << paint(padRight(r.id, 6), "90")
         << paint(profile.favorites.count(r.id) ? "*" : " ", "1;33")
         << paint(fitWidth(nameOf(r), 25), "1") << " "
         << fitWidth(priceOf(r), 13)
         << paint(fitWidth(dataText, 11), dataColor)
         << statusOf(r, day, minute) << '\n';
}

void showResults(Results results, const Query& q, UserProfile& profile, mt19937& rng,
                 bool hideExcluded, bool customOrder) {
    const size_t PAGE = 10;
    size_t page = 0;
    Filter filter = q.filter;   // 使用者可以在列表中隨時改排序，所以用副本

    while (true) {
        if (hideExcluded) {
            results.erase(remove_if(results.begin(), results.end(), [&](const Restaurant* r) {
                return profile.excluded.count(r->id) || (q.favoriteOnly && !profile.favorites.count(r->id));
            }), results.end());
        }
        if (results.empty()) { cout << tr("沒有符合條件的餐廳。\n", "No matching restaurants.\n"); return; }

        size_t pages = (results.size() + PAGE - 1) / PAGE;
        if (page >= pages) page = pages - 1;
        size_t start = page * PAGE;
        size_t end = min(results.size(), start + PAGE);

        title(tr("搜尋結果", "SEARCH RESULTS") + "  " + to_string(results.size()) + tr(" 間", " restaurants"));

        int d, m;
        if (filter.timed) { d = filter.day; m = filter.minute; } else now(d, m);

        string orderText = customOrder ? tr("最相符", "Best match") : sortModeName(filter.sort);
        cout << "  " << dayName(d) << " " << fmtTime(m) << "    " << tr("頁面 ", "Page ")
             << page + 1 << "/" << pages << "    " << tr("排序：", "Sort: ")
             << paint(orderText, "33") << "\n\n";

        printResultHeader();
        for (size_t i = start; i < end; ++i)
            printResultRow(*results[i], static_cast<int>(i - start + 1), d, m, profile);

        cout << '\n' << paint(tr("* 已收藏    需核對 = 資料仍待確認", "* Favorite    Check info = still being verified"), "90") << '\n';
        rule();
        cout << tr("[數字] 詳細資料  [N] 下一頁  [P] 上一頁\n[S] 更換排序  [R] 隨機推薦  [B] 返回\n",
                   "[Number] Details  [N] Next  [P] Previous\n[S] Sort  [R] Random Pick  [B] Back\n");

        string a = toLowerAscii(lineInput("> "));

        if (a == "b") return;

        if (a.empty()) {   // Enter：下一頁；最後一頁就離開
            if (page + 1 < pages) ++page; else return;
            continue;
        }
        if (a == "n") {
            if (page + 1 < pages) ++page;
            else cout << paint(tr("已經是最後一頁。\n", "You are already on the last page.\n"), "33");
            continue;
        }
        if (a == "p") {
            if (page > 0) --page;
            else cout << paint(tr("已經是第一頁。\n", "You are already on the first page.\n"), "33");
            continue;
        }
        if (a == "s") {
            try {
                filter.sort = selectSortMode(filter.timed);
                sortResultsLocalized(results, filter, english);
                customOrder = false;
                page = 0;
            }
            catch (const Back&) {}   // 取消排序：留在目前這一頁
            continue;
        }
        if (a == "r") {
            try { randomPick(results, q, profile, rng); } catch (const Back&) {}
            continue;
        }

        int choice = parseIntOr(a, -1);
        if (choice >= 1 && static_cast<size_t>(choice) <= end - start) {
            details(*results[start + choice - 1], profile);
            continue;
        }
        cout << paint(tr("無效選項，請依照畫面提示輸入。\n", "Invalid option. Please follow the menu.\n"), "31");
    }
}

// ============================================================
// 關鍵字搜尋
// ============================================================

void keywordSearch(const vector<Restaurant>& all, UserProfile& profile, mt19937& rng) {
    string key = input(tr("輸入中文、英文、代號、地址或類型：", "Name, ID, address or category: "));
    if (key.empty()) return;

    vector<pair<int, const Restaurant*>> hits;
    for (const auto& r : all) {
        int rank = -1;
        if (toLowerAscii(r.id) == toLowerAscii(key)) rank = 0;
        else if (containsIgnoreCase(r.name, key) || containsIgnoreCase(r.nameEn, key)) rank = 1;
        else if (containsIgnoreCase(r.foodType, key) || containsIgnoreCase(r.typeEn, key)) rank = 2;
        else if (containsIgnoreCase(r.area, key) || containsIgnoreCase(r.areaEn, key) ||
                 containsIgnoreCase(r.address, key) || containsIgnoreCase(r.note, key) ||
                 containsIgnoreCase(r.noteEn, key)) rank = 3;
        if (rank >= 0) hits.push_back({rank, &r});
    }
    stable_sort(hits.begin(), hits.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    if (!hits.empty() && hits.front().first == 0) { details(*hits.front().second, profile); return; }

    Results results;
    for (const auto& h : hits) results.push_back(h.second);
    showResults(results, Query(), profile, rng, false, true);
}

// ============================================================
// 排除名單、統計
// ============================================================

void manageExcluded(const vector<Restaurant>& all, UserProfile& profile) {
    while (true) {
        title(tr("不想吃的店家", "EXCLUDED RESTAURANTS"));
        vector<const Restaurant*> list;
        for (const auto& r : all) if (profile.excluded.count(r.id)) list.push_back(&r);

        if (list.empty()) { cout << tr("排除名單是空的。\n", "The exclusion list is empty.\n"); return; }
        for (size_t i = 0; i < list.size(); ++i) cout << i + 1 << ". " << nameOf(*list[i]) << '\n';

        cout << tr("\n[數字] 恢復指定店家\n[A] 全部恢復  [B] 返回\n",
                   "\n[Number] Restore a restaurant\n[A] Restore all  [B] Back\n");
        string a = toLowerAscii(lineInput("> "));
        if (a == "b") return;
        if (a == "a") { profile.excluded.clear(); return; }
        int idx = parseIntOr(a, -1);
        if (idx > 0 && static_cast<size_t>(idx) <= list.size()) profile.excluded.erase(list[idx - 1]->id);
        else cout << paint(tr("無效選項。\n", "Invalid option.\n"), "31");
    }
}

void statistics(const vector<Restaurant>& all, const UserProfile& profile) {
    int day, minute;
    now(day, minute);
    int openCount = 0, closingCount = 0, verifiedCount = 0, unknownCount = 0, overnightCount = 0, reviewCount = 0;
    map<string, int> categories;

    for (const auto& r : all) {
        int remaining = openRemaining(r, day, minute);
        if (remaining >= 0) { ++openCount; if (remaining <= 60) ++closingCount; }
        if (r.verified) ++verifiedCount;
        if (r.reviewRequired) ++reviewCount;
        if (r.slots.empty()) ++unknownCount;
        if (any_of(r.slots.begin(), r.slots.end(), [](const Slot& s) { return s.close > 1440; })) ++overnightCount;
        categories[typeOf(r)]++;
    }

    title(tr("餐廳資料統計", "RESTAURANT STATISTICS"));
    cout << tr("餐廳總數：", "Total restaurants: ") << all.size() << '\n';
    cout << tr("目前營業：", "Open now: ") << openCount << '\n';
    cout << tr("一小時內打烊：", "Closing within 1 hour: ") << closingCount << '\n';
    cout << tr("跨午夜店家：", "Overnight restaurants: ") << overnightCount << '\n';
    cout << tr("時間未知：", "Unknown hours: ") << unknownCount << '\n';
    cout << tr("資料已標記確認：", "Verified flags: ") << verifiedCount << '\n';
    cout << tr("仍待核對：", "Needs further checking: ") << reviewCount << '\n';
    cout << tr("收藏數量：", "Favorites: ") << profile.favorites.size() << '\n';

    title(tr("餐點類型分布", "CATEGORY DISTRIBUTION"));
    int maximum = 1;
    for (const auto& c : categories) maximum = max(maximum, c.second);
    for (const auto& c : categories)
        cout << "  " << padRight(c.first, 22) << paint(string(max(1, c.second * 28 / maximum), '#'), "33")
             << " " << c.second << '\n';

    lineInput(tr("\n按 Enter 返回...", "\nPress Enter to return..."));
}
