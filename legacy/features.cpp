#include "features.h"
#include <algorithm>
#include <iostream>
#include <set>
#include "schedule.h"
#include "ui.h"
#include "util.h"
using namespace std;

// ============================== 今天不想吃的店 ==============================
// 存店家代號。程式執行期間有效，主選單 [7] 可以清空。
static set<string> g_excluded;

int resetExcluded() {
    int n = (int)g_excluded.size();
    g_excluded.clear();
    return n;
}

// 符合條件、而且沒被標成「今天不想吃」的店
static vector<const Restaurant*> findVisible(const vector<Restaurant>& all, const Filter& f) {
    auto hits = findMatches(all, f);
    hits.erase(remove_if(hits.begin(), hits.end(),
                         [](const Restaurant* r) { return g_excluded.count(r->id) > 0; }),
               hits.end());
    return hits;
}

static void noteExcluded() {
    if (!g_excluded.empty())
        cout << paint("（「今天不想吃」名單有 " + to_string(g_excluded.size()) + " 間店不會出現，主選單 [7] 可清空）", "90") << "\n";
}

// ============================== 建立查詢條件 ==============================
Filter filterNow() {
    Filter f;
    f.timed = true;
    nowOfSystem(f.day, f.minute);
    return f;
}

// 問星期，再問時間。在時間那題輸入 b 會回到星期；在星期那題輸入 b 會丟出 GoBack 給呼叫者。
static void promptDayAndTime(Filter& f) {
    f.timed = true;
    int stage = 0;
    while (stage < 2) {
        try {
            if (stage == 0) f.day = promptWeekday();
            else f.minute = promptTime();
            ++stage;
        } catch (const GoBack&) {
            if (stage == 0) throw;
            --stage;
        }
    }
}

Filter filterAtPromptedTime() {
    Filter f;
    promptDayAndTime(f);
    return f;
}

static void pickTime(Filter& f) {
    while (true) {
        f.timed = false;
        cout << "時間：1) 現在  2) 指定星期與時間  3) 不限\n";
        int c = promptInt("選擇 (1-3)：", 1, 3);        // 這題按 b：交給 buildFilter 處理
        if (c == 1) { f.timed = true; nowOfSystem(f.day, f.minute); return; }
        if (c == 3) return;
        try { promptDayAndTime(f); return; }
        catch (const GoBack&) {}                       // 在星期那題按 b：回到上面的時間選單
    }
}

static void pickBudget(Filter& f) {
    cout << "預算：0) 不限  1) 約100元內  2) 約200元內  3) 200元以上\n";
    int c = promptInt("選擇 (0-3)：", 0, 3);
    f.maxLevel = c == 3 ? 0 : c;
    f.minLevel = c == 3 ? 3 : 0;
}

// 列出 options 讓使用者選一個，0 = 不限（回傳空字串）
static string chooseFrom(const string& title, const set<string>& options) {
    vector<string> v(options.begin(), options.end());
    cout << title << "：0) 不限";
    for (size_t i = 0; i < v.size(); ++i) cout << "  " << i + 1 << ") " << v[i];
    cout << "\n";
    int c = promptInt("選擇：", 0, (int)v.size());
    return c == 0 ? "" : v[c - 1];
}

static void pickSort(Filter& f) {
    struct Opt { const char* label; SortMode mode; };
    vector<Opt> opts = {{"預設", SortMode::ById}, {"價位低到高", SortMode::ByPrice},
                        {"價位高到低", SortMode::ByPriceDesc}, {"依類型分組", SortMode::ByType}};
    if (f.timed) opts.push_back({"快打烊的在前", SortMode::ByClosingSoon});
    cout << "排序：";
    for (size_t i = 0; i < opts.size(); ++i) cout << (i ? "  " : "") << i + 1 << ") " << opts[i].label;
    cout << "\n";
    int s = promptInt("選擇：", 1, (int)opts.size());
    f.sort = opts[s - 1].mode;
}

Filter buildFilter(const vector<Restaurant>& all, bool askTime, bool askSort) {
    set<string> types, areas;
    for (const auto& r : all) { types.insert(r.foodType); areas.insert(r.area); }

    enum Step { TIME, BUDGET, TYPE, AREA, SORT };
    vector<Step> steps;
    if (askTime) steps.push_back(TIME);
    steps.push_back(BUDGET);
    steps.push_back(TYPE);
    steps.push_back(AREA);
    if (askSort) steps.push_back(SORT);

    Filter f;
    cout << "（每一題都可以輸入 b 回到上一題）\n";
    size_t i = 0;
    while (i < steps.size()) {
        try {
            switch (steps[i]) {
                case TIME:   pickTime(f); break;
                case BUDGET: pickBudget(f); break;
                case TYPE:   f.type = chooseFrom("類型", types); break;
                case AREA:   f.area = chooseFrom("區域", areas); break;
                case SORT:   pickSort(f); break;
            }
            ++i;
        } catch (const GoBack&) {
            if (i == 0) throw;   // 第一題再按 b：回主選單
            --i;
        }
    }
    return f;
}

// ============================== 隨機推薦 ==============================
static bool isQuit(const string& s) { return s == "q" || s == "Q" || isBackInput(s); }

// 從 pool 一直抽，抽過的不會再出現，直到使用者滿意或抽完。
// 輸入 x 會把這間加入「今天不想吃」名單，之後的列表與抽籤都不再出現。
static void drawLoop(vector<const Restaurant*> pool, const Filter& f, mt19937& rng) {
    cout << "（從 " << pool.size() << " 間符合的店中抽）\n";
    while (true) {
        size_t idx = uniform_int_distribution<size_t>(0, pool.size() - 1)(rng);
        const Restaurant& pick = *pool[idx];
        pool.erase(pool.begin() + idx);

        cout << paint("今天就吃這間吧：", "1;33") << "\n";
        cout << "  " << paint(pick.name, "1") << " " << paint("[" + pick.id + "]", "90") << "\n";
        cout << "  " << pick.area << " ｜ " << pick.foodType << " ｜ " << priceText(pick) << " ｜ "
             << (pick.verified ? "資料已確認" : "資料未確認");
        string st = statusText(pick, &f, true);
        if (!st.empty()) cout << " ｜ " << st;
        cout << "\n";
        cout << "  地址：" << (pick.address.empty() ? "（未知）" : pick.address) << "\n";
        if (f.timed) cout << "  當天營業時間：" << hoursOfDay(pick, f.day) << "\n";

        if (pool.empty()) { cout << "符合條件的店都抽過了！\n"; return; }
        string a = promptLine("[Enter] 再抽一次（不會重複，剩 " + to_string(pool.size()) +
                              " 間）　[x] 今天不想吃這間　[q] 就吃這間：");
        if (a == "x" || a == "X") {
            g_excluded.insert(pick.id);
            cout << paint("好，今天不會再出現「" + pick.name + "」。", "90") << "\n";
        } else if (isQuit(a)) {
            cout << paint("好，就決定吃這間，吃得開心！", "32") << "\n";
            return;
        }
        cout << "\n";
    }
}

void randomPick(const vector<Restaurant>& all, const Filter& f, mt19937& rng) {
    describeTime(f);
    auto pool = findVisible(all, f);
    noteExcluded();
    if (pool.empty()) { cout << "沒有符合條件的店可以推薦，換個條件試試。\n"; return; }
    drawLoop(pool, f, rng);
}

// ============================== 列表 ==============================
void listMatches(const vector<Restaurant>& all, const Filter& query, mt19937& rng) {
    Filter f = query;              // 排序方式可以在列表中切換，所以複製一份
    const size_t PAGE = 20;
    describeTime(f);

    while (true) {                 // 換排序或排除店家後，重新從第一頁列出
        auto hits = findVisible(all, f);
        if (hits.empty()) {
            cout << "沒有符合條件的店家。可以放寬預算、類型或時間再試試。\n";
            noteExcluded();
            return;
        }
        sortResults(hits, f);

        if (!f.timed) {
            int d, m;
            nowOfSystem(d, m);
            cout << "（營業狀態以目前時間 " << weekdayName(d) << " " << fmtTime(m) << " 計算）\n";
        }
        cout << paint("符合的店家：", "1;36") << "\n";
        printListHeader();

        bool refresh = false;
        size_t shown = 0;
        while (shown < hits.size() && !refresh) {
            size_t end = min(hits.size(), shown + PAGE);
            for (size_t i = shown; i < end; ++i) printLine(*hits[i], &f, !f.timed);
            shown = end;
            bool last = shown == hits.size();

            if (last) {
                cout << "共 " << hits.size() << " 間。";
                if (f.maxLevel > 0) {
                    auto unknown = count_if(hits.begin(), hits.end(), [](const Restaurant* r) { return r->priceLevel == 0; });
                    if (unknown) cout << "（其中 " << unknown << " 間價位未知，仍列出供參考）";
                }
                cout << "\n";
                noteExcluded();
            } else {
                cout << paint("—— 已顯示 " + to_string(shown) + " / " + to_string(hits.size()) + " 間 ——", "90") << "\n";
            }

            if (last && hits.size() < 2) return;
            string prompt = last ? "[r] 隨機挑一間　[s] 換排序　[Enter] 回主選單："
                                 : "[Enter] 下一頁　[r] 從全部符合的店隨機挑一間　[s] 換排序　[q] 結束：";
            while (true) {
                string a = promptLine(prompt);
                if (a == "r" || a == "R") {
                    size_t before = g_excluded.size();
                    cout << "\n";
                    drawLoop(hits, f, rng);
                    cout << "\n";
                    if (g_excluded.size() != before) { refresh = true; break; }   // 有店被排除：重新列出
                    continue;
                }
                if (a == "s" || a == "S") {
                    try { pickSort(f); refresh = true; break; }
                    catch (const GoBack&) { continue; }                           // 排序題按 b：留在這一頁
                }
                if (isQuit(a)) return;
                if (a.empty()) {
                    if (last) return;
                    break;                                                        // 下一頁
                }
                cout << "請輸入 r、s、q，或直接按 Enter。\n";
            }
        }
        if (!refresh) return;
        cout << "\n";
    }
}

// ============================== 查詢店家 ==============================
void lookupShop(const vector<Restaurant>& all) {
    string kw = promptLine("輸入店名、代號（如 R003）、類型、路名或關鍵字（b 返回）：");
    if (kw.empty()) return;
    if (isBackInput(kw)) throw GoBack();

    // rank 越小越相關：代號 > 店名 > 類型 > 備註、區域或地址
    struct Hit { const Restaurant* r; int rank; };
    vector<Hit> hits;
    for (const auto& r : all) {
        int rank = -1;
        if (toLowerAscii(r.id) == toLowerAscii(kw)) rank = 0;
        else if (containsIgnoreCase(r.name, kw)) rank = 1;
        else if (containsIgnoreCase(r.foodType, kw)) rank = 2;
        else if (containsIgnoreCase(r.note, kw) || containsIgnoreCase(r.area, kw) || containsIgnoreCase(r.address, kw)) rank = 3;
        if (rank >= 0) hits.push_back({&r, rank});
    }
    if (hits.empty()) { cout << "找不到「" << kw << "」。\n"; return; }
    stable_sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.rank < b.rank; });

    if (hits.size() == 1 || hits[0].rank == 0) { printDetail(*hits[0].r); return; }

    const size_t LIMIT = 15;
    size_t shown = min(hits.size(), LIMIT);
    cout << "找到 " << hits.size() << " 間：\n";
    for (size_t i = 0; i < shown; ++i)
        cout << "  " << i + 1 << ") " << hits[i].r->name << " (" << hits[i].r->id << ") ｜" << hits[i].r->foodType << "\n";
    if (hits.size() > shown) cout << "  …只列出前 " << shown << " 間，可以輸入更精確的關鍵字。\n";
    int c = promptInt("要看哪一間？(0 取消)：", 0, (int)shown);
    if (c > 0) printDetail(*hits[c - 1].r);
}
