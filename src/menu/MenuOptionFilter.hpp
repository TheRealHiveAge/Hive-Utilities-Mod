#pragma once

#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace hive::menu {

struct MenuOption {
    std::string id;
    std::string label;
    std::string description;
    std::string category;
};

using FavoriteIDs = std::set<std::string>;

FavoriteIDs parseFavoriteIDs(std::string_view encoded);
std::string serializeFavoriteIDs(FavoriteIDs const& favorites);
std::vector<MenuOption> filterOptions(
    std::vector<MenuOption> const& options,
    std::string_view query,
    bool favoritesOnly,
    FavoriteIDs const& favorites,
    std::string_view category = {}
);

}