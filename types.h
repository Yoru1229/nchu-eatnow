// types.h — 整個程式共用的資料結構
#pragma once
#include <string>
#include <vector>

// 某一天的一個營業時段。單位：分鐘，close 可超過 1440 表示跨午夜（例如 1620 = 次日 03:00）
struct Slot {
    int weekday;   // 1=週一 … 7=週日
    int open;
    int close;
};

struct Restaurant {
    std::string nameEn;
    std::string areaEn;
    std::string typeEn;
    std::string mapsUrl;
    std::string lastVerified;
    std::string noteEn;            // 英文備註（沒有就不在英文介面顯示備註）
    bool reviewRequired = false;   // 資料仍待核對，出發前請再確認

    std::string id, name, area, address, phone, foodType, closedDays, note, source;
    int priceMin = -1, priceMax = -1;   // -1 = 未知
    int priceLevel = 0;                 // 0 未知, 1 約100內, 2 101~200, 3 200以上
    bool verified = false;              // 資料是否已人工確認（restaurants.csv 的 verified 欄）
    std::vector<Slot> slots;
};

enum class SortMode { ById, ByPrice, ByPriceDesc, ByType, ByClosingSoon };

// 使用者的查詢條件
struct Filter {
    bool timed = false;       // 是否限定「某個時間要營業」
    int day = 1, minute = 0;  // timed 為 true 時有效
    int maxLevel = 0;         // 0 = 不限預算；1 = 100 元內；2 = 200 元內
    int minLevel = 0;         // 0 = 不限；3 = 只看 200 元以上（價位未知的店不列入）
    std::string type;         // 空 = 不限
    std::string area;         // 空 = 不限
    SortMode sort = SortMode::ById;
};
