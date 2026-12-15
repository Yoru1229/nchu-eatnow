// ============================================================
// NCHU Eat-Now 2.1 — Final Edition
// 中興大學雙語美食搜尋與推薦系統
//
// main.cpp      啟動、主選單
// features.*    各項功能流程（查詢、列表、詳細資料、隨機推薦）
// query.*       進階查詢邏輯（純邏輯，有自動測試）
// profile.*     收藏、排除名單、語言偏好
// language.*    中英文顯示文字
// ui.*          終端機輸入輸出
// data.*        CSV 讀取　　schedule.* 營業時間判斷　　util.* 小工具
// selftest.*    自動測試（eatnow --test）
//
// C++17
// ============================================================

#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "data.h"
#include "features.h"
#include "language.h"
#include "profile.h"
#include "query.h"
#include "schedule.h"
#include "selftest.h"
#include "types.h"
#include "ui.h"
#include "util.h"

using namespace std;

static void mainMenu(const vector<Restaurant>& all, UserProfile& profile) {
    mt19937 rng(random_device{}());

    while (true) {
        int d, m;
        now(d, m);
        int openCount = 0;
        for (const auto& r : all) if (isOpenAt(r, d, m)) ++openCount;

        cout << "\n\n";
        cout << paint("  =====   E A T   N O W   =====\n", "1;33");
        cout << paint("  N C H U   /   2 . 1\n", "1;36");
        cout << tr("  找美食，省時間，現在就吃。\n", "  Find Food. Save Time. Eat Now.\n");
        rule();
        cout << "  " << dayName(d) << " " << fmtTime(m) << "   |   " << all.size() << tr(" 間店家", " restaurants")
             << "   |   " << openCount << tr(" 間營業中", " open now") << '\n';
        rule();

        cout << paint(tr("\n  快速查詢\n", "\n  DISCOVER\n"), "1;36");
        cout << tr("   [1] 現在有哪些店有開\n   [2] 指定星期與時間\n   [3] 進階條件篩選\n   [4] 搜尋餐廳\n",
                   "   [1] Open Now\n   [2] Search by Day and Time\n   [3] Advanced Search\n   [4] Search Restaurants\n");
        cout << paint(tr("\n  個人化推薦\n", "\n  FOR YOU\n"), "1;36");
        cout << tr("   [5] 今天吃什麼？\n   [6] 我的最愛\n", "   [5] Surprise Me!\n   [6] My Favorites\n");
        cout << paint(tr("\n  更多功能\n", "\n  MORE\n"), "1;36");
        cout << tr("   [7] 所有餐廳\n   [8] 管理排除名單\n   [9] 餐廳統計\n",
                   "   [7] Browse Restaurants\n   [8] Manage Excluded Restaurants\n   [9] Statistics\n");
        cout << "\n   [L] English / 繁體中文\n";
        cout << tr("   [0] 離開\n", "   [0] Exit\n");
        rule();
        cout << paint(tr("  提示：輸入 B 返回上一層。\n", "  Tip: Enter B to go back.\n"), "90");

        string a = toLowerAscii(lineInput(tr("\n請選擇：", "\nYour choice: ")));

        try {
            if (a == "0") { cout << tr("下次見，吃得開心！\n", "See you next time. Enjoy your meal!\n"); return; }
            if (a == "l") {
                english = !english;
                if (!profile.saveLanguage()) cout << tr("無法儲存語言設定。\n", "Unable to save language preference.\n");
                continue;
            }
            if (a == "4") { keywordSearch(all, profile, rng); continue; }
            if (a == "8") { manageExcluded(all, profile); continue; }
            if (a == "9") { statistics(all, profile); continue; }

            Query q;
            if (a == "1") q = currentQuery();
            else if (a == "2") askTime(q);
            else if (a == "3") q = advancedQuery(all, true);
            else if (a == "5") q = recommendationQuery(all);    // 快速／條件／收藏推薦
            else if (a == "6") q.favoriteOnly = true;
            else if (a != "7") { cout << paint(tr("無效選項。\n", "Invalid option.\n"), "31"); continue; }

            Results result = searchRestaurants(all, q, profile.favorites, profile.excluded, english);

            if (!profile.excluded.empty())
                cout << tr("本次排除店家數量：", "Excluded this session: ") << profile.excluded.size() << '\n';

            if (a == "5") randomPick(result, q, profile, rng);
            else showResults(result, q, profile, rng);
        }
        catch (const Back&) {
            cout << tr("已返回主選單。\n", "Returned to the main menu.\n");
        }
    }
}

// 啟動時最多顯示 8 則資料警告，其餘只顯示數量
static void printWarnings(const vector<string>& warnings) {
    constexpr size_t LIMIT = 8;
    size_t count = min(warnings.size(), LIMIT);
    for (size_t i = 0; i < count; ++i) cerr << "[DATA] " << warnings[i] << '\n';
    if (warnings.size() > LIMIT)
        cerr << "[DATA] " << warnings.size() - LIMIT
             << " additional warnings not displayed.\n";
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    string directoryHint;
    bool testing = false, plain = false;
    int languageOverride = -1;

    for (int i = 1; i < argc; ++i) {
        string argument = argv[i];
        if (argument == "--test") testing = true;
        else if (argument == "--plain") plain = true;
        else if (argument == "--en") languageOverride = 1;
        else if (argument == "--zh") languageOverride = 0;
        else directoryHint = argument;
    }

    vector<string> tried;
    string directory = findDataDir(directoryHint, argv[0], tried);

    vector<Restaurant> restaurants;
    vector<string> warnings;
    bool loaded = !directory.empty() && loadData(directory, restaurants, warnings);

    printWarnings(warnings);

    if (testing) {
        if (!loaded) cerr << "CSV data unavailable. Running built-in tests only.\n";
        return runSelfTests(restaurants);
    }

    if (!loaded) {
        cerr << "Unable to load restaurant data.\n";
        for (const auto& path : tried) cerr << "  " << path << '\n';
        return 1;
    }

    colorEnabled = !plain && enableColor();

    UserProfile profile(directory);
    profile.load();
    if (languageOverride != -1) english = languageOverride == 1;

    mainMenu(restaurants, profile);
    return 0;
}
