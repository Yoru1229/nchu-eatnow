#include "util.h"
#include <iomanip>
#include <sstream>
using namespace std;

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

int parseTime(const string& s) {
    size_t p = s.find(':');
    if (p == string::npos) return -1;
    try {
        size_t u1, u2;
        string h = trim(s.substr(0, p)), m = trim(s.substr(p + 1));
        if (h.empty() || m.empty()) return -1;
        int hh = stoi(h, &u1), mm = stoi(m, &u2);
        if (u1 != h.size() || u2 != m.size() || hh < 0 || mm < 0 || mm > 59) return -1;
        if (hh > 48 || (hh == 48 && mm != 0))
            return -1;

        return hh * 60 + mm;
    } catch (...) { return -1; }
}

int parseIntOr(const string& s, int fallback) {
    string t = trim(s);
    if (t.empty()) return fallback;
    try { size_t u; int v = stoi(t, &u); return u == t.size() ? v : fallback; }
    catch (...) { return fallback; }
}

string fmtTime(int m) {
    if (m == 1440) return "24:00";
    bool next = m > 1440;
    if (next) m -= 1440;
    ostringstream o;
    if (next) o << "次日";
    o << setfill('0') << setw(2) << m / 60 << ":" << setw(2) << m % 60;
    return o.str();
}

string toLowerAscii(string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}

bool containsIgnoreCase(const string& text, const string& keyword) {
    return toLowerAscii(text).find(toLowerAscii(keyword)) != string::npos;
}

// UTF-8 字元的位元組數與顯示寬度：ASCII 與 2 位元組字元（如 ×、Ü）算 1 格，中文與全形算 2 格
static int charBytes(unsigned char c) { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }
static int charWidth(unsigned char c) { return c < 0xE0 ? 1 : 2; }

int displayWidth(const string& s) {
    int w = 0;
    for (size_t i = 0; i < s.size(); i += charBytes((unsigned char)s[i])) w += charWidth((unsigned char)s[i]);
    return w;
}

string padRight(const string& s, int width) {
    int w = displayWidth(s);
    return w >= width ? s : s + string(width - w, ' ');
}

string fitWidth(const string& s, int width) {
    if (displayWidth(s) <= width) return padRight(s, width);
    string out;
    int w = 0;
    for (size_t i = 0; i < s.size();) {
        int len = charBytes((unsigned char)s[i]);
        int cw = charWidth((unsigned char)s[i]);
        if (w + cw > width - 2) break;          // 留 2 格給 ".."
        out += s.substr(i, len);
        w += cw;
        i += len;
    }
    return out + ".." + string(width - 2 - w, ' ');
}
