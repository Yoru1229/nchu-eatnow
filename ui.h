// ui.h — 終端機輸入輸出（顏色、輸入防呆、標題、營業狀態顯示）
#pragma once
#include <string>
#include "types.h"

extern bool colorEnabled;

struct Back {};   // 使用者輸入 B 時丟出，由上一層接住

std::string paint(const std::string& text, const std::string& code);
bool enableColor();

std::string lineInput(const std::string& prompt);   // 讀一行；輸入結束(EOF)時直接離開程式
std::string input(const std::string& prompt);       // 同上，但輸入 B 會 throw Back
int number(const std::string& prompt, int low, int high);

void rule();
void title(const std::string& text);
void now(int& day, int& minute);                    // 目前的星期(1-7)與分鐘

std::string statusOf(const Restaurant& r, int day, int minute);      // 已上色的營業狀態
std::string activeHours(const Restaurant& r, int day, int minute);   // 目前正在營業的那一個時段
