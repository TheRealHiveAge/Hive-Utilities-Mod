#pragma once

#include <string>
#include <vector>

namespace hive::input {
    struct RhythmStats {
        int samples = 0;
        float averageGapMs = 0.f;
        float medianGapMs = 0.f;
        float fastestGapMs = 0.f;
        float slowestGapMs = 0.f;
        float deviationMs = 0.f;
        float consistencyPercent = 0.f;
        std::vector<float> recentGaps;
    };
    RhythmStats rhythmStats();
    struct HoldStats {
        int samples = 0;
        float averageMs = 0.f;
        float medianMs = 0.f;
        float shortestMs = 0.f;
        float longestMs = 0.f;
        float deviationMs = 0.f;
        std::vector<float> recentDurations;
    };
    HoldStats holdStats();
    void openHoldAnalyzer();
    void openRhythmAnalyzer();
    bool isEnabled();
    void setEnabled(bool enabled);
    bool isPlatformerMode();
    int pressCount();
    int releaseCount();
    int currentCps();
    int lifetimePressCount();
    int bestCps();
    int playerCps(int player);
    int playerBestCps(int player);
    float lastInputGapMs();
    std::vector<std::string> inputHistory();
    int hudStyle();
    void resetLifetimeStats();
    int hudCorner();
    void setHudCorner(int corner);
    void openEditor();
    void openHistory();
}
