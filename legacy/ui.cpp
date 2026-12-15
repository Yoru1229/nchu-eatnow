#include "ui.h"
#include <climits>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include "schedule.h"
#include "util.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#endif
using namespace std;

// ============================== 顏色與版面 ==============================
bool g_useColor = false;

bool enableAnsi() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h == INVALID_HANDLE_VALUE || !GetConsoleMode(h, &mode)) return false;   // 例如輸出被導向到檔案
    return SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    return isatty(1) && !getenv("NO_COLOR");
#endif
}

string paint(const string& s, const char* code) {
    return g_useColor ? string("\033[") + code + "m" + s + "\033[0m" : s;
}

void printBanner(size_t shopCount) {
    // 每個字母 5×5 像素，'#' 是亮的點；一個像素畫成兩格寬，看起來才是正方形
    static const char* glyph[6][5] = {
        {"#####", "#....", "####.", "#....", "#####"},   // E
        {".###.", "#...#", "#####", "#...#", "#...#"},   // A
        {"#####", "..#..", "..#..", "..#..", "..#.."},   // T
        {"#...#", "##..#", "#.#.#", "#..##", "#...#"},   // N
        {".###.", "#...#", "#...#", "#...#", ".###."},   // O
        {"#...#", "#...#", "#.#.#", "##.##", "#...#"},   // W
    };
    static const char* rowColor[5] = {"38;5;196", "38;5;202", "38;5;208", "38;5;214", "38;5;220"};
    cout << "\n";
    for (int row = 0; row < 5; ++row) {
        string line = "  ";
        for (int g = 0; g < 6; ++g) {
            if (g == 3) line += "    ";   // 單字之間的空隔
            for (int col = 0; col < 5; ++col) line += glyph[g][row][col] == '#' ? "██" : "  ";
            line += "  ";
        }
        cout << paint(line, rowColor[row]) << "\n";
    }
    cout << "\n  " << paint("NCHU 興大周邊餐廳查詢", "1") << "  " << paint("｜ 已載入 " + to_string(shopCount) + " 間店家", "90") << "\n";

    int d, m;
    nowOfSystem(d, m);
    cout << "  " << paint(string("現在是 ") + weekdayName(d) + " " + fmtTime(m) + "，今天吃什麼？", "90") << "\n";
}

void printMainMenu() {
    const string rule = paint("  ──────────────────────────────────────────", "90");
    auto item = [](const char* key, const char* text) {
        cout << "   " << paint(string("[") + key + "]", "1;33") << " " << text << "\n";
    };
    cout << "\n" << rule << "\n  " << paint("主選單", "1;36") << "\n" << rule << "\n";
    item("1", "現在有哪些店有開");
    item("2", "指定時間查詢（例如：週五 23:30）");
    item("3", "條件篩選（時間／預算／類型／區域／排序）");
    item("4", "查詢店家營業時間與公休日");
    item("5", "隨機推薦（可重抽、可排除不想吃的店）");
    item("6", "列出所有店家");
    item("7", "清空「今天不想吃」名單");
    item("0", "離開");
    cout << rule << "\n  " << paint("提示：任何畫面輸入 b 都可以返回上一步", "90") << "\n";
}

// ============================== 輸入 ==============================
string promptLine(const string& msg) {
    cout << msg << flush;
    string s;
    if (!getline(cin, s)) { cout << "\n再見！\n"; exit(0); }
    return trim(s);
}

bool isBackInput(const string& s) { return s == "b" || s == "B"; }

int promptInt(const string& msg, int lo, int hi) {
    while (true) {
        string line = promptLine(msg);
        if (isBackInput(line)) throw GoBack();
        int v = parseIntOr(line, INT_MIN);
        if (v >= lo && v <= hi) return v;
        cout << "請輸入 " << lo << " 到 " << hi << " 之間的數字。\n";
    }
}

int promptWeekday() { return promptInt("星期（1=週一 … 7=週日）：", 1, 7); }

int promptTime() {
    while (true) {
        string line = promptLine("時間（24 小時制，例如 18:30，b 返回）：");
        if (isBackInput(line)) throw GoBack();
        int m = parseTime(line);
        if (m >= 0 && m < 1440) return m;
        cout << "格式不對，請輸入 HH:MM，例如 08:00 或 22:15。\n";
    }
}

void nowOfSystem(int& day, int& minute) {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    day = lt->tm_wday == 0 ? 7 : lt->tm_wday;
    minute = lt->tm_hour * 60 + lt->tm_min;
}

// ============================== 顯示 ==============================
const char* weekdayName(int d) {
    static const char* names[] = {"", "週一", "週二", "週三", "週四", "週五", "週六", "週日"};
    return (d >= 1 && d <= 7) ? names[d] : "";
}

string levelText(int lv) {
    switch (lv) {
        case 1: return "約100元內";
        case 2: return "約101~200元";
        case 3: return "200元以上";
        default: return "價位未知";
    }
}

string priceText(const Restaurant& r) {
    if (r.priceMin >= 0 && r.priceMax >= 0)
        return r.priceMin == r.priceMax ? to_string(r.priceMin) + "元"
                                        : to_string(r.priceMin) + "~" + to_string(r.priceMax) + "元";
    return levelText(r.priceLevel);
}

void describeTime(const Filter& f) {
    if (f.timed) cout << "查詢時間：" << weekdayName(f.day) << " " << fmtTime(f.minute) << "\n";
}

string statusText(const Restaurant& r, const Filter* f, bool showNow) {
    if (f && f->timed) {
        int rem = openRemaining(r, f->day, f->minute);
        return (rem >= 0 && rem <= 60) ? paint(to_string(rem) + " 分鐘後打烊", "33") : "";
    }
    if (!showNow) return "";
    int d, m;
    nowOfSystem(d, m);
    if (r.slots.empty()) return paint("營業時間未知", "33");
    return isOpenAt(r, d, m) ? paint("● 營業中", "32") : paint("○ 休息中", "90");
}

// 列表各欄的顯示寬度（中文一個字佔 2 格）；視窗太窄時可以把 W_NAME 調小
static const int W_ID = 6, W_NAME = 24, W_AREA = 10, W_TYPE = 8, W_PRICE = 11;

void printListHeader() {
    cout << "  " << paint(padRight("代號", W_ID) + " " + padRight("店名", W_NAME) + " " + padRight("區域", W_AREA) + " " +
                          padRight("類型", W_TYPE) + " " + padRight("價位", W_PRICE) + " " + padRight("資料", 6) + " 營業狀態", "90")
         << "\n";
}

void printLine(const Restaurant& r, const Filter* f, bool showNow) {
    cout << "  " << paint(padRight("[" + r.id + "]", W_ID), "90") << " " << paint(fitWidth(r.name, W_NAME), "1") << " "
         << fitWidth(r.area, W_AREA) << " " << fitWidth(r.foodType, W_TYPE) << " " << fitWidth(priceText(r), W_PRICE) << " "
         << (r.verified ? paint("已確認", "32") : paint("未確認", "90")) << " " << statusText(r, f, showNow) << "\n";
}

void printDetail(const Restaurant& r) {
    cout << "\n" << paint("==== " + r.name + " (" + r.id + ") ====", "1;36") << "\n";
    cout << "區域：" << r.area << "\n";
    cout << "類型：" << r.foodType << "\n";
    cout << "價位：" << priceText(r);
    if (r.priceMin >= 0 && r.priceMax >= 0) cout << "（" << levelText(r.priceLevel) << "）";
    cout << "\n";
    cout << "地址：" << (r.address.empty() ? "（未知）" : r.address) << "\n";
    cout << "電話：" << (r.phone.empty() ? "（未知）" : r.phone) << "\n";
    cout << "營業時間：\n";
    for (int d = 1; d <= 7; ++d) cout << "  " << weekdayName(d) << "  " << hoursOfDay(r, d) << "\n";
    if (!r.closedDays.empty()) cout << "公休日：" << r.closedDays << "\n";
    if (!r.note.empty()) cout << "備註：" << r.note << "\n";
    if (!r.source.empty()) cout << "資料來源：" << r.source << "\n";
    cout << "資料狀態：" << (r.verified ? paint("已確認", "32") : paint("未確認（建議出發前再查一次）", "33")) << "\n";
}
