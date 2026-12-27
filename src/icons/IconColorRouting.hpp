#pragma once

#include "IconColorSession.hpp"

#include <optional>

namespace hive::icons {

enum class IconColorTarget {
    Icon,
    Vehicle,
    Ufo,
    Robot,
    Spider,
    Unsupported,
};

template <class Mode>
constexpr IconColorTarget colorTargetForMode(Mode mode) noexcept {
    switch (static_cast<int>(mode)) {
        case 0: return IconColorTarget::Icon;
        case 1:
        case 2:
        case 4:
        case 7:
        case 8: return IconColorTarget::Vehicle;
        case 3: return IconColorTarget::Ufo;
        case 5: return IconColorTarget::Robot;
        case 6: return IconColorTarget::Spider;
        default: return IconColorTarget::Unsupported;
    }
}

inline IconColorPair resolveIconColors(
    std::optional<IconColorPair> individualColors,
    std::optional<IconColorPair> modeColors,
    IconColorPair playerColors
) noexcept {
    return individualColors.value_or(modeColors.value_or(playerColors));
}

}