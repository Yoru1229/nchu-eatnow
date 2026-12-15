// data.h — 讀取 CSV、建立餐廳資料
#pragma once
#include <map>
#include <string>
#include <vector>
#include "types.h"

// 解析單一時段。close 比 open 小時視為跨午夜（22:00–02:00 → 22:00–26:00）。失敗回傳 false。
bool makeSlot(int weekday, const std::string& open, const std::string& close, Slot& out);

std::vector<std::string> splitCsv(const std::string& line);   // 支援雙引號與引號內的逗號

struct CsvTable {
    std::vector<std::map<std::string, std::string>> rows;
    std::vector<int> lines;   // 每一列對應原檔的行號，用來產生錯誤訊息
};
bool readCsv(const std::string& path, CsvTable& table);

// 找出放 restaurants.csv / hours.csv 的資料夾。
// hint 不為空就只找 hint；否則依序嘗試 data、.、../../data（從 bin/Debug 執行），以及執行檔旁的 data、執行檔所在資料夾、執行檔上兩層的 data。
// 找不到回傳空字串，tried 會記錄試過的位置。
std::string findDataDir(const std::string& hint, const char* argv0, std::vector<std::string>& tried);

// 載入全部資料。資料有問題的列會被略過，原因寫進 warnings。
bool loadData(const std::string& dir, std::vector<Restaurant>& all, std::vector<std::string>& warnings);
