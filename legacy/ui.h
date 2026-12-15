// ui.h — 輸入提示與畫面顯示（不含任何查詢邏輯）
#pragma once
#include <string>
#include "types.h"

// ---- 彩色輸出與版面 ----
extern bool g_useColor;                                     // 終端機支援顏色才會是 true（見 enableAnsi）
bool enableAnsi();                                          // 嘗試開啟終端機的 ANSI 顏色；成功回傳 true
std::string paint(const std::string& s, const char* code);  // 包上顏色碼，例如 "1;33"；不支援顏色時原樣回傳
void printBanner(size_t shopCount);                         // 像素風開機畫面
void printMainMenu();                                       // 主選單畫面

// ---- 輸入 ----
struct GoBack {};   // 使用者輸入 b：回到上一步（由 promptInt / promptTime 丟出）
bool isBackInput(const std::string& s);                    // 輸入是否為 b / B
std::string promptLine(const std::string& msg);            // 輸入結束(EOF)時會直接離開程式
int promptInt(const std::string& msg, int lo, int hi);     // 重複詢問直到輸入 lo~hi 的整數
int promptWeekday();                                       // 1=週一 … 7=週日
int promptTime();                                          // 回傳 0~1439 分鐘
void nowOfSystem(int& day, int& minute);                   // 讀取目前系統時間

// ---- 顯示 ----
const char* weekdayName(int day);
std::string levelText(int level);
std::string priceText(const Restaurant& r);
void describeTime(const Filter& f);                        // 印出「查詢時間：週五 23:30」
// 營業狀態文字（含顏色）：限定時間時為「N 分鐘後打烊」或空字串；否則依目前時間顯示營業中／休息中
std::string statusText(const Restaurant& r, const Filter* f, bool showNow);
void printListHeader();                                    // 列表的表頭，欄位與 printLine 對齊
// 一行摘要。showNow 為 true 且沒有限定時間時，會加上「營業中／休息中」（依目前系統時間）
void printLine(const Restaurant& r, const Filter* f = nullptr, bool showNow = false);
void printDetail(const Restaurant& r);                     // 完整資料
