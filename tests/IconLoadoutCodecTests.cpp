#include "../src/presets/IconLoadoutCodec.hpp"

#include <cassert>

int main() {
    using namespace hive;
    presets::IconLoadoutArchive source;

    presets::NamedColorPreset preset;
    preset.name = "Cores | 1";
    preset.modeColors[0] = icons::IconColorPair{{1, 2, 3}, {250, 251, 252}};
    source.colorPresets.push_back(preset);

    presets::NamedIconLoadout loadout;
    loadout.name = "Perfil α";
    for (std::size_t index = 0; index < loadout.selectedIconIDs.size(); ++index) {
        loadout.selectedIconIDs[index] = static_cast<int>(index + 1);
    }
    loadout.modeColors[3] = icons::IconColorPair{{11, 12, 13}, {21, 22, 23}};
    loadout.individualColors.push_back({
        8, 145,
        std::optional<icons::IconColorPair>{icons::IconColorPair{{31, 32, 33}, {41, 42, 43}}},
        icons::RGBColor{51, 52, 53},
    });
    loadout.individualColors.push_back({2, 87, std::nullopt, icons::RGBColor{61, 62, 63}});
    source.loadouts.push_back(loadout);

    auto serialized = presets::serializeArchive(source);
    auto parsed = presets::parseArchive(serialized);
    assert(parsed);
    assert(parsed->colorPresets.size() == 1);
    assert(parsed->colorPresets[0].name == preset.name);
    assert(parsed->colorPresets[0].modeColors[0] == preset.modeColors[0]);
    assert(parsed->loadouts.size() == 1);
    assert(parsed->loadouts[0].name == loadout.name);
    assert(parsed->loadouts[0].selectedIconIDs == loadout.selectedIconIDs);
    assert(parsed->loadouts[0].individualColors.size() == 2);
    assert(parsed->loadouts[0].individualColors[0].iconID == 145);
    assert(parsed->loadouts[0].individualColors[0].colors == loadout.individualColors[0].colors);
    assert(parsed->loadouts[0].individualColors[0].glow == loadout.individualColors[0].glow);
    assert(parsed->loadouts[0].individualColors[1].colors == std::nullopt);
    assert(parsed->loadouts[0].individualColors[1].glow == loadout.individualColors[1].glow);

    auto legacy = presets::parseArchive(
        "HIVE1\nL|4c6567616379|1,2,3,4,5,6,7,8,9|-;-;-;-;-;-;-;-|8,145,31,32,33,41,42,43\n"
    );
    assert(legacy);
    assert(legacy->loadouts[0].individualColors[0].colors == loadout.individualColors[0].colors);
    assert(!legacy->loadouts[0].individualColors[0].glow);

    assert(!presets::parseArchive("invalid"));
    assert(!presets::parseArchive("HIVE1\nP|66|999,0,0:0,0,0;"));
    assert(!presets::parseArchive("HIVE1\nL|61|1,1,1,1,1,1,1,1,1|-;-;-;-;-;-;-;-|-\n"));
}