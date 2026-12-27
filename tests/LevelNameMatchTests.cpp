#include "../src/levels/LevelNameMatch.hpp"

#include <cassert>
#include <vector>

int main() {
    using hive::levels::matchesApproximateLevelName;
    using hive::levels::matchesExactLevelName;
    using hive::levels::levelNameDistance;
    using hive::levels::recordApproximateLevelName;

    assert(matchesExactLevelName("My Level", "My Level"));
    assert(!matchesExactLevelName("My Level Copy", "My Level"));
    assert(!matchesExactLevelName("my level", "My Level"));
    assert(!matchesExactLevelName("My Level", ""));
    assert(!matchesExactLevelName("", "My Level"));

    assert(matchesApproximateLevelName("My Level", "My level"));
    assert(matchesApproximateLevelName("My Leve", "My Level"));
    assert(matchesApproximateLevelName("My Level 2", "My Level"));
    assert(!matchesApproximateLevelName("Completely Different", "My Level"));
    assert(!matchesApproximateLevelName("My Level", ""));
    assert(levelNameDistance("kitten", "sitting") == 3);

    std::vector<hive::levels::ApproximateLevelNameMatch> grouped;
    recordApproximateLevelName(grouped, "My Level", true);
    recordApproximateLevelName(grouped, "My Level", false);
    recordApproximateLevelName(grouped, "My Level", true);
    recordApproximateLevelName(grouped, "my level", false);
    recordApproximateLevelName(grouped, "", true);
    assert(grouped.size() == 2);
    assert(grouped[0].name == "My Level");
    assert(grouped[0].savedCopies == 2);
    assert(grouped[0].createdLevels == 1);
    assert(grouped[0].total() == 3);
    assert(grouped[1].name == "my level");
    assert(grouped[1].total() == 1);
}