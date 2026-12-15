#include "data.h"
#include <fstream>
#include "util.h"
using namespace std;

bool makeSlot(int weekday, const string& open, const string& close, Slot& out) {
    int o = parseTime(open), c = parseTime(close);
    if (weekday < 1 || weekday > 7 || o < 0 || c < 0 || o >= 1440) return false;
    if (c == o) return false;
    if (c < o) c += 1440;                 // 跨午夜
    if (c > 2880 || c <= o) return false;
    out = {weekday, o, c};
    return true;
}

vector<string> splitCsv(const string& line) {
    vector<string> out;
    string cur;
    bool inQ = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQ) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
                else inQ = false;
            } else cur += c;
        } else if (c == '"') inQ = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    out.push_back(cur);
    return out;
}

bool readCsv(const string& path, CsvTable& table) {
    ifstream in(path);
    if (!in) return false;
    string line;
    vector<string> header;
    bool first = true;
    int lineNo = 0;
    while (getline(in, line)) {
        ++lineNo;
        if (lineNo == 1 && line.size() >= 3 && (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF) line = line.substr(3);  // 去掉 BOM
        if (trim(line).empty()) continue;
        auto f = splitCsv(line);
        if (first) { header = f; for (auto& h : header) h = trim(h); first = false; continue; }
        map<string, string> row;
        for (size_t i = 0; i < header.size(); ++i) row[header[i]] = i < f.size() ? f[i] : "";
        table.rows.push_back(row);
        table.lines.push_back(lineNo);
    }
    return true;
}

string findDataDir(const string& hint, const char* argv0, vector<string>& tried) {
    vector<string> candidates;
    if (!hint.empty()) {
        candidates.push_back(hint);
    } else {
        candidates = {"data", ".", "../../data"};      // ../../data：從 bin/Debug 或 bin/Release 執行時
        string exe = argv0 ? argv0 : "";
        size_t p = exe.find_last_of("/\\");
        if (p != string::npos) {
            string exeDir = exe.substr(0, p);
            candidates.push_back(exeDir + "/data");
            candidates.push_back(exeDir);
            candidates.push_back(exeDir + "/../../data");
        }
    }
    for (const string& d : candidates) {
        tried.push_back(d);
        if (ifstream(d + "/restaurants.csv")) return d;
    }
    return "";
}

static string cell(const map<string, string>& row, const string& key) {
    auto it = row.find(key);
    return it == row.end() ? "" : trim(it->second);
}

// 由平均價格推算價位等級：100 元以下 = 1，200 元以下 = 2，其餘 = 3
static int levelFromPrice(int avg) { return avg <= 100 ? 1 : avg <= 200 ? 2 : 3; }

bool loadData(const string& dir, vector<Restaurant>& all, vector<string>& warnings) {
    CsvTable rt, ht;
    if (!readCsv(dir + "/restaurants.csv", rt)) { warnings.push_back("無法開啟 " + dir + "/restaurants.csv"); return false; }
    if (!readCsv(dir + "/hours.csv", ht))       { warnings.push_back("無法開啟 " + dir + "/hours.csv"); return false; }

    map<string, size_t> index;   // id → all 的位置
    for (size_t i = 0; i < rt.rows.size(); ++i) {
        const auto& r = rt.rows[i];
        string where = "restaurants.csv 第 " + to_string(rt.lines[i]) + " 行：";
        
        Restaurant x;

        x.nameEn = cell(r, "name_en");
        x.areaEn = cell(r, "area_en");
        x.typeEn = cell(r, "food_type_en");
        x.mapsUrl = cell(r, "maps_url");
        x.lastVerified = cell(r, "last_verified");
        x.noteEn = cell(r, "note_en");
        x.reviewRequired = cell(r, "review_required") == "1";

        x.id = cell(r, "id");               x.name = cell(r, "name");
        x.area = cell(r, "area");           x.foodType = cell(r, "food_type");
        x.address = cell(r, "address");     x.phone = cell(r, "phone");
        x.closedDays = cell(r, "closed_days");
        x.note = cell(r, "note");           x.source = cell(r, "source");
        x.priceMin = parseIntOr(cell(r, "price_min"), -1);
        x.priceMax = parseIntOr(cell(r, "price_max"), -1);
        x.priceLevel = parseIntOr(cell(r, "price_level"), 0);
        x.verified = cell(r, "verified") == "1";
        // 有價格區間時，等級一律由平均價格計算，避免 price_level 欄與實際價格不一致
        if (x.priceMin >= 0 && x.priceMax >= 0) x.priceLevel = levelFromPrice((x.priceMin + x.priceMax) / 2);
        if (x.id.empty() || x.name.empty()) { warnings.push_back(where + "缺少 id 或店名，已略過"); continue; }
        if (index.count(x.id)) { warnings.push_back(where + "代號 " + x.id + " 重複，已略過"); continue; }
        index[x.id] = all.size();
        all.push_back(x);
    }

    for (size_t i = 0; i < ht.rows.size(); ++i) {
        const auto& h = ht.rows[i];
        string where = "hours.csv 第 " + to_string(ht.lines[i]) + " 行：";
        string id = cell(h, "restaurant_id");
        auto it = index.find(id);
        if (it == index.end()) { warnings.push_back(where + "找不到店家代號「" + id + "」"); continue; }
        Slot s;
        if (!makeSlot(parseIntOr(cell(h, "weekday"), 0), cell(h, "open"), cell(h, "close"), s)) {
            warnings.push_back(where + id + " 的星期或時間格式錯誤（" + cell(h, "weekday") + " " + cell(h, "open") + "–" + cell(h, "close") + "）");
            continue;
        }
        all[it->second].slots.push_back(s);
    }

    string missing; int n = 0;
    for (const auto& r : all) if (r.slots.empty()) { if (n++ < 5) missing += (missing.empty() ? "" : "、") + r.name; }
    if (n) warnings.push_back(to_string(n) + " 間店沒有任何營業時間資料（" + missing + (n > 5 ? " 等" : "") + "），查詢時會顯示「營業時間未知」");

    return !all.empty();
}
