#include "ui.h"
#include <climits>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include "language.h"
#include "schedule.h"
#include "util.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#endif
using namespace std;

bool colorEnabled = false;

string paint(const string& text, const string& code) {
    if (!colorEnabled) return text;
    return "\033[" + code + "m" + text + "\033[0m";
}

bool enableColor() {
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (!GetConsoleMode(output, &mode)) return false;
    return SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    return isatty(1) && !getenv("NO_COLOR");
#endif
}

string lineInput(const string& prompt) {
    cout << prompt << flush;
    string s;
    if (!getline(cin, s)) { cout << '\n'; exit(0); }
    return trim(s);
}

string input(const string& prompt) {
    string s = lineInput(prompt);
    if (toLowerAscii(s) == "b") throw Back();
    return s;
}

int number(const string& prompt, int low, int high) {
    while (true) {
        string s = input(prompt);
        int n = parseIntOr(s, INT_MIN);
        if (n >= low && n <= high) return n;
        cout << paint(tr("請輸入有效數字：", "Enter a number from "), "31")
             << low << " - " << high << '\n';
    }
}

void rule() { cout << paint(string(78, '-'), "90") << '\n'; }

void title(const string& text) {
    cout << '\n';
    rule();
    cout << "  " << paint(text, "1;36") << '\n';
    rule();
}

void now(int& day, int& minute) {
    time_t t = time(nullptr);
    tm* local = localtime(&t);
    if (!local) { day = 1; minute = 0; return; }
    day = local->tm_wday == 0 ? 7 : local->tm_wday;
    minute = local->tm_hour * 60 + local->tm_min;
}

string statusOf(const Restaurant& r, int day, int minute) {
    if (r.slots.empty()) return paint(tr("時間未知", "Unknown"), "33");
    int remaining = openRemaining(r, day, minute);
    if (remaining < 0) return paint(tr("休息中", "Closed"), "90");
    if (remaining <= 60)
        return paint(to_string(remaining) + tr(" 分鐘後打烊", " min left"), "33");
    return paint(tr("營業中", "Open"), "32");
}

string activeHours(const Restaurant& r, int day, int minute) {
    int previous = day == 1 ? 7 : day - 1;
    for (const auto& s : r.slots) {
        bool today = s.weekday == day && s.open <= minute && minute < s.close;
        bool overnight = s.weekday == previous && s.close > 1440 && minute + 1440 < s.close;
        if (today || overnight)
            return dayName(s.weekday) + " " + timeText(s.open) + " - " + timeText(s.close);
    }
    return tr("休息中", "Closed");
}
