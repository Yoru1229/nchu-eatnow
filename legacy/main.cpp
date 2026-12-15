// NCHU Eat-Now：中興大學周邊餐廳營業時間查詢系統
//
// 編譯：g++ -std=c++17 -O2 -o eatnow *.cpp
// 執行：eatnow [資料夾路徑]        （沒指定時會自動尋找 data 資料夾或目前資料夾）
// 測試：eatnow --test
// 關閉顏色：eatnow --plain
//
// 檔案分工：
//   types.h      資料結構            util.*      字串／時間小工具
//   data.*       讀 CSV、載入資料    schedule.*  營業判斷、篩選、排序
//   ui.*         輸入與顯示          features.*  選單上的各項功能
//   selftest.*   自我測試            main.cpp    啟動流程與主選單
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "data.h"
#include "features.h"
#include "selftest.h"
#include "ui.h"
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

static void printWarnings(const vector<string>& warnings) {
    const size_t LIMIT = 8;
    for (size_t i = 0; i < warnings.size() && i < LIMIT; ++i) cerr << "提醒：" << warnings[i] << "\n";
    if (warnings.size() > LIMIT) cerr << "提醒：…另有 " << warnings.size() - LIMIT << " 則\n";
}

static void runMenu(const vector<Restaurant>& all) {
    mt19937 rng(random_device{}());
    while (true) {
        printMainMenu();
        try {
            int choice = promptInt("請選擇：", 0, 7);
            cout << "\n";
            switch (choice) {
                case 0: cout << "再見，吃得開心！\n"; return;
                case 1: listMatches(all, filterNow(), rng); break;
                case 2: listMatches(all, filterAtPromptedTime(), rng); break;
                case 3: listMatches(all, buildFilter(all, true, true), rng); break;
                case 4: lookupShop(all); break;
                case 5: randomPick(all, buildFilter(all, true, false), rng); break;
                case 6: listMatches(all, Filter(), rng); break;
                case 7: {
                    int n = resetExcluded();
                    cout << (n ? "已清空名單，恢復 " + to_string(n) + " 間店。" : string("名單本來就是空的。")) << "\n";
                    break;
                }
            }
        } catch (const GoBack&) {
            cout << "（已返回主選單）\n";
        }
    }
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    string dirHint;
    bool test = false, plain = false;
    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if (a == "--test") test = true;
        else if (a == "--plain") plain = true;      // 關閉顏色（終端機顯示亂碼時使用）
        else dirHint = a;
    }

    vector<string> tried;
    string dir = findDataDir(dirHint, argv[0], tried);
    vector<Restaurant> all;
    vector<string> warnings;
    bool ok = !dir.empty() && loadData(dir, all, warnings);
    printWarnings(warnings);

    if (test) {
        if (!ok) cout << "（沒有載入 CSV，只執行內建邏輯測試）\n";
        return runSelfTests(all);
    }
    if (dir.empty()) {
        cerr << "找不到 restaurants.csv。已嘗試的位置：\n";
        for (const auto& t : tried) cerr << "  " << t << "\n";
        cerr << "請把 restaurants.csv 和 hours.csv 放進 data 資料夾，或在執行時指定資料夾路徑。\n";
        return 1;
    }
    if (!ok) { cerr << "資料載入失敗（資料夾：" << dir << "）。\n"; return 1; }

    g_useColor = !plain && enableAnsi();
    printBanner(all.size());
    runMenu(all);
    return 0;
}
