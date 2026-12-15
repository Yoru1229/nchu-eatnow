#include "query.h"
#include <algorithm>
#include "schedule.h"
using namespace std;

bool matchesQuery(const Restaurant& r, const Query& q,
                  const set<string>& favorites, const set<string>& excluded) {
    if (!matches(r, q.filter)) return false;                           // 時間、價位等級、類型、區域
    if (excluded.count(r.id)) return false;                            // 今天不想吃的店
    if (q.favoriteOnly && !favorites.count(r.id)) return false;        // 只看收藏
    if (q.verifiedOnly && !r.verified) return false;                   // 只看已確認
    if (q.budget > 0 && (r.priceMin < 0 || r.priceMin > q.budget)) return false;
    if (q.filter.timed && q.minimumRemaining > 0 &&
        openRemaining(r, q.filter.day, q.filter.minute) < q.minimumRemaining) return false;
    return true;
}

void sortResultsLocalized(Results& results, const Filter& filter, bool englishLabels) {
    if (filter.sort == SortMode::ByType && englishLabels) {
        stable_sort(results.begin(), results.end(), [](const Restaurant* a, const Restaurant* b) {
            const string& ta = a->typeEn.empty() ? a->foodType : a->typeEn;
            const string& tb = b->typeEn.empty() ? b->foodType : b->typeEn;
            return ta < tb;
        });
        return;
    }
    sortResults(results, filter);
}

Results searchRestaurants(const vector<Restaurant>& all, const Query& q,
                          const set<string>& favorites, const set<string>& excluded,
                          bool englishLabels) {
    Results results;
    results.reserve(all.size());
    for (const auto& r : all)
        if (matchesQuery(r, q, favorites, excluded)) results.push_back(&r);
    sortResultsLocalized(results, q.filter, englishLabels);
    return results;
}
