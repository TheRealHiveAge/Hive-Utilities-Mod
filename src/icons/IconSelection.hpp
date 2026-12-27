#pragma once

#include <optional>

namespace hive::icons {

template <class IsUnlocked>
std::optional<int> findNextAvailableIconID(int current, int direction, int maximum, IsUnlocked&& isUnlocked) {
    if (maximum <= 0 || direction == 0) {
        return std::nullopt;
    }

    auto stepDirection = direction > 0 ? 1 : -1;
    for (int step = 1; step <= maximum; ++step) {
        auto index = (current - 1 + stepDirection * step) % maximum;
        if (index < 0) {
            index += maximum;
        }

        auto candidate = index + 1;
        if (isUnlocked(candidate)) {
            return candidate;
        }
    }

    return std::nullopt;
}

}