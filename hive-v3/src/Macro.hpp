#pragma once

#include <cstddef>

namespace hive::macro {
    enum class Mode { Off, Record, Play };

    Mode mode();
    // Vale a partir do proximo reinicio da fase.
    void setMode(Mode mode);
    std::size_t inputCount();
    std::size_t savedCount();
    int slot();
    void setSlot(int slot);
}
