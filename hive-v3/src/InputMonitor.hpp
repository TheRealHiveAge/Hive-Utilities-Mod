#pragma once

namespace hivev4::input {
    bool isEnabled();
    void setEnabled(bool enabled);
    bool isPlatformerMode();
    int pressCount();
    int releaseCount();
    int currentCps();
}
