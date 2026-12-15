#include "profile.h"
#include <fstream>
#include <iostream>
#include "language.h"
#include "ui.h"
#include "util.h"
using namespace std;

void UserProfile::load() {
    ifstream lang(directory + "/language.txt");
    string value;
    if (lang >> value) english = value != "zh-TW";

    ifstream file(directory + "/favorites.txt");
    string id;
    while (getline(file, id)) {
        id = trim(id);
        if (!id.empty()) favorites.insert(id);
    }
}

bool UserProfile::saveLanguage() const {
    ofstream file(directory + "/language.txt");
    if (!file) return false;
    file << (english ? "en" : "zh-TW") << '\n';
    file.close();
    return !file.fail();
}

bool UserProfile::saveFavorites() const {
    ofstream file(directory + "/favorites.txt");
    if (!file) return false;
    for (const auto& id : favorites) file << id << '\n';
    file.close();
    return !file.fail();
}

void UserProfile::toggleFavorite(const Restaurant& r) {
    bool added = !favorites.count(r.id);
    if (added) favorites.insert(r.id); else favorites.erase(r.id);

    if (!saveFavorites()) {   // 存檔失敗就還原，避免畫面與檔案不一致
        if (added) favorites.erase(r.id); else favorites.insert(r.id);
        cout << paint(tr("收藏儲存失敗。", "Could not save favorites."), "31") << '\n';
        return;
    }
    cout << paint(added ? tr("已加入收藏。", "Added to favorites.")
                        : tr("已移除收藏。", "Removed from favorites."), "32") << '\n';
}
