#include "IconLoadoutManager.hpp"

#include "../icons/IconColorCustomizer.hpp"
#include "../icons/SingleIconCustomizer.hpp"
#include "../PopupLayout.hpp"
#include "../Localization.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/PopupManager.hpp>
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <utility>

using namespace geode::prelude;

namespace hive::presets {

namespace {

constexpr std::array<IconType, 9> kLoadoutModes{
    IconType::Cube,
    IconType::Ship,
    IconType::Ball,
    IconType::Ufo,
    IconType::Wave,
    IconType::Robot,
    IconType::Spider,
    IconType::Swing,
    IconType::Jetpack,
};

constexpr std::string_view kArchiveKey = "hive-icon-loadout-archive";

std::string normalizeName(std::string_view name) {
    auto first = name.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }
    auto last = name.find_last_not_of(" \t\r\n");
    auto result = std::string(name.substr(first, last - first + 1));
    if (result.size() > 32) {
        result.resize(32);
    }
    return result;
}

void storeArchive(IconLoadoutArchive const& archive) {
    Mod::get()->setSavedValue(kArchiveKey, serializeArchive(archive));
}

int currentIconID(GameManager* manager, IconType mode) {
    switch (mode) {
        case IconType::Cube: return manager->getPlayerFrame();
        case IconType::Ship: return manager->getPlayerShip();
        case IconType::Ball: return manager->getPlayerBall();
        case IconType::Ufo: return manager->getPlayerBird();
        case IconType::Wave: return manager->getPlayerDart();
        case IconType::Robot: return manager->getPlayerRobot();
        case IconType::Spider: return manager->getPlayerSpider();
        case IconType::Swing: return manager->getPlayerSwing();
        case IconType::Jetpack: return manager->getPlayerJetpack();
        default: return 1;
    }
}

void setCurrentIconID(GameManager* manager, IconType mode, int id) {
    switch (mode) {
        case IconType::Cube: manager->setPlayerFrame(id); break;
        case IconType::Ship: manager->setPlayerShip(id); break;
        case IconType::Ball: manager->setPlayerBall(id); break;
        case IconType::Ufo: manager->setPlayerBird(id); break;
        case IconType::Wave: manager->setPlayerDart(id); break;
        case IconType::Robot: manager->setPlayerRobot(id); break;
        case IconType::Spider: manager->setPlayerSpider(id); break;
        case IconType::Swing: manager->setPlayerSwing(id); break;
        case IconType::Jetpack: manager->setPlayerJetpack(id); break;
        default: break;
    }
}

template <class Callback>
Button* createButton(char const* text, float scale, Callback&& callback) {
    auto sprite = ButtonSprite::create(text, "goldFont.fnt", "GJ_button_01.png", .55f);
    auto button = Button::createWithNode(sprite, std::forward<Callback>(callback));
    button->setScale(scale);
    return button;
}

}

std::optional<IconLoadoutArchive> IconLoadoutManager::readArchive() {
    auto stored = Mod::get()->getSavedValue<std::string>(kArchiveKey, "");
    return parseArchive(stored);
}

bool IconLoadoutManager::saveColorPreset(std::string_view name) {
    auto normalized = normalizeName(name);
    if (normalized.empty()) return false;

    auto archive = readArchive();
    if (!archive) return false;

    NamedColorPreset preset;
    preset.name = normalized;
    for (std::size_t index = 0; index < 8; ++index) {
        preset.modeColors[index] = icons::IconColorCustomizer::storedColors(static_cast<IconType>(index));
    }

    auto existing = std::find_if(archive->colorPresets.begin(), archive->colorPresets.end(), [&](auto const& item) {
        return item.name == normalized;
    });
    if (existing == archive->colorPresets.end()) {
        archive->colorPresets.push_back(std::move(preset));
    } else {
        *existing = std::move(preset);
    }
    storeArchive(*archive);
    return true;
}

bool IconLoadoutManager::saveLoadout(std::string_view name) {
    auto normalized = normalizeName(name);
    if (normalized.empty()) return false;

    auto archive = readArchive();
    if (!archive) return false;

    NamedIconLoadout loadout;
    loadout.name = normalized;
    auto manager = GameManager::sharedState();
    for (std::size_t index = 0; index < kLoadoutModes.size(); ++index) {
        loadout.selectedIconIDs[index] = currentIconID(manager, kLoadoutModes[index]);
        if (index < loadout.modeColors.size()) {
            loadout.modeColors[index] = icons::IconColorCustomizer::storedColors(kLoadoutModes[index]);
        }
    }
    for (auto const& entry : icons::SingleIconCustomizer::savedColorEntries()) {
        loadout.individualColors.push_back({static_cast<int>(entry.mode), entry.iconID, entry.colors, entry.glow});
    }

    auto existing = std::find_if(archive->loadouts.begin(), archive->loadouts.end(), [&](auto const& item) {
        return item.name == normalized;
    });
    if (existing == archive->loadouts.end()) {
        archive->loadouts.push_back(std::move(loadout));
    } else {
        *existing = std::move(loadout);
    }
    storeArchive(*archive);
    return true;
}

bool IconLoadoutManager::applyColorPreset(std::string_view name) {
    auto archive = readArchive();
    if (!archive) return false;
    auto preset = std::find_if(archive->colorPresets.begin(), archive->colorPresets.end(), [&](auto const& item) {
        return item.name == name;
    });
    if (preset == archive->colorPresets.end()) return false;

    for (std::size_t index = 0; index < preset->modeColors.size(); ++index) {
        icons::IconColorCustomizer::setStoredColors(static_cast<IconType>(index), preset->modeColors[index]);
    }
    icons::IconColorCustomizer::refreshGaragePreview();
    return true;
}

LoadoutApplyResult IconLoadoutManager::applyLoadout(std::string_view name) {
    LoadoutApplyResult result;
    auto archive = readArchive();
    if (!archive) return result;
    auto loadout = std::find_if(archive->loadouts.begin(), archive->loadouts.end(), [&](auto const& item) {
        return item.name == name;
    });
    if (loadout == archive->loadouts.end()) return result;
    result.found = true;

    auto manager = GameManager::sharedState();
    for (std::size_t index = 0; index < kLoadoutModes.size(); ++index) {
        auto mode = kLoadoutModes[index];
        auto id = loadout->selectedIconIDs[index];
        if (id > 0 && manager->isIconUnlocked(id, mode)) {
            setCurrentIconID(manager, mode, id);
        } else {
            ++result.unavailableIcons;
        }
        if (index < loadout->modeColors.size()) {
            icons::IconColorCustomizer::setStoredColors(mode, loadout->modeColors[index]);
        }
    }

    std::vector<icons::SingleIconColorEntry> individualColors;
    for (auto const& entry : loadout->individualColors) {
        if (entry.mode < 0 || entry.mode > 8 || entry.iconID <= 0) {
            ++result.unavailableIndividualColors;
            continue;
        }
        auto mode = static_cast<IconType>(entry.mode);
        if (manager->isIconUnlocked(entry.iconID, mode)) {
            individualColors.push_back({mode, entry.iconID, entry.colors, entry.glow});
        } else {
            ++result.unavailableIndividualColors;
        }
    }
    icons::SingleIconCustomizer::replaceSavedColors(individualColors);
    icons::IconColorCustomizer::refreshGaragePreview();
    return result;
}

bool IconLoadoutManager::init() {
    constexpr float popupWidth = 470.f;
    constexpr float popupHeight = 380.f;
    if (!Popup::init(popupWidth, popupHeight)) return false;
    hive::ui::fitPopupToScreen(this, popupWidth, popupHeight);
    auto language = hive::i18n::currentLanguage();
    this->setTitle(std::string(hive::i18n::text(hive::i18n::Text::LoadoutTitle, language)));

    m_nameInput = TextInput::create(
        300.f, std::string(hive::i18n::text(hive::i18n::Text::LoadoutNamePlaceholder, language)), "chatFont.fnt"
    );
    m_nameInput->setMaxCharCount(32);
    m_mainLayer->addChildAtPosition(m_nameInput, Anchor::Top, {0.f, -48.f});

    m_selectionLabel = Label::create(
        std::string(hive::i18n::text(hive::i18n::Text::NoSavedItems, language)).c_str(), "chatFont.fnt"
    );
    m_selectionLabel->setScale(.7f);
    m_mainLayer->addChildAtPosition(m_selectionLabel, Anchor::Center, {0.f, 70.f});

    auto previousButton = createButton("<", .7f, [this](Button*) { this->moveSelection(-1); });
    m_mainLayer->addChildAtPosition(previousButton, Anchor::Center, {-130.f, 25.f});
    auto nextButton = createButton(">", .7f, [this](Button*) { this->moveSelection(1); });
    m_mainLayer->addChildAtPosition(nextButton, Anchor::Center, {130.f, 25.f});
    auto applyButton = createButton(
        std::string(hive::i18n::text(hive::i18n::Text::ApplySelected, language)).c_str(), .8f,
        [this](Button* sender) { this->applySelected(sender); }
    );
    m_mainLayer->addChildAtPosition(applyButton, Anchor::Center, {0.f, 25.f});

    auto savePresetButton = createButton(
        std::string(hive::i18n::text(hive::i18n::Text::SaveColorPreset, language)).c_str(), .72f, [this](Button* sender) {
        this->saveColorPresetFromInput(sender);
    });
    m_mainLayer->addChildAtPosition(savePresetButton, Anchor::Center, {-105.f, -40.f});
    auto saveLoadoutButton = createButton(
        std::string(hive::i18n::text(hive::i18n::Text::SaveLoadout, language)).c_str(), .72f, [this](Button* sender) {
        this->saveLoadoutFromInput(sender);
    });
    m_mainLayer->addChildAtPosition(saveLoadoutButton, Anchor::Center, {105.f, -40.f});

    m_statusLabel = Label::create("", "chatFont.fnt");
    m_statusLabel->setScale(.58f);
    m_statusLabel->setMaxWidth(m_mainLayer->getContentWidth() - 30.f);
    m_statusLabel->setAlignment(Label::Alignment::Center);
    m_mainLayer->addChildAtPosition(m_statusLabel, Anchor::Bottom, {0.f, 63.f});

    this->refreshEntries();
    return true;
}

void IconLoadoutManager::refreshEntries() {
    auto archive = readArchive();
    m_entries.clear();
    if (archive) {
        for (auto const& preset : archive->colorPresets) {
            m_entries.emplace_back(false, preset.name);
        }
        for (auto const& loadout : archive->loadouts) {
            m_entries.emplace_back(true, loadout.name);
        }
    }
    if (m_selection >= m_entries.size()) m_selection = 0;
    this->updateSelectionLabel();
}

void IconLoadoutManager::moveSelection(int direction) {
    if (m_entries.empty()) return;
    auto count = static_cast<int>(m_entries.size());
    auto next = (static_cast<int>(m_selection) + direction + count) % count;
    m_selection = static_cast<std::size_t>(next);
    this->updateSelectionLabel();
}

void IconLoadoutManager::saveColorPresetFromInput(cocos2d::CCObject*) {
    if (!saveColorPreset(m_nameInput->getString())) {
        this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::InvalidColorPresetName)));
        return;
    }
    this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::ColorPresetSaved)));
    this->refreshEntries();
}

void IconLoadoutManager::saveLoadoutFromInput(cocos2d::CCObject*) {
    if (!saveLoadout(m_nameInput->getString())) {
        this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::InvalidLoadoutName)));
        return;
    }
    this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::LoadoutSaved)));
    this->refreshEntries();
}

void IconLoadoutManager::applySelected(cocos2d::CCObject*) {
    if (m_entries.empty()) {
        this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::NoSavedPresetsOrLoadouts)));
        return;
    }

    auto const& [isLoadout, name] = m_entries[m_selection];
    if (!isLoadout) {
        this->setStatus(std::string(hive::i18n::text(applyColorPreset(name)
            ? hive::i18n::Text::ColorPresetApplied
            : hive::i18n::Text::InvalidColorPreset)));
        return;
    }

    auto result = applyLoadout(name);
    if (!result.found) {
        this->setStatus(std::string(hive::i18n::text(hive::i18n::Text::InvalidLoadout)));
        return;
    }
    this->setStatus(fmt::format(
        fmt::runtime(std::string(hive::i18n::text(hive::i18n::Text::LoadoutAppliedUnavailable))),
        result.unavailableIcons + result.unavailableIndividualColors
    ));
}

void IconLoadoutManager::updateSelectionLabel() {
    if (!m_selectionLabel) return;
    if (m_entries.empty()) {
        m_selectionLabel->setText(std::string(hive::i18n::text(hive::i18n::Text::NoSavedItems)));
        return;
    }
    auto const& [isLoadout, name] = m_entries[m_selection];
    auto label = isLoadout ? hive::i18n::Text::LoadoutLabel : hive::i18n::Text::PresetLabel;
    m_selectionLabel->setText(fmt::format("{}: {}", hive::i18n::text(label), name));
}

void IconLoadoutManager::setStatus(std::string const& text) {
    if (m_statusLabel) m_statusLabel->setText(text);
}

void IconLoadoutManager::onClose(cocos2d::CCObject* sender) {
    Popup::onClose(sender);
}

IconLoadoutManager* IconLoadoutManager::create() {
    auto ret = new IconLoadoutManager();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

}