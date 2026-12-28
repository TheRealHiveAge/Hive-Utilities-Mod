#pragma once

namespace hive::input {
    bool isEnabled();
    void setEnabled(bool enabled);
    bool isPlatformerMode();
    int pressCount();
    int releaseCount();
    int currentCps();
    int lifetimePressCount();
    int bestCps();
    void resetLifetimeStats();
    int hudCorner();
    void setHudCorner(int corner);
    void openEditor();
}
