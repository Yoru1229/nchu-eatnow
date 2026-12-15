// util.h — 與資料無關的小工具（字串、時間格式）
#pragma once
#include <string>

std::string trim(const std::string& s);
int parseTime(const std::string& s);                 // "HH:MM" → 分鐘；失敗回傳 -1（小時可大於 24）
int parseIntOr(const std::string& s, int fallback);  // 整串都是整數才成功
std::string fmtTime(int minutes);                    // 分鐘 → "HH:MM"，跨午夜顯示「次日」
std::string toLowerAscii(std::string s);             // 只轉英文字母，中文不受影響
bool containsIgnoreCase(const std::string& text, const std::string& keyword);
int displayWidth(const std::string& s);                  // 終端機上的顯示寬度（中文算 2 格）
std::string padRight(const std::string& s, int width);   // 右邊補空白到 width 格（太長不截斷）
std::string fitWidth(const std::string& s, int width);   // 補空白或截斷，結果剛好 width 格
