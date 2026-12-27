#pragma once

#include <algorithm>
#include <ctime>

namespace hive::levels {

struct LevelFilters {
    int difficulty = -1;
    int dateRange = 0;
};

inline bool matchesLevelFilters(
    int difficulty,
    std::time_t updatedAt,
    std::time_t uploadedAt,
    LevelFilters filters,
    std::time_t now
) {
    if (filters.difficulty >= 0 && difficulty != filters.difficulty) {
        return false;
    }
    if (filters.dateRange == 0) {
        return true;
    }
    auto timestamp = updatedAt > 0 ? updatedAt : uploadedAt;
    if (timestamp <= 0) {
        return false;
    }
    auto age = std::max<std::time_t>(0, now - timestamp);
    if (filters.dateRange == 1) {
        return age <= 7 * 24 * 60 * 60;
    }
    if (filters.dateRange == 2) {
        return age <= 30 * 24 * 60 * 60;
    }
    return filters.dateRange == 3 && age > 30 * 24 * 60 * 60;
}

}