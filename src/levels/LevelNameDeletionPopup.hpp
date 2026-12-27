#pragma once

#include <Geode/ui/Popup.hpp>

#include <cstddef>
#include <string>

namespace geode {
class Button;
class Label;
class TextInput;
}

namespace hive::levels {

class LevelNameDeletionPopup : public geode::Popup {
public:
    static LevelNameDeletionPopup* create(std::string initialName = {});

private:
    bool init(std::string initialName);
    void toggleSavedCopies();
    void toggleCreatedLevels();
    void toggleSearchMode();
    void toggleDifficultyFilter();
    void toggleDateFilter();
    void updateScopeButtons();
    void updateSearchModeButton();
    void updateFilterButtons();
    void invalidateSearch();
    void findMatches();
    void confirmDeletion();
    void setStatus(std::string text);

    geode::TextInput* m_nameInput = nullptr;
    geode::Button* m_savedScopeButton = nullptr;
    geode::Button* m_createdScopeButton = nullptr;
    geode::Button* m_searchModeButton = nullptr;
    geode::Button* m_difficultyFilterButton = nullptr;
    geode::Button* m_dateFilterButton = nullptr;
    geode::Button* m_searchButton = nullptr;
    geode::Button* m_deleteButton = nullptr;
    geode::Label* m_statusLabel = nullptr;
    bool m_includeSavedCopies = false;
    bool m_includeCreatedLevels = false;
    bool m_approximateSearch = false;
    int m_difficultyFilter = -1;
    int m_dateFilter = 0;
    bool m_hasSearchResults = false;
    std::size_t m_savedMatchCount = 0;
    std::size_t m_createdMatchCount = 0;
    std::string m_searchedName;
};

}