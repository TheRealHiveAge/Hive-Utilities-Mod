#include "../src/levels/LevelFilters.hpp"

#include <cassert>
#include <ctime>

int main() {
    using hive::levels::LevelFilters;
    using hive::levels::matchesLevelFilters;

    constexpr std::time_t now = 1'700'000'000;
    constexpr std::time_t day = 24 * 60 * 60;

    assert(matchesLevelFilters(3, now, 0, {}, now));
    assert(matchesLevelFilters(3, now, 0, {3, 0}, now));
    assert(!matchesLevelFilters(4, now, 0, {3, 0}, now));
    assert(matchesLevelFilters(3, now - 7 * day, 0, {-1, 1}, now));
    assert(!matchesLevelFilters(3, now - 8 * day, 0, {-1, 1}, now));
    assert(matchesLevelFilters(3, now - 30 * day, 0, {-1, 2}, now));
    assert(matchesLevelFilters(3, now - 31 * day, 0, {-1, 3}, now));
    assert(matchesLevelFilters(3, 0, now - 2 * day, {-1, 1}, now));
    assert(!matchesLevelFilters(3, 0, 0, {-1, 1}, now));
    assert(!matchesLevelFilters(3, now, 0, {-1, 4}, now));
}