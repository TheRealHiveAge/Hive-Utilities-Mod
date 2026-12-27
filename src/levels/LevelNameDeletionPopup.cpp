#include "LevelNameDeletionPopup.hpp"

#include "LevelNameMatch.hpp"
#include "LevelFilters.hpp"
#include "../Localization.hpp"
#include "../PopupLayout.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/LocalLevelManager.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/PopupManager.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <Geode/cocos/cocoa/CCDictionary.h>
#include <Geode/cocos/cocoa/CCInteger.h>
#include <Geode/cocos/cocoa/CCString.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace hive::levels {

namespace {

bool matchesFilters(GJGameLevel* level, LevelFilters filters) {
    if (!level) {
        return false;
    }
    return matchesLevelFilters(
        static_cast<int>(level->m_difficulty),
        level->m_updateDateUnix,
        level->m_uploadDateUnix,
        filters,
        std::time(nullptr)
    );
}

std::string replacePlaceholders(std::string value, std::vector<std::string> const& replacements) {
    for (auto const& replacement : replacements) {
        auto position = value.find("{}");
        if (position == std::string::npos) {
            break;
        }
        value.replace(position, 2, replacement);
    }
    return value;
}

std::vector<GJGameLevel*> getSavedLevels() {
    std::vector<GJGameLevel*> savedLevels;
    auto manager = GameLevelManager::get();
    auto downloadedLevels = manager ? manager->m_downloadedLevels : nullptr;
    auto keys = downloadedLevels ? downloadedLevels->allKeys() : nullptr;
    if (!manager || !keys) {
        return savedLevels;
    }

    for (unsigned int index = 0; index < keys->count(); ++index) {
        auto keyObject = keys->objectAtIndex(index);
        int levelID = 0;
        if (auto stringKey = dynamic_cast<cocos2d::CCString*>(keyObject)) {
            auto keyValue = std::string(stringKey->getCString());
            char* end = nullptr;
            auto parsedID = std::strtol(keyValue.c_str(), &end, 10);
            if (end == keyValue.c_str() || *end != '\0' || parsedID <= 0
                || parsedID > std::numeric_limits<int>::max()) {
                continue;
            }
            levelID = static_cast<int>(parsedID);
        } else if (auto integerKey = dynamic_cast<cocos2d::CCInteger*>(keyObject)) {
            auto integerValue = integerKey->getValue();
            if (integerValue <= 0) {
                continue;
            }
            levelID = integerValue;
        } else {
            continue;
        }

        auto level = manager->getSavedLevel(levelID);
        if (level) {
            savedLevels.push_back(level);
        }
    }

    return savedLevels;
}

std::vector<GJGameLevel*> findSavedLevels(std::string const& name, LevelFilters filters = {}) {
    std::vector<GJGameLevel*> matches;
    for (auto level : getSavedLevels()) {
        if (matchesExactLevelName(level->m_levelName, name) && matchesFilters(level, filters)) {
            matches.push_back(level);
        }
    }
    return matches;
}

std::size_t countCreatedLevelMatches(std::string const& name, LevelFilters filters = {}) {
    auto manager = LocalLevelManager::get();
    auto levels = manager ? manager->m_localLevels : nullptr;
    if (!levels) {
        return 0;
    }

    std::size_t count = 0;
    for (unsigned int index = 0; index < levels->count(); ++index) {
        auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(index));
        if (matchesExactLevelName(level->m_levelName, name) && matchesFilters(level, filters)) {
            ++count;
        }
    }
    return count;
}

std::vector<ApproximateLevelNameMatch> findApproximateLevelNames(
    std::string const& query,
    bool includeSavedCopies,
    bool includeCreatedLevels,
    LevelFilters filters
) {
    std::vector<ApproximateLevelNameMatch> matches;
    if (includeSavedCopies) {
        for (auto level : getSavedLevels()) {
            if (matchesApproximateLevelName(level->m_levelName, query) && matchesFilters(level, filters)) {
                recordApproximateLevelName(matches, level->m_levelName, true);
            }
        }
    }
    if (includeCreatedLevels) {
        auto manager = LocalLevelManager::get();
        auto levels = manager ? manager->m_localLevels : nullptr;
        if (levels) {
            for (unsigned int index = 0; index < levels->count(); ++index) {
                auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(index));
                if (level && matchesApproximateLevelName(level->m_levelName, query)
                    && matchesFilters(level, filters)) {
                    recordApproximateLevelName(matches, level->m_levelName, false);
                }
            }
        }
    }
    std::sort(matches.begin(), matches.end(), [](auto const& left, auto const& right) {
        return left.name < right.name;
    });
    return matches;
}

std::size_t deleteSavedLevelMatches(std::string const& name, LevelFilters filters) {
    auto manager = GameLevelManager::get();
    if (!manager) {
        return 0;
    }

    auto matches = findSavedLevels(name, filters);
    for (auto level : matches) {
        manager->deleteLevel(level);
    }
    return matches.size();
}

std::size_t deleteCreatedLevelMatches(std::string const& name, LevelFilters filters) {
    auto manager = LocalLevelManager::get();
    auto levels = manager ? manager->m_localLevels : nullptr;
    if (!manager || !levels) {
        return 0;
    }

    std::size_t deleted = 0;
    for (unsigned int index = levels->count(); index > 0; --index) {
        auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(index - 1));
        if (level && matchesExactLevelName(level->m_levelName, name) && matchesFilters(level, filters)) {
            levels->removeObjectAtIndex(index - 1, true);
            ++deleted;
        }
    }
    if (deleted > 0) {
        manager->updateLevelOrder();
        manager->save(false);
    }
    return deleted;
}

bool hasNonWhitespace(std::string const& value) {
    return std::any_of(value.begin(), value.end(), [](unsigned char character) {
        return !std::isspace(character);
    });
}

class ApproximateLevelSelectionPopup final : public Popup {
public:
    using DeletionCallback = std::function<void(std::size_t)>;

    static ApproximateLevelSelectionPopup* create(
        std::vector<ApproximateLevelNameMatch> matches,
        bool includeSavedCopies,
        bool includeCreatedLevels,
        LevelFilters filters,
        DeletionCallback callback
    ) {
        auto ret = new ApproximateLevelSelectionPopup();
        if (ret->init(
            std::move(matches), includeSavedCopies, includeCreatedLevels, filters, std::move(callback)
        )) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

private:
    bool init(
        std::vector<ApproximateLevelNameMatch> matches,
        bool includeSavedCopies,
        bool includeCreatedLevels,
        LevelFilters filters,
        DeletionCallback callback
    ) {
        constexpr float popupWidth = 390.f;
        constexpr float popupHeight = 330.f;
        if (!Popup::init(popupWidth, popupHeight)) {
            return false;
        }
        hive::ui::fitPopupToScreen(this, popupWidth, popupHeight);
        auto language = hive::i18n::currentLanguage();
        this->setTitle(std::string(hive::i18n::text(hive::i18n::Text::DeleteSimilarResults, language)));

        m_matches = std::move(matches);
        m_includeSavedCopies = includeSavedCopies;
        m_includeCreatedLevels = includeCreatedLevels;
        m_filters = filters;
        m_onDeleted = std::move(callback);
        m_selected.resize(m_matches.size(), false);

        auto hint = Label::create(
            std::string(hive::i18n::text(hive::i18n::Text::DeleteSimilarHint, language)),
            "chatFont.fnt"
        );
        if (!hint) {
            return false;
        }
        hint->setScale(.46f);
        m_mainLayer->addChildAtPosition(hint, Anchor::Center, {0.f, 127.f});

        constexpr float listWidth = 330.f;
        constexpr float listHeight = 170.f;
        m_scroll = ScrollLayer::create(CCSize{listWidth, listHeight});
        if (!m_scroll) {
            return false;
        }
        m_scroll->enableScrollWheel();
        m_mainLayer->addChildAtPosition(m_scroll, Anchor::Center, {0.f, 17.f});

        float contentHeight = 8.f;
        for (std::size_t index = 0; index < m_matches.size(); ++index) {
            auto label = createRowLabel(index);
            if (!label) {
                return false;
            }
            auto rowHeight = std::max(30.f, label->getScaledContentSize().height + 8.f);
            m_rowHeights.push_back(rowHeight);
            contentHeight += rowHeight + 4.f;
        }
        contentHeight = std::max(contentHeight, listHeight);
        m_scroll->setContentLayerSize(CCSize{listWidth, contentHeight});

        float rowTop = contentHeight - 4.f;
        for (std::size_t index = 0; index < m_matches.size(); ++index) {
            auto button = Button::createWithNode(createRowLabel(index), [this, index](Button*) {
                this->toggleMatch(index);
            });
            if (!button) {
                return false;
            }
            button->setContentSize(CCSize{listWidth, m_rowHeights[index]});
            button->setPosition({listWidth / 2.f, rowTop - m_rowHeights[index] / 2.f});
            m_scroll->m_contentLayer->addChild(button);
            m_rows.push_back(button);
            rowTop -= m_rowHeights[index] + 4.f;
        }

        m_statusLabel = Label::create("", "chatFont.fnt");
        if (!m_statusLabel) {
            return false;
        }
        m_statusLabel->setScale(.46f);
        m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, {0.f, -91.f});

        m_deleteButton = Button::createWithNode(
            ButtonSprite::create(
                std::string(hive::i18n::text(hive::i18n::Text::DeleteRemoveMatches, language)).c_str(),
                "goldFont.fnt", "GJ_button_06.png", .48f
            ),
            [this](Button*) { this->confirmDeletion(); }
        );
        auto cancelButton = Button::createWithNode(
            ButtonSprite::create(
                std::string(hive::i18n::text(hive::i18n::Text::Cancel, language)).c_str(),
                "goldFont.fnt", "GJ_button_01.png", .48f
            ),
            [this](Button*) { this->onClose(nullptr); }
        );
        if (!m_deleteButton || !cancelButton) {
            return false;
        }
        m_deleteButton->setScale(.76f);
        cancelButton->setScale(.76f);
        m_mainLayer->addChildAtPosition(m_deleteButton, Anchor::Center, {-85.f, -126.f});
        m_mainLayer->addChildAtPosition(cancelButton, Anchor::Center, {85.f, -126.f});
        this->updateStatus();
        return true;
    }

    Label* createRowLabel(std::size_t index) const {
        auto const& match = m_matches[index];
        auto prefix = m_selected[index] ? "[X] " : "[ ] ";
        auto label = Label::create(
            fmt::format("{}{} ({})", prefix, match.name, match.total()),
            "chatFont.fnt"
        );
        if (label) {
            label->setMaxWidth(315.f);
            label->setBreakWords(true);
            label->setScale(.52f);
            label->setColor(m_selected[index] ? ccc3(120, 255, 140) : ccc3(255, 255, 255));
            label->validate();
        }
        return label;
    }

    void toggleMatch(std::size_t index) {
        m_selected[index] = !m_selected[index];
        m_rows[index]->setDisplayNode(createRowLabel(index));
        m_rows[index]->setContentSize(CCSize{330.f, m_rowHeights[index]});
        this->updateStatus();
    }

    void updateStatus() {
        std::size_t selectedCount = 0;
        std::size_t selectedLevels = 0;
        for (std::size_t index = 0; index < m_selected.size(); ++index) {
            if (m_selected[index]) {
                ++selectedCount;
                selectedLevels += m_matches[index].total();
            }
        }
        m_deleteButton->setEnabled(selectedCount > 0);
        auto language = hive::i18n::currentLanguage();
        auto status = selectedCount == 0
            ? std::string(hive::i18n::text(hive::i18n::Text::DeleteSimilarNoSelection, language))
            : replacePlaceholders(
                std::string(hive::i18n::text(hive::i18n::Text::DeleteSimilarSelection, language)),
                {std::to_string(selectedCount), std::to_string(selectedLevels)}
            );
        m_statusLabel->setText(std::move(status));
    }

    void confirmDeletion() {
        std::vector<std::string> selectedNames;
        std::size_t selectedLevels = 0;
        for (std::size_t index = 0; index < m_selected.size(); ++index) {
            if (m_selected[index]) {
                selectedNames.push_back(m_matches[index].name);
                selectedLevels += m_matches[index].total();
            }
        }
        if (selectedNames.empty()) {
            return;
        }

        auto language = hive::i18n::currentLanguage();
        auto title = std::string(hive::i18n::text(hive::i18n::Text::DeleteConfirmTitle, language));
        auto message = replacePlaceholders(
            std::string(hive::i18n::text(hive::i18n::Text::DeleteSimilarConfirmMessage, language)),
            {std::to_string(selectedLevels), std::to_string(selectedNames.size())}
        );
        auto cancel = std::string(hive::i18n::text(hive::i18n::Text::Cancel, language));
        auto confirm = std::string(hive::i18n::text(hive::i18n::Text::DeleteRemoveMatches, language));
        geode::createQuickPopup(
            title,
            message,
            cancel,
            confirm,
            [this, selectedNames = std::move(selectedNames)](FLAlertLayer*, bool confirmed) {
                if (!confirmed) {
                    return;
                }
                std::size_t deleted = 0;
                for (auto const& name : selectedNames) {
                    if (m_includeSavedCopies) {
                        deleted += deleteSavedLevelMatches(name, m_filters);
                    }
                    if (m_includeCreatedLevels) {
                        deleted += deleteCreatedLevelMatches(name, m_filters);
                    }
                }
                auto onDeleted = m_onDeleted;
                this->onClose(nullptr);
                if (onDeleted) {
                    onDeleted(deleted);
                }
            }
        );
    }

    ScrollLayer* m_scroll = nullptr;
    Label* m_statusLabel = nullptr;
    Button* m_deleteButton = nullptr;
    std::vector<ApproximateLevelNameMatch> m_matches;
    std::vector<bool> m_selected;
    std::vector<float> m_rowHeights;
    std::vector<Button*> m_rows;
    bool m_includeSavedCopies = false;
    bool m_includeCreatedLevels = false;
    LevelFilters m_filters;
    DeletionCallback m_onDeleted;
};

}

bool LevelNameDeletionPopup::init(std::string initialName) {
    constexpr float popupWidth = 420.f;
    constexpr float popupHeight = 360.f;
    if (!Popup::init(popupWidth, popupHeight)) {
        return false;
    }
    hive::ui::fitPopupToScreen(this, popupWidth, popupHeight);
    this->setTitle(std::string(hive::i18n::text(hive::i18n::Text::DeleteLevelsTitle)));

    m_nameInput = TextInput::create(
        340.f,
        std::string(hive::i18n::text(hive::i18n::Text::DeleteNamePlaceholder)),
        "chatFont.fnt"
    );
    if (!m_nameInput) {
        return false;
    }
    m_nameInput->setMaxCharCount(100);
    m_nameInput->setCommonFilter(CommonFilter::Text);
    m_nameInput->setCallback([this](std::string const&) {
        this->invalidateSearch();
    });
    m_nameInput->setString(initialName, false);
    m_mainLayer->addChildAtPosition(m_nameInput, Anchor::Center, {0.f, 132.f});

    auto language = hive::i18n::currentLanguage();
    m_savedScopeButton = Button::createWithNode(
        ButtonSprite::create("", "goldFont.fnt", "GJ_button_01.png", .48f),
        [this](Button*) { this->toggleSavedCopies(); }
    );
    m_createdScopeButton = Button::createWithNode(
        ButtonSprite::create("", "goldFont.fnt", "GJ_button_01.png", .48f),
        [this](Button*) { this->toggleCreatedLevels(); }
    );
    if (!m_savedScopeButton || !m_createdScopeButton) {
        return false;
    }
    m_savedScopeButton->setScale(.78f);
    m_createdScopeButton->setScale(.78f);
    m_mainLayer->addChildAtPosition(m_savedScopeButton, Anchor::Center, {-100.f, 82.f});
    m_mainLayer->addChildAtPosition(m_createdScopeButton, Anchor::Center, {100.f, 82.f});

    m_difficultyFilterButton = Button::createWithNode(
        ButtonSprite::create("", "goldFont.fnt", "GJ_button_01.png", .43f),
        [this](Button*) { this->toggleDifficultyFilter(); }
    );
    m_dateFilterButton = Button::createWithNode(
        ButtonSprite::create("", "goldFont.fnt", "GJ_button_01.png", .43f),
        [this](Button*) { this->toggleDateFilter(); }
    );
    if (!m_difficultyFilterButton || !m_dateFilterButton) {
        return false;
    }
    m_difficultyFilterButton->setScale(.68f);
    m_dateFilterButton->setScale(.68f);
    m_mainLayer->addChildAtPosition(m_difficultyFilterButton, Anchor::Center, {-100.f, 34.f});
    m_mainLayer->addChildAtPosition(m_dateFilterButton, Anchor::Center, {100.f, 34.f});

    m_searchModeButton = Button::createWithNode(
        ButtonSprite::create("", "goldFont.fnt", "GJ_button_01.png", .48f),
        [this](Button*) { this->toggleSearchMode(); }
    );
    if (!m_searchModeButton) {
        return false;
    }
    m_searchModeButton->setScale(.72f);
    m_mainLayer->addChildAtPosition(m_searchModeButton, Anchor::Center, {0.f, -17.f});

    m_searchButton = Button::createWithNode(
        ButtonSprite::create(
            std::string(hive::i18n::text(hive::i18n::Text::DeleteFindMatches, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .5f
        ),
        [this](Button*) { this->findMatches(); }
    );
    m_deleteButton = Button::createWithNode(
        ButtonSprite::create(
            std::string(hive::i18n::text(hive::i18n::Text::DeleteRemoveMatches, language)).c_str(),
            "goldFont.fnt", "GJ_button_06.png", .5f
        ),
        [this](Button*) { this->confirmDeletion(); }
    );
    if (!m_searchButton || !m_deleteButton) {
        return false;
    }
    m_searchButton->setScale(.78f);
    m_deleteButton->setScale(.78f);
    m_deleteButton->setEnabled(false);
    m_mainLayer->addChildAtPosition(m_searchButton, Anchor::Center, {-95.f, -69.f});
    m_mainLayer->addChildAtPosition(m_deleteButton, Anchor::Center, {95.f, -69.f});

    m_statusLabel = Label::create(
        std::string(hive::i18n::text(hive::i18n::Text::DeleteChooseScope, language)),
        "chatFont.fnt"
    );
    if (!m_statusLabel) {
        return false;
    }
    m_statusLabel->setScale(.48f);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Center, {0.f, -113.f});

    auto safetyNote = Label::create(
        std::string(hive::i18n::text(hive::i18n::Text::DeleteLocalOnly, language)),
        "chatFont.fnt"
    );
    if (safetyNote) {
        safetyNote->setScale(.38f);
        m_mainLayer->addChildAtPosition(safetyNote, Anchor::Center, {0.f, -150.f});
    }

    this->updateScopeButtons();
    this->updateSearchModeButton();
    this->updateFilterButtons();
    this->invalidateSearch();
    return true;
}

void LevelNameDeletionPopup::toggleSavedCopies() {
    m_includeSavedCopies = !m_includeSavedCopies;
    this->updateScopeButtons();
    this->invalidateSearch();
}

void LevelNameDeletionPopup::toggleCreatedLevels() {
    m_includeCreatedLevels = !m_includeCreatedLevels;
    this->updateScopeButtons();
    this->invalidateSearch();
}

void LevelNameDeletionPopup::toggleSearchMode() {
    m_approximateSearch = !m_approximateSearch;
    this->updateSearchModeButton();
    this->invalidateSearch();
}

void LevelNameDeletionPopup::toggleDifficultyFilter() {
    m_difficultyFilter = m_difficultyFilter >= 5 ? -1 : m_difficultyFilter + 1;
    this->updateFilterButtons();
    this->invalidateSearch();
}

void LevelNameDeletionPopup::toggleDateFilter() {
    m_dateFilter = (m_dateFilter + 1) % 4;
    this->updateFilterButtons();
    this->invalidateSearch();
}

void LevelNameDeletionPopup::updateFilterButtons() {
    static constexpr std::array<hive::i18n::Text, 6> difficulties{
        hive::i18n::Text::OrganizerDifficultyEasy,
        hive::i18n::Text::OrganizerDifficultyNormal,
        hive::i18n::Text::OrganizerDifficultyHard,
        hive::i18n::Text::OrganizerDifficultyHarder,
        hive::i18n::Text::OrganizerDifficultyInsane,
        hive::i18n::Text::OrganizerDifficultyDemon,
    };
    static constexpr std::array<hive::i18n::Text, 4> dateRanges{
        hive::i18n::Text::OrganizerDateAny,
        hive::i18n::Text::OrganizerDateLast7,
        hive::i18n::Text::OrganizerDateLast30,
        hive::i18n::Text::OrganizerDateOlder30,
    };
    auto language = hive::i18n::currentLanguage();
    if (m_difficultyFilterButton) {
        auto text = m_difficultyFilter < 0
            ? hive::i18n::text(hive::i18n::Text::OrganizerDifficultyAny, language)
            : hive::i18n::text(difficulties[static_cast<std::size_t>(m_difficultyFilter)], language);
        m_difficultyFilterButton->setDisplayNode(
            ButtonSprite::create(
                fmt::format("{}: {}", hive::i18n::text(hive::i18n::Text::OrganizerDifficulty, language), text).c_str(),
                "goldFont.fnt", "GJ_button_01.png", .43f
            )
        );
    }
    if (m_dateFilterButton) {
        auto text = fmt::format(
            "{}: {}",
            hive::i18n::text(hive::i18n::Text::OrganizerDate, language),
            hive::i18n::text(dateRanges[static_cast<std::size_t>(m_dateFilter)], language)
        );
        m_dateFilterButton->setDisplayNode(
            ButtonSprite::create(text.c_str(), "goldFont.fnt", "GJ_button_01.png", .43f)
        );
    }
}

void LevelNameDeletionPopup::updateScopeButtons() {
    auto language = hive::i18n::currentLanguage();
    auto updateButton = [](Button* button, std::string_view label, bool selected) {
        if (!button) {
            return;
        }
        auto text = fmt::format("{} [{}]", label, selected ? "X" : " ");
        button->setDisplayNode(ButtonSprite::create(text.c_str(), "goldFont.fnt", "GJ_button_01.png", .48f));
    };
    updateButton(
        m_savedScopeButton,
        hive::i18n::text(hive::i18n::Text::DeleteSavedCopies, language),
        m_includeSavedCopies
    );
    updateButton(
        m_createdScopeButton,
        hive::i18n::text(hive::i18n::Text::DeleteCreatedLevels, language),
        m_includeCreatedLevels
    );
}

void LevelNameDeletionPopup::updateSearchModeButton() {
    if (!m_searchModeButton) {
        return;
    }
    auto language = hive::i18n::currentLanguage();
    auto label = m_approximateSearch
        ? hive::i18n::text(hive::i18n::Text::DeleteSimilarMode, language)
        : hive::i18n::text(hive::i18n::Text::DeleteExactMode, language);
    auto text = fmt::format("{} [X]", label);
    m_searchModeButton->setDisplayNode(
        ButtonSprite::create(text.c_str(), "goldFont.fnt", "GJ_button_01.png", .48f)
    );
}

void LevelNameDeletionPopup::invalidateSearch() {
    m_hasSearchResults = false;
    m_savedMatchCount = 0;
    m_createdMatchCount = 0;
    m_searchedName.clear();
    if (m_deleteButton) {
        m_deleteButton->setEnabled(false);
    }
    if (m_searchButton) {
        m_searchButton->setEnabled(
            m_nameInput && hasNonWhitespace(m_nameInput->getString())
                && (m_includeSavedCopies || m_includeCreatedLevels)
        );
    }
    if (m_statusLabel) {
        auto language = hive::i18n::currentLanguage();
        auto status = !m_nameInput || !hasNonWhitespace(m_nameInput->getString())
            ? hive::i18n::text(hive::i18n::Text::DeleteEnterName, language)
            : !m_includeSavedCopies && !m_includeCreatedLevels
                ? hive::i18n::text(hive::i18n::Text::DeleteChooseScope, language)
                : m_approximateSearch
                    ? hive::i18n::text(hive::i18n::Text::DeleteSimilarHint, language)
                    : hive::i18n::text(hive::i18n::Text::DeleteChooseScope, language);
        this->setStatus(std::string(status));
    }
}

void LevelNameDeletionPopup::findMatches() {
    if (!m_nameInput || !hasNonWhitespace(m_nameInput->getString())) {
        this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::DeleteEnterName)));
        return;
    }
    if (!m_includeSavedCopies && !m_includeCreatedLevels) {
        this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::DeleteChooseScope)));
        return;
    }

    m_searchedName = m_nameInput->getString();
    auto filters = LevelFilters{m_difficultyFilter, m_dateFilter};
    if (m_approximateSearch) {
        auto matches = findApproximateLevelNames(
            m_searchedName, m_includeSavedCopies, m_includeCreatedLevels, filters
        );
        if (matches.empty()) {
            this->setStatus(std::string(
                hive::i18n::text(hive::i18n::Text::DeleteSimilarEmpty)
            ));
            return;
        }
        this->setStatus(replacePlaceholders(
            std::string(hive::i18n::text(hive::i18n::Text::DeleteSimilarFound)),
            {std::to_string(matches.size())}
        ));
        auto popup = ApproximateLevelSelectionPopup::create(
            std::move(matches),
            m_includeSavedCopies,
            m_includeCreatedLevels,
            filters,
            [this](std::size_t deleted) {
                this->invalidateSearch();
                this->setStatus(replacePlaceholders(
                    std::string(hive::i18n::text(hive::i18n::Text::DeleteCompleted)),
                    {std::to_string(deleted)}
                ));
            }
        );
        if (popup) {
            PopupManager::get().manage(popup).showInstant();
        }
        return;
    }

    m_savedMatchCount = m_includeSavedCopies ? findSavedLevels(m_searchedName, filters).size() : 0;
    m_createdMatchCount = m_includeCreatedLevels ? countCreatedLevelMatches(m_searchedName, filters) : 0;
    m_hasSearchResults = true;
    m_deleteButton->setEnabled(m_savedMatchCount + m_createdMatchCount > 0);

    auto language = hive::i18n::currentLanguage();
    if (m_savedMatchCount + m_createdMatchCount == 0) {
        this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::DeleteNoMatches, language)));
        return;
    }
    this->setStatus(replacePlaceholders(
        std::string(hive::i18n::text(hive::i18n::Text::DeleteMatchesFound, language)),
        {std::to_string(m_savedMatchCount), std::to_string(m_createdMatchCount)}
    ));
}

void LevelNameDeletionPopup::confirmDeletion() {
    if (!m_hasSearchResults || !m_deleteButton || !m_deleteButton->isEnabled()) {
        return;
    }
    if (!m_nameInput || m_nameInput->getString() != m_searchedName) {
        this->invalidateSearch();
        return;
    }

    auto name = m_searchedName;
    auto includeSavedCopies = m_includeSavedCopies;
    auto includeCreatedLevels = m_includeCreatedLevels;
    auto filters = LevelFilters{m_difficultyFilter, m_dateFilter};
    auto total = m_savedMatchCount + m_createdMatchCount;
    auto language = hive::i18n::currentLanguage();
    auto message = replacePlaceholders(
        std::string(hive::i18n::text(hive::i18n::Text::DeleteConfirmMessage, language)),
        {std::to_string(total), name}
    );
    auto title = std::string(hive::i18n::text(hive::i18n::Text::DeleteConfirmTitle, language));
    auto cancel = std::string(hive::i18n::text(hive::i18n::Text::Cancel, language));
    auto confirm = std::string(hive::i18n::text(hive::i18n::Text::DeleteRemoveMatches, language));
    geode::createQuickPopup(
        title,
        message,
        cancel,
        confirm,
        [this, name = std::move(name), includeSavedCopies, includeCreatedLevels, filters](FLAlertLayer*, bool confirmed) {
            if (!confirmed) {
                return;
            }

            std::size_t deleted = 0;
            if (includeSavedCopies) {
                deleted += deleteSavedLevelMatches(name, filters);
            }
            if (includeCreatedLevels) {
                deleted += deleteCreatedLevelMatches(name, filters);
            }
            this->invalidateSearch();
            this->setStatus(replacePlaceholders(
                std::string(hive::i18n::text(hive::i18n::Text::DeleteCompleted)),
                {std::to_string(deleted)}
            ));
        }
    );
}

void LevelNameDeletionPopup::setStatus(std::string text) {
    if (m_statusLabel) {
        m_statusLabel->setText(std::move(text));
    }
}

LevelNameDeletionPopup* LevelNameDeletionPopup::create(std::string initialName) {
    auto ret = new LevelNameDeletionPopup();
    if (ret->init(std::move(initialName))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

}