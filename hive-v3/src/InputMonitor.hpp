#pragma once

namespace hivev4::input {
    bool isEnabled();
    void setEnabled(bool enabled);
    int pressCount();
    int releaseCount();
    int currentCps();
}
