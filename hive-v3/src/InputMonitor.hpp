#pragma once

namespace hive::input {
    bool isEnabled();
    void setEnabled(bool enabled);
    bool isPlatformerMode();
    int pressCount();
    int releaseCount();
    int currentCps();
}
