#pragma once

#include <algorithm>

namespace hive::api {

struct ScreenDimensions {
    float width = 0.f;
    float height = 0.f;
};

inline ScreenDimensions fitInside(
    ScreenDimensions viewport,
    ScreenDimensions targetResolution,
    float horizontalMargin = 18.f,
    float verticalMargin = 18.f
) {
    if (viewport.width <= 0.f || viewport.height <= 0.f) {
        return {};
    }

    auto targetWidth = targetResolution.width > 0.f ? targetResolution.width : viewport.width;
    auto targetHeight = targetResolution.height > 0.f ? targetResolution.height : viewport.height;
    auto aspect = targetWidth / targetHeight;
    auto availableWidth = std::max(1.f, viewport.width - std::max(0.f, horizontalMargin) * 2.f);
    auto availableHeight = std::max(1.f, viewport.height - std::max(0.f, verticalMargin) * 2.f);
    auto width = std::min(availableWidth, availableHeight * aspect);
    return {width, width / aspect};
}

}
