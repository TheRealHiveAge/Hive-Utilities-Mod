#include "../src/icons/IconColorRouting.hpp"

#include <cassert>
#include <map>
#include <optional>
#include <utility>

int main() {
    using namespace hive::icons;

    enum class TestIconType {
        Cube = 0,
        Ball = 2,
        Ufo = 3,
        Wave = 4,
        Robot = 5,
        Spider = 6,
        DeathEffect = 98,
    };

    auto ballColors = IconColorPair{{255, 128, 0}, {0, 0, 255}};
    auto ufoDefaults = IconColorPair{{20, 200, 80}, {240, 240, 240}};
    auto swingDefaults = IconColorPair{{200, 40, 100}, {30, 60, 220}};
    std::map<std::pair<int, int>, IconColorPair> individualOverrides{
        {{2, 31}, ballColors},
    };

    auto getIndividual = [&](int mode, int iconID) -> std::optional<IconColorPair> {
        auto found = individualOverrides.find({mode, iconID});
        return found == individualOverrides.end()
            ? std::nullopt
            : std::optional<IconColorPair>(found->second);
    };

    auto playerDefaults = IconColorPair{{10, 20, 30}, {40, 50, 60}};

    assert(resolveIconColors(getIndividual(2, 31), ufoDefaults, playerDefaults) == ballColors);
    assert(resolveIconColors(getIndividual(3, 31), ufoDefaults, playerDefaults) == ufoDefaults);
    assert(resolveIconColors(getIndividual(7, 31), swingDefaults, playerDefaults) == swingDefaults);
    assert(resolveIconColors(getIndividual(3, 99), std::nullopt, playerDefaults) == playerDefaults);

    assert(colorTargetForMode(TestIconType::Cube) == IconColorTarget::Icon);
    assert(colorTargetForMode(TestIconType::Ball) == IconColorTarget::Vehicle);
    assert(colorTargetForMode(TestIconType::Wave) == IconColorTarget::Vehicle);
    assert(colorTargetForMode(TestIconType::Ufo) == IconColorTarget::Ufo);
    assert(colorTargetForMode(TestIconType::Robot) == IconColorTarget::Robot);
    assert(colorTargetForMode(TestIconType::Spider) == IconColorTarget::Spider);
    assert(colorTargetForMode(TestIconType::DeathEffect) == IconColorTarget::Unsupported);
}