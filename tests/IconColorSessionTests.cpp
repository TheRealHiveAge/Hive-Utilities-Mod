#include "../src/icons/IconColorSession.hpp"

#include <cassert>

using namespace hive::icons;

int main() {
    IconColorPair defaults{{10, 20, 30}, {40, 50, 60}};
    IconColorPair original{{70, 80, 90}, {100, 110, 120}};
    IconColorSession preview;

    preview.begin(std::nullopt, defaults);
    preview.setPrimary({1, 2, 3});
    assert((preview.staged().primary == RGBColor{1, 2, 3}));
    assert(!preview.cancel());
    assert((preview.confirm() == std::optional<IconColorPair>{{{1, 2, 3}, {40, 50, 60}}}));

    preview.begin(original, defaults);
    preview.setSecondary({4, 5, 6});
    assert(preview.cancel() == original);
    assert((preview.confirm() == std::optional<IconColorPair>{{{70, 80, 90}, {4, 5, 6}}}));

    preview.begin(original, defaults);
    preview.reset(defaults);
    assert(!preview.confirm());
    assert(preview.cancel() == original);

    IconColorSession anotherMode;
    anotherMode.begin(std::nullopt, defaults);
    anotherMode.setSecondary({200, 201, 202});
    assert(preview.staged().primary == defaults.primary);
    assert((anotherMode.confirm() == std::optional<IconColorPair>{{{10, 20, 30}, {200, 201, 202}}}));

    IconGlowSession glow;
    glow.begin(std::nullopt, {10, 20, 30});
    glow.set({8, 9, 10});
    assert((glow.staged() == RGBColor{8, 9, 10}));
    assert(!glow.cancel());
    assert((glow.confirm() == std::optional<RGBColor>{{8, 9, 10}}));

    glow.begin(RGBColor{70, 80, 90}, {10, 20, 30});
    glow.set({4, 5, 6});
    assert((glow.cancel() == std::optional<RGBColor>{{70, 80, 90}}));
    assert((glow.confirm() == std::optional<RGBColor>{{4, 5, 6}}));

    glow.begin(RGBColor{70, 80, 90}, {10, 20, 30});
    glow.reset();
    assert(!glow.confirm());
    assert((glow.cancel() == std::optional<RGBColor>{{70, 80, 90}}));
}