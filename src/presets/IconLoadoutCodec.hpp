#pragma once

#include "../icons/IconColorSession.hpp"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace hive::presets {

struct NamedColorPreset {
    std::string name;
    std::array<std::optional<icons::IconColorPair>, 8> modeColors;
};

struct IndividualIconColors {
    int mode = 0;
    int iconID = 0;
    std::optional<icons::IconColorPair> colors;
    std::optional<icons::RGBColor> glow;
};

struct NamedIconLoadout {
    std::string name;
    std::array<int, 9> selectedIconIDs{};
    std::array<std::optional<icons::IconColorPair>, 8> modeColors;
    std::vector<IndividualIconColors> individualColors;
};

struct IconLoadoutArchive {
    std::vector<NamedColorPreset> colorPresets;
    std::vector<NamedIconLoadout> loadouts;
};

std::string serializeArchive(IconLoadoutArchive const& archive);
std::optional<IconLoadoutArchive> parseArchive(std::string_view text);

}