#pragma once

#include <string>
#include <vector>

namespace hive::input {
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
