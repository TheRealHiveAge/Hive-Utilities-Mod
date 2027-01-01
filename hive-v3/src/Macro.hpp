#pragma once

namespace hive::macro {
    enum class Mode { Off, Record, Play };

    Mode mode();
    // Vale a partir do proximo reinicio da fase.
    void setMode(Mode mode);
}
