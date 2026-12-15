// profile.h — 使用者的收藏、排除名單與語言偏好
#pragma once
#include <set>
#include <string>
#include "types.h"

class UserProfile {
private:
    std::string directory;

public:
    std::set<std::string> favorites;   // 會存檔（favorites.txt）
    std::set<std::string> excluded;    // 只在本次執行有效

    explicit UserProfile(const std::string& dir) : directory(dir) {}

    void load();
    bool saveLanguage() const;
    bool saveFavorites() const;
    void toggleFavorite(const Restaurant& r);
};
