#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace hive::levels {

struct ApproximateLevelNameMatch {
    std::string name;
    std::size_t savedCopies = 0;
    std::size_t createdLevels = 0;

    std::size_t total() const noexcept {
        return savedCopies + createdLevels;
    }
};

inline void recordApproximateLevelName(
    std::vector<ApproximateLevelNameMatch>& matches,
    std::string_view name,
    bool savedCopy
) {
    if (name.empty()) {
        return;
    }
    auto match = std::find_if(matches.begin(), matches.end(), [name](auto const& item) {
        return item.name == name;
    });
    if (match == matches.end()) {
        matches.push_back({std::string(name)});
        match = std::prev(matches.end());
    }
    if (savedCopy) {
        ++match->savedCopies;
    } else {
        ++match->createdLevels;
    }
}

inline bool matchesExactLevelName(std::string_view candidate, std::string_view query) noexcept {
    return !query.empty() && candidate == query;
}

inline std::size_t levelNameDistance(std::string_view left, std::string_view right) {
    if (left.size() < right.size()) {
        std::swap(left, right);
    }

    std::vector<std::size_t> previous(right.size() + 1);
    std::vector<std::size_t> current(right.size() + 1);
    for (std::size_t column = 0; column <= right.size(); ++column) {
        previous[column] = column;
    }

    for (std::size_t row = 1; row <= left.size(); ++row) {
        current[0] = row;
        for (std::size_t column = 1; column <= right.size(); ++column) {
            auto leftChar = static_cast<unsigned char>(left[row - 1]);
            auto rightChar = static_cast<unsigned char>(right[column - 1]);
            auto substitutionCost = std::tolower(leftChar) == std::tolower(rightChar) ? 0u : 1u;
            current[column] = std::min({
                previous[column] + 1,
                current[column - 1] + 1,
                previous[column - 1] + substitutionCost,
            });
        }
        std::swap(previous, current);
    }
    return previous.back();
}

inline bool matchesApproximateLevelName(std::string_view candidate, std::string_view query) {
    if (candidate.empty() || query.empty()) {
        return false;
    }
    auto longestLength = std::max(candidate.size(), query.size());
    auto allowedDistance = std::clamp<std::size_t>(longestLength / 5, 1, 3);
    if (candidate.size() > query.size() + allowedDistance
        || query.size() > candidate.size() + allowedDistance) {
        return false;
    }
    return levelNameDistance(candidate, query) <= allowedDistance;
}

}