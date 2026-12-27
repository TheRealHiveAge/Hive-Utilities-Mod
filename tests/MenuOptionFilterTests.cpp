#include "../src/menu/MenuOptionFilter.hpp"

#include <cassert>

int main() {
    using namespace hive::menu;
    std::vector<MenuOption> options{
        {"single-icon", "Mudar cor do ícone", "Escolha a forma e o ícone.", "icons"},
        {"loadouts", "Presets e loadouts", "Salve configurações de cores.", "icons"},
        {"trigger-undo", "Undo Hive de trigger", "Desfaça uma alteração.", "editor"},
        {"trigger-redo", "Redo Hive de trigger", "Refaça uma alteração.", "editor"},
    };

    FavoriteIDs favorites{"single-icon", "loadouts"};
    auto partial = filterOptions(options, "ICON", false, favorites);
    assert(partial.size() == 1);
    assert(partial[0].id == "single-icon");
    assert(filterOptions(options, "sem correspondência", false, favorites).empty());

    auto favoriteSearch = filterOptions(options, "presets", true, favorites);
    assert(favoriteSearch.size() == 1);
    assert(favoriteSearch[0].id == "loadouts");

    auto editorOptions = filterOptions(options, "", false, favorites, "editor");
    assert(editorOptions.size() == 2);
    assert(editorOptions[0].id == "trigger-undo");
    assert(editorOptions[1].id == "trigger-redo");

    auto saved = serializeFavoriteIDs(favorites);
    assert(parseFavoriteIDs(saved) == favorites);
    assert(parseFavoriteIDs("single-icon;invalid/id;loadouts") == favorites);
}