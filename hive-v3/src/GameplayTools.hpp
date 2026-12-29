#pragma once

#include <string>
#include <vector>

namespace hive::attempts {
    struct Stats {
        int levelId = 0;
        int attempts = 0;
        int deaths = 0;
        int completions = 0;
        int bestProgress = 0;
        int averageProgress = 0;
        std::vector<int> recentProgress;
    };

    int currentLevelId();
    std::string currentLevelName();
    Stats currentStats();
}

namespace hive::performance {
    bool isEnabled();
    void setEnabled(bool enabled);
}
