#include "MenuOptionFilter.hpp"

#include <algorithm>
#include <cctype>

namespace hive::menu {

namespace {

std::string lowercase(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t index = 0; index < text.size(); ++index) {
        auto value = static_cast<unsigned char>(text[index]);
        if (value == 0xc3 && index + 1 < text.size()) {
            auto accent = static_cast<unsigned char>(text[index + 1]);
            char base = 0;
            switch (accent) {
                case 0x80: case 0x81: case 0x82: case 0x83: case 0x84:
                case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4: base = 'a'; break;
                case 0x87: case 0xa7: base = 'c'; break;
                case 0x88: case 0x89: case 0x8a: case 0x8b:
                case 0xa8: case 0xa9: case 0xaa: case 0xab: base = 'e'; break;
                case 0x8c: case 0x8d: case 0x8e: case 0x8f:
                case 0xac: case 0xad: case 0xae: case 0xaf: base = 'i'; break;
                case 0x91: case 0xb1: base = 'n'; break;
                case 0x92: case 0x93: case 0x94: case 0x95: case 0x96:
                case 0xb2: case 0xb3: case 0xb4: case 0xb5: case 0xb6: base = 'o'; break;
                case 0x99: case 0x9a: case 0x9b: case 0x9c:
                case 0xb9: case 0xba: case 0xbb: case 0xbc: base = 'u'; break;
                default: break;
            }
            if (base) {
                result.push_back(base);
                ++index;
                continue;
            }
        }
        result.push_back(static_cast<char>(std::tolower(value)));
    }
    return result;
}

bool isValidID(std::string_view id) {
    return !id.empty() && std::all_of(id.begin(), id.end(), [](unsigned char value) {
        return std::isalnum(value) || value == '-' || value == '_';
    });
}

}

FavoriteIDs parseFavoriteIDs(std::string_view encoded) {
    FavoriteIDs favorites;
    std::size_t start = 0;
    while (start < encoded.size()) {
        auto end = encoded.find(';', start);
        auto id = encoded.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (isValidID(id)) {
            favorites.emplace(id);
        }
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return favorites;
}

std::string serializeFavoriteIDs(FavoriteIDs const& favorites) {
    std::string encoded;
    for (auto const& id : favorites) {
        if (!isValidID(id)) continue;
        if (!encoded.empty()) encoded.push_back(';');
        encoded += id;
    }
    return encoded;
}

std::vector<MenuOption> filterOptions(
    std::vector<MenuOption> const& options,
    std::string_view query,
    bool favoritesOnly,
    FavoriteIDs const& favorites,
    std::string_view category
) {
    auto needle = lowercase(query);
    std::vector<MenuOption> result;
    for (auto const& option : options) {
        if (!category.empty() && option.category != category) continue;
        if (favoritesOnly && !favorites.contains(option.id)) continue;
        if (needle.empty()) {
            result.push_back(option);
            continue;
        }

        auto label = lowercase(option.label);
        auto description = lowercase(option.description);
        if (label.find(needle) != std::string::npos || description.find(needle) != std::string::npos) {
            result.push_back(option);
        }
    }
    return result;
}

}