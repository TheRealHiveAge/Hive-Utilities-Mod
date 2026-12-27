#include "IconLoadoutCodec.hpp"

#include <algorithm>
#include <charconv>
#include <sstream>
#include <system_error>

namespace hive::presets {

namespace {

std::string encodeName(std::string_view name) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(name.size() * 2);
    for (auto value : name) {
        auto byte = static_cast<unsigned char>(value);
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 0x0f]);
    }
    return result;
}

int hexDigit(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

std::optional<std::string> decodeName(std::string_view encoded) {
    if (encoded.empty() || encoded.size() % 2 != 0) {
        return std::nullopt;
    }

    std::string result;
    result.reserve(encoded.size() / 2);
    for (std::size_t index = 0; index < encoded.size(); index += 2) {
        auto high = hexDigit(encoded[index]);
        auto low = hexDigit(encoded[index + 1]);
        if (high < 0 || low < 0) {
            return std::nullopt;
        }
        result.push_back(static_cast<char>((high << 4) | low));
    }
    return result;
}

std::vector<std::string_view> split(std::string_view value, char delimiter) {
    std::vector<std::string_view> parts;
    std::size_t start = 0;
    while (true) {
        auto end = value.find(delimiter, start);
        if (end == std::string_view::npos) {
            parts.push_back(value.substr(start));
            return parts;
        }
        parts.push_back(value.substr(start, end - start));
        start = end + 1;
    }
}

std::optional<int> parseInt(std::string_view value) {
    if (value.empty()) {
        return std::nullopt;
    }

    int result = 0;
    auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
    if (error != std::errc{} || end != value.data() + value.size()) {
        return std::nullopt;
    }
    return result;
}

std::string colorToken(std::optional<icons::IconColorPair> const& colors) {
    if (!colors) {
        return "-";
    }

    auto color = [](icons::RGBColor value) {
        return std::to_string(value.red) + "," + std::to_string(value.green) + "," + std::to_string(value.blue);
    };
    return color(colors->primary) + ":" + color(colors->secondary);
}

std::optional<icons::RGBColor> parseColor(std::string_view text) {
    auto parts = split(text, ',');
    if (parts.size() != 3) {
        return std::nullopt;
    }

    auto red = parseInt(parts[0]);
    auto green = parseInt(parts[1]);
    auto blue = parseInt(parts[2]);
    if (!red || !green || !blue || *red < 0 || *red > 255 || *green < 0 || *green > 255 || *blue < 0 || *blue > 255) {
        return std::nullopt;
    }
    return icons::RGBColor{static_cast<std::uint8_t>(*red), static_cast<std::uint8_t>(*green), static_cast<std::uint8_t>(*blue)};
}

bool parseColorToken(std::string_view token, std::optional<icons::IconColorPair>& colors) {
    if (token == "-") {
        colors.reset();
        return true;
    }

    auto parts = split(token, ':');
    if (parts.size() != 2) {
        return false;
    }
    auto primary = parseColor(parts[0]);
    auto secondary = parseColor(parts[1]);
    if (!primary || !secondary) {
        return false;
    }
    colors = icons::IconColorPair{*primary, *secondary};
    return true;
}

template <std::size_t Size>
std::string serializeColors(std::array<std::optional<icons::IconColorPair>, Size> const& colors) {
    std::string result;
    for (std::size_t index = 0; index < colors.size(); ++index) {
        if (index > 0) result.push_back(';');
        result += colorToken(colors[index]);
    }
    return result;
}

template <std::size_t Size>
bool parseColors(std::string_view text, std::array<std::optional<icons::IconColorPair>, Size>& colors) {
    auto tokens = split(text, ';');
    if (tokens.size() != Size) {
        return false;
    }

    for (std::size_t index = 0; index < Size; ++index) {
        if (!parseColorToken(tokens[index], colors[index])) {
            return false;
        }
    }
    return true;
}

std::string serializeSingles(std::vector<IndividualIconColors> const& entries) {
    std::string result;
    for (std::size_t index = 0; index < entries.size(); ++index) {
        if (index > 0) result.push_back(';');
        auto const& entry = entries[index];
        result += std::to_string(entry.mode) + "," + std::to_string(entry.iconID) + ",";
        if (entry.colors) {
            result += std::to_string(entry.colors->primary.red) + ",";
            result += std::to_string(entry.colors->primary.green) + ",";
            result += std::to_string(entry.colors->primary.blue) + ",";
            result += std::to_string(entry.colors->secondary.red) + ",";
            result += std::to_string(entry.colors->secondary.green) + ",";
            result += std::to_string(entry.colors->secondary.blue);
        } else {
            result += "-,-,-,-,-,-";
        }
        if (entry.glow) {
            result += "," + std::to_string(entry.glow->red) + ",";
            result += std::to_string(entry.glow->green) + ",";
            result += std::to_string(entry.glow->blue);
        } else {
            result += ",-,-,-";
        }
    }
    return result;
}

bool parseSingles(std::string_view text, std::vector<IndividualIconColors>& entries) {
    if (text.empty()) {
        return true;
    }

    for (auto token : split(text, ';')) {
        auto values = split(token, ',');
        if (values.size() != 8 && values.size() != 11) {
            return false;
        }

        std::array<int, 11> parsed{};
        parsed.fill(-1000);
        for (std::size_t index = 0; index < values.size(); ++index) {
            if (values[index] == "-") {
                continue;
            }
            auto value = parseInt(values[index]);
            if (!value) return false;
            parsed[index] = *value;
        }
        if (parsed[0] < 0 || parsed[0] > 8 || parsed[1] <= 0) {
            return false;
        }
        std::optional<icons::IconColorPair> colors;
        auto colorFieldsPresent = std::any_of(parsed.begin() + 2, parsed.begin() + 8, [](int value) { return value != -1000; });
        if (colorFieldsPresent) {
            for (std::size_t index = 2; index < 8; ++index) {
                if (parsed[index] < 0 || parsed[index] > 255) return false;
            }
            colors = icons::IconColorPair{
                {static_cast<std::uint8_t>(parsed[2]), static_cast<std::uint8_t>(parsed[3]), static_cast<std::uint8_t>(parsed[4])},
                {static_cast<std::uint8_t>(parsed[5]), static_cast<std::uint8_t>(parsed[6]), static_cast<std::uint8_t>(parsed[7])},
            };
        }

        std::optional<icons::RGBColor> glow;
        if (values.size() == 11) {
            auto glowFieldsPresent = std::any_of(parsed.begin() + 8, parsed.end(), [](int value) { return value != -1000; });
            if (glowFieldsPresent) {
                for (std::size_t index = 8; index < 11; ++index) {
                    if (parsed[index] < 0 || parsed[index] > 255) return false;
                }
                glow = icons::RGBColor{
                    static_cast<std::uint8_t>(parsed[8]),
                    static_cast<std::uint8_t>(parsed[9]),
                    static_cast<std::uint8_t>(parsed[10]),
                };
            }
        }
        if (!colors && !glow) return false;

        entries.push_back({parsed[0], parsed[1], colors, glow});
        auto const& inserted = entries.back();
        auto duplicate = std::find_if(entries.begin(), entries.end() - 1, [&](auto const& entry) {
            return entry.mode == inserted.mode && entry.iconID == inserted.iconID;
        });
        if (duplicate != entries.end() - 1) {
            return false;
        }
    }
    return true;
}

}

std::string serializeArchive(IconLoadoutArchive const& archive) {
    std::string result = "HIVE1\n";
    for (auto const& preset : archive.colorPresets) {
        result += "P|" + encodeName(preset.name) + "|" + serializeColors(preset.modeColors) + "\n";
    }
    for (auto const& loadout : archive.loadouts) {
        result += "L|" + encodeName(loadout.name) + "|";
        for (std::size_t index = 0; index < loadout.selectedIconIDs.size(); ++index) {
            if (index > 0) result.push_back(',');
            result += std::to_string(loadout.selectedIconIDs[index]);
        }
        result += "|" + serializeColors(loadout.modeColors) + "|" + serializeSingles(loadout.individualColors) + "\n";
    }
    return result;
}

std::optional<IconLoadoutArchive> parseArchive(std::string_view text) {
    if (text.empty()) {
        return IconLoadoutArchive{};
    }

    std::istringstream input{std::string(text)};
    std::string line;
    if (!std::getline(input, line)) {
        return std::nullopt;
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != "HIVE1") return std::nullopt;

    IconLoadoutArchive archive;
    while (std::getline(input, line)) {
        if (line.empty()) continue;
        if (line.back() == '\r') line.pop_back();
        auto fields = split(line, '|');
        if (fields.size() == 3 && fields[0] == "P") {
            auto name = decodeName(fields[1]);
            NamedColorPreset preset;
            if (!name || !parseColors(fields[2], preset.modeColors)) return std::nullopt;
            preset.name = std::move(*name);
            if (preset.name.empty()) return std::nullopt;
            if (std::any_of(archive.colorPresets.begin(), archive.colorPresets.end(), [&](auto const& item) {
                return item.name == preset.name;
            })) return std::nullopt;
            archive.colorPresets.push_back(std::move(preset));
            continue;
        }

        if (fields.size() == 5 && fields[0] == "L") {
            auto name = decodeName(fields[1]);
            auto ids = split(fields[2], ',');
            if (!name || name->empty() || ids.size() != 9) return std::nullopt;

            NamedIconLoadout loadout;
            loadout.name = std::move(*name);
            if (std::any_of(archive.loadouts.begin(), archive.loadouts.end(), [&](auto const& item) {
                return item.name == loadout.name;
            })) return std::nullopt;
            for (std::size_t index = 0; index < ids.size(); ++index) {
                auto id = parseInt(ids[index]);
                if (!id || *id <= 0) return std::nullopt;
                loadout.selectedIconIDs[index] = *id;
            }
            if (!parseColors(fields[3], loadout.modeColors) || !parseSingles(fields[4], loadout.individualColors)) {
                return std::nullopt;
            }
            archive.loadouts.push_back(std::move(loadout));
            continue;
        }

        return std::nullopt;
    }
    return archive;
}

}