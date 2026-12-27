#include "../include/hive/api/ScreenLayout.hpp"

#include <cassert>
#include <cmath>

using hive::api::ScreenDimensions;
using hive::api::fitInside;

int main() {
    auto landscape = fitInside({736.f, 416.f}, {1280.f, 720.f});
    assert(landscape.width <= 700.f && landscape.height <= 380.f);
    assert(std::abs(landscape.width / landscape.height - 16.f / 9.f) < .001f);

    auto portrait = fitInside({416.f, 736.f}, {720.f, 1280.f});
    assert(portrait.width <= 380.f && portrait.height <= 700.f);
    assert(std::abs(portrait.width / portrait.height - 9.f / 16.f) < .001f);

    auto ultrawide = fitInside({736.f, 416.f}, {2560.f, 1080.f});
    assert(ultrawide.width <= 700.f && ultrawide.height <= 380.f);
    assert(std::abs(ultrawide.width / ultrawide.height - 2560.f / 1080.f) < .001f);

    auto fallback = fitInside({640.f, 360.f}, {});
    assert(fallback.width <= 604.f && fallback.height <= 324.f);

    auto invalid = fitInside({}, {1920.f, 1080.f});
    assert(invalid.width == 0.f && invalid.height == 0.f);
}
