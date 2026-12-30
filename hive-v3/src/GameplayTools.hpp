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
    struct FrameStats {
        int samples = 0;
        int spikes = 0;
        int severeSpikes = 0;
        float averageFps = 0.f;
        float averageMs = 0.f;
        float medianMs = 0.f;
        float minimumMs = 0.f;
        float maximumMs = 0.f;
        float p95Ms = 0.f;
        float p99Ms = 0.f;
        std::vector<float> recentFrameTimesMs;
    };
    FrameStats frameStats();
    void openFrameAnalyzer();
    bool isEnabled();
    void setEnabled(bool enabled);
}
