#include "../src/icons/IconSelection.hpp"

#include <cassert>
#include <array>

int main() {
    std::array<bool, 8> unlocked{false, true, false, true, false, false, false, true};
    auto isUnlocked = [&unlocked](int id) {
        return id > 0 && id <= static_cast<int>(unlocked.size()) && unlocked[id - 1];
    };

    assert(hive::icons::findNextAvailableIconID(1, 1, 8, isUnlocked) == 2);
    assert(hive::icons::findNextAvailableIconID(2, 1, 8, isUnlocked) == 4);
    assert(hive::icons::findNextAvailableIconID(2, -1, 8, isUnlocked) == 8);

    std::array<bool, 3> none{false, false, false};
    assert(!hive::icons::findNextAvailableIconID(1, 1, 3, [&none](int id) {
        return none[id - 1];
    }));
    assert(!hive::icons::findNextAvailableIconID(1, 0, 3, isUnlocked));
}