#include "SingleIconCustomizer.hpp"

#include "IconColorCustomizer.hpp"
#include "IconColorRouting.hpp"
#include "../PopupLayout.hpp"
#include "../Localization.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/GJRobotSprite.hpp>
#include <Geode/binding/GJSpiderSprite.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/SimplePlayer.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/PopupManager.hpp>
#include <Geode/utils/cocos.hpp>

#include <array>
#include <algorithm>
#include <charconv>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace hive::icons {

namespace {

constexpr std::array<IconType, 9> kIconModes{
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

constexpr int kMaximumIconID = 4096;
constexpr std::string_view kColorIndexKey = "single-icon-color-index";

bool isSupportedMode(IconType mode) {
    auto index = static_cast<int>(mode);
    return index >= 0 && static_cast<std::size_t>(index) < kIconModes.size();
}

cocos2d::ccColor3B toCocos(RGBColor color) {
    return {color.red, color.green, color.blue};
}

RGBColor fromCocos(cocos2d::ccColor3B color) {
    return {color.r, color.g, color.b};
}

RGBColor fromCocos(cocos2d::ccColor4B color) {
    return {color.r, color.g, color.b};
}

IconColorPair defaultColors() {
    auto manager = GameManager::sharedState();
    return {
        fromCocos(manager->colorForIdx(manager->getPlayerColor())),
        fromCocos(manager->colorForIdx(manager->getPlayerColor2())),
    };
}

std::string savedKey(IconType mode, int iconID, char const* channel) {
    return fmt::format("single-icon-colors-{}-{}-{}", static_cast<int>(mode), iconID, channel);
}

std::string savedGlowKey(IconType mode, int iconID, char const* channel) {
    return fmt::format("single-icon-glow-{}-{}-{}", static_cast<int>(mode), iconID, channel);
}

using IconKey = std::pair<int, int>;

std::vector<IconKey> registeredColorKeys() {
    auto encoded = Mod::get()->getSavedValue<std::string>(kColorIndexKey, "");
    std::vector<IconKey> keys;
    std::size_t start = 0;
    while (start < encoded.size()) {
        auto end = encoded.find(';', start);
        auto token = std::string_view(encoded).substr(
            start,
            end == std::string::npos ? std::string::npos : end - start
        );
        auto separator = token.find(':');
        if (separator != std::string_view::npos) {
            int mode = -1;
            int iconID = 0;
            auto modeText = token.substr(0, separator);
            auto idText = token.substr(separator + 1);
            auto [modeEnd, modeError] = std::from_chars(modeText.data(), modeText.data() + modeText.size(), mode);
            auto [idEnd, idError] = std::from_chars(idText.data(), idText.data() + idText.size(), iconID);
            if (modeError == std::errc{} && modeEnd == modeText.data() + modeText.size()
                && idError == std::errc{} && idEnd == idText.data() + idText.size()
                && mode >= 0 && mode <= 8 && iconID > 0) {
                keys.emplace_back(mode, iconID);
            }
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    return keys;
}

void updateRegisteredColorKey(IconType mode, int iconID, bool enabled) {
    auto keys = registeredColorKeys();
    auto key = IconKey{static_cast<int>(mode), iconID};
    std::erase(keys, key);
    auto mod = Mod::get();
    auto hasColors = mod->getSavedValue<bool>(savedKey(mode, iconID, "enabled"), false);
    auto hasGlow = mod->getSavedValue<bool>(savedGlowKey(mode, iconID, "enabled"), false);
    if (enabled || hasColors || hasGlow) {
        keys.push_back(key);
        std::sort(keys.begin(), keys.end());
    }

    std::string encoded;
    for (auto const& [modeID, itemID] : keys) {
        encoded += std::to_string(modeID) + ":" + std::to_string(itemID) + ";";
    }
    Mod::get()->setSavedValue(kColorIndexKey, encoded);
}

std::optional<IconColorPair> savedColors(IconType mode, int iconID) {
    if (!isSupportedMode(mode) || iconID <= 0) {
        return std::nullopt;
    }

    auto mod = Mod::get();
    if (!mod->getSavedValue<bool>(savedKey(mode, iconID, "enabled"), false)) {
        return std::nullopt;
    }

    auto fallback = defaultColors();
    return IconColorPair{
        fromCocos(mod->getSavedValue<cocos2d::ccColor3B>(savedKey(mode, iconID, "primary"), toCocos(fallback.primary))),
        fromCocos(mod->getSavedValue<cocos2d::ccColor3B>(savedKey(mode, iconID, "secondary"), toCocos(fallback.secondary))),
    };
}

std::optional<RGBColor> savedGlow(IconType mode, int iconID) {
    if (!isSupportedMode(mode) || iconID <= 0) {
        return std::nullopt;
    }
    auto mod = Mod::get();
    if (!mod->getSavedValue<bool>(savedGlowKey(mode, iconID, "enabled"), false)) {
        return std::nullopt;
    }
    auto fallback = defaultColors().primary;
    return fromCocos(mod->getSavedValue<cocos2d::ccColor3B>(
        savedGlowKey(mode, iconID, "color"), toCocos(fallback)
    ));
}

void saveColors(IconType mode, int iconID, std::optional<IconColorPair> colors) {
    auto mod = Mod::get();
    if (!colors) {
        mod->setSavedValue(savedKey(mode, iconID, "enabled"), false);
        updateRegisteredColorKey(mode, iconID, false);
        return;
    }

    mod->setSavedValue(savedKey(mode, iconID, "enabled"), true);
    mod->setSavedValue(savedKey(mode, iconID, "primary"), toCocos(colors->primary));
    mod->setSavedValue(savedKey(mode, iconID, "secondary"), toCocos(colors->secondary));
    updateRegisteredColorKey(mode, iconID, true);
}

void saveGlow(IconType mode, int iconID, std::optional<RGBColor> glow) {
    auto mod = Mod::get();
    if (!glow) {
        mod->setSavedValue(savedGlowKey(mode, iconID, "enabled"), false);
        updateRegisteredColorKey(mode, iconID, false);
        return;
    }
    mod->setSavedValue(savedGlowKey(mode, iconID, "enabled"), true);
    mod->setSavedValue(savedGlowKey(mode, iconID, "color"), toCocos(*glow));
    updateRegisteredColorKey(mode, iconID, true);
}

int currentIconID(IconType mode) {
    auto manager = GameManager::sharedState();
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

std::string modeName(IconType mode) {
    return std::string(hive::i18n::modeName(static_cast<int>(mode), hive::i18n::currentLanguage()));
}

std::string colorButtonText(hive::i18n::Text label, RGBColor color) {
    auto language = hive::i18n::currentLanguage();
    return fmt::format(
        "{} #{:02X}{:02X}{:02X}",
        hive::i18n::text(label, language),
        static_cast<unsigned int>(color.red),
        static_cast<unsigned int>(color.green),
        static_cast<unsigned int>(color.blue)
    );
}

}

std::optional<IconColorPair> SingleIconCustomizer::getColors(IconType mode, int iconID) {
    return savedColors(mode, iconID);
}

std::optional<RGBColor> SingleIconCustomizer::getGlow(IconType mode, int iconID) {
    return savedGlow(mode, iconID);
}

bool SingleIconCustomizer::applyToPlayer(PlayerObject* player, IconType mode, int iconID) {
    if (!player) {
        return false;
    }

    auto individualColors = savedColors(mode, iconID);
    auto colors = resolveIconColors(individualColors, IconColorCustomizer::displayColors(mode), defaultColors());
    auto primary = toCocos(colors.primary);
    auto secondary = toCocos(colors.secondary);
    auto glow = toCocos(savedGlow(mode, iconID).value_or(colors.primary));
    auto setColor = [](cocos2d::CCSprite* sprite, cocos2d::ccColor3B color) {
        if (sprite) {
            sprite->setColor(color);
        }
    };

    switch (colorTargetForMode(mode)) {
        case IconColorTarget::Icon:
            setColor(player->m_iconSprite, primary);
            setColor(player->m_iconSpriteSecondary, secondary);
            setColor(player->m_iconGlow, glow);
            break;
        case IconColorTarget::Robot:
            if (player->m_robotSprite) {
                player->m_robotSprite->updateColor01(primary);
                player->m_robotSprite->updateColor02(secondary);
                player->m_robotSprite->updateColors();
                player->m_robotSprite->updateGlowColor(glow, true);
            }
            break;
        case IconColorTarget::Spider:
            if (player->m_spiderSprite) {
                player->m_spiderSprite->updateColor01(primary);
                player->m_spiderSprite->updateColor02(secondary);
                player->m_spiderSprite->updateColors();
                player->m_spiderSprite->updateGlowColor(glow, true);
            }
            break;
        case IconColorTarget::Ufo:
            setColor(player->m_birdVehicle, primary);
            [[fallthrough]];
        case IconColorTarget::Vehicle:
            setColor(player->m_vehicleSprite, primary);
            setColor(player->m_vehicleSpriteSecondary, secondary);
            setColor(player->m_vehicleGlow, glow);
            break;
        case IconColorTarget::Unsupported:
            return false;
    }

    return individualColors.has_value();
}

std::vector<SingleIconColorEntry> SingleIconCustomizer::savedColorEntries() {
    std::vector<SingleIconColorEntry> entries;
    for (auto const& [mode, iconID] : registeredColorKeys()) {
        auto iconMode = static_cast<IconType>(mode);
        auto colors = savedColors(iconMode, iconID);
        auto glow = savedGlow(iconMode, iconID);
        if (colors || glow) {
            entries.push_back({iconMode, iconID, colors, glow});
        }
    }
    return entries;
}

void SingleIconCustomizer::setSavedColors(IconType mode, int iconID, std::optional<IconColorPair> colors) {
    if (!isSupportedMode(mode) || iconID <= 0) {
        return;
    }
    if (colors && !GameManager::sharedState()->isIconUnlocked(iconID, mode)) {
        return;
    }
    saveColors(mode, iconID, std::move(colors));
}

void SingleIconCustomizer::setSavedGlow(IconType mode, int iconID, std::optional<RGBColor> glow) {
    if (!isSupportedMode(mode) || iconID <= 0) {
        return;
    }
    if (glow && !GameManager::sharedState()->isIconUnlocked(iconID, mode)) {
        return;
    }
    saveGlow(mode, iconID, std::move(glow));
}

void SingleIconCustomizer::replaceSavedColors(std::vector<SingleIconColorEntry> const& entries) {
    for (auto const& [mode, iconID] : registeredColorKeys()) {
        saveColors(static_cast<IconType>(mode), iconID, std::nullopt);
        saveGlow(static_cast<IconType>(mode), iconID, std::nullopt);
    }

    auto manager = GameManager::sharedState();
    for (auto const& entry : entries) {
        if (isSupportedMode(entry.mode) && entry.iconID > 0 && manager->isIconUnlocked(entry.iconID, entry.mode)) {
            saveColors(entry.mode, entry.iconID, entry.colors);
            saveGlow(entry.mode, entry.iconID, entry.glow);
        }
    }
}

bool SingleIconCustomizer::init() {
    constexpr float popupWidth = 500.f;
    constexpr float popupHeight = 470.f;
    if (!Popup::init(popupWidth, popupHeight)) {
        return false;
    }
    hive::ui::fitPopupToScreen(this, popupWidth, popupHeight);

    auto language = hive::i18n::currentLanguage();
    this->setTitle(std::string(hive::i18n::text(hive::i18n::Text::SingleIconTitle, language)));
    m_iconID = currentIconID(m_mode);

    m_modeLabel = Label::create(
        fmt::format("{}: {}", hive::i18n::text(hive::i18n::Text::ModeLabel, language), modeName(m_mode)).c_str(),
        "goldFont.fnt"
    );
    m_modeLabel->setScale(.65f);
    m_mainLayer->addChildAtPosition(m_modeLabel, Anchor::Top, {0.f, -35.f});

    for (std::size_t index = 0; index < kIconModes.size(); ++index) {
        auto mode = kIconModes[index];
        auto buttonSprite = ButtonSprite::create(modeName(mode).c_str(), "goldFont.fnt", "GJ_button_01.png", .65f);
        auto button = Button::createWithNode(buttonSprite, [this, mode](Button*) {
            this->selectMode(mode);
        });
        button->setScale(.9f);
        auto column = static_cast<float>(index % 3);
        auto row = static_cast<float>(index / 3);
        m_modeButtons[index] = button;
        m_mainLayer->addChildAtPosition(button, Anchor::Center, {-150.f + column * 150.f, 124.f - row * 36.f});
    }

    m_previewPlayer = SimplePlayer::create(m_iconID);
    if (!m_previewPlayer) {
        return false;
    }
    m_previewPlayer->updatePlayerFrame(m_iconID, m_mode);
    m_mainLayer->addChildAtPosition(m_previewPlayer, Anchor::Center, {0.f, 8.f});

    m_iconLabel = Label::create(
        fmt::format("{}: {}", hive::i18n::text(hive::i18n::Text::IconLabel, language), m_iconID).c_str(),
        "chatFont.fnt"
    );
    m_iconLabel->setScale(.7f);
    m_mainLayer->addChildAtPosition(m_iconLabel, Anchor::Center, {0.f, -31.f});

    auto previousButton = Button::createWithNode(
        ButtonSprite::create("<", "goldFont.fnt", "GJ_button_01.png", .8f),
        [this](Button*) { this->moveIcon(-1); }
    );
    previousButton->setScale(.95f);
    m_mainLayer->addChildAtPosition(previousButton, Anchor::Center, {-130.f, -31.f});

    auto nextButton = Button::createWithNode(
        ButtonSprite::create(">", "goldFont.fnt", "GJ_button_01.png", .8f),
        [this](Button*) { this->moveIcon(1); }
    );
    nextButton->setScale(.95f);
    m_mainLayer->addChildAtPosition(nextButton, Anchor::Center, {130.f, -31.f});

    m_primaryButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::PrimaryColor, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .55f),
        [this](Button*) { this->openColorPicker(false); }
    );
    m_primaryButton->setScale(.9f);
    m_mainLayer->addChildAtPosition(m_primaryButton, Anchor::Center, {-125.f, -77.f});

    m_secondaryButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::SecondaryColor, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .55f),
        [this](Button*) { this->openColorPicker(true); }
    );
    m_secondaryButton->setScale(.9f);
    m_mainLayer->addChildAtPosition(m_secondaryButton, Anchor::Center, {125.f, -77.f});

    m_glowButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::GlowColor, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .55f),
        [this](Button*) { this->openGlowPicker(); }
    );
    m_glowButton->setScale(.9f);
    m_mainLayer->addChildAtPosition(m_glowButton, Anchor::Center, {0.f, -113.f});

    auto resetButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::DefaultColors, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .5f),
        [this](Button* sender) { this->resetCurrentIcon(sender); }
    );
    resetButton->setScale(.9f);
    m_mainLayer->addChildAtPosition(resetButton, Anchor::Center, {0.f, -151.f});

    auto confirmButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::Confirm, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .6f),
        [this](Button* sender) { this->confirmChanges(sender); }
    );
    confirmButton->setScale(.9f);
    m_mainLayer->addChildAtPosition(confirmButton, Anchor::Bottom, {-80.f, 24.f});

    auto cancelButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::Cancel, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .6f),
        [this](Button* sender) { this->onClose(sender); }
    );
    cancelButton->setScale(.9f);
    m_mainLayer->addChildAtPosition(cancelButton, Anchor::Bottom, {80.f, 24.f});

    this->updatePreview();
    return true;
}

IconColorSession& SingleIconCustomizer::currentSession() {
    auto key = IconKey{static_cast<int>(m_mode), m_iconID};
    auto [iterator, inserted] = m_sessions.try_emplace(key);
    if (inserted) {
        iterator->second.begin(
            savedColors(m_mode, m_iconID),
            resolveIconColors(std::nullopt, IconColorCustomizer::displayColors(m_mode), defaultColors())
        );
    }
    return iterator->second;
}

IconGlowSession& SingleIconCustomizer::currentGlowSession() {
    auto key = IconKey{static_cast<int>(m_mode), m_iconID};
    auto [iterator, inserted] = m_glowSessions.try_emplace(key);
    if (inserted) {
        iterator->second.begin(savedGlow(m_mode, m_iconID), currentSession().staged().primary);
    }
    return iterator->second;
}

RGBColor SingleIconCustomizer::currentGlow() {
    return currentGlowSession().confirm().value_or(currentSession().staged().primary);
}

void SingleIconCustomizer::selectMode(IconType mode) {
    if (!isSupportedMode(mode)) {
        return;
    }

    m_mode = mode;
    m_iconID = currentIconID(mode);
    this->updatePreview();
}

void SingleIconCustomizer::updateModeButtons() {
    for (std::size_t index = 0; index < kIconModes.size(); ++index) {
        auto button = m_modeButtons[index];
        if (!button) {
            continue;
        }
        auto mode = kIconModes[index];
        auto texture = mode == m_mode ? "GJ_button_02.png" : "GJ_button_01.png";
        button->setDisplayNode(ButtonSprite::create(modeName(mode).c_str(), "goldFont.fnt", texture, .65f));
    }
}

void SingleIconCustomizer::moveIcon(int direction) {
    auto manager = GameManager::sharedState();
    auto next = findNextAvailableIconID(m_iconID, direction, kMaximumIconID, [manager, this](int candidate) {
        return manager->isIconUnlocked(candidate, m_mode);
    });
    if (!next) {
        return;
    }

    m_iconID = *next;
    this->updatePreview();
}

void SingleIconCustomizer::openColorPicker(bool secondary) {
    auto color = secondary ? currentSession().staged().secondary : currentSession().staged().primary;
    auto picker = geode::ColorPickPopup::create(toCocos(color));
    if (!picker) {
        return;
    }

    picker->setCallback([this, secondary, color](cocos2d::ccColor4B const& selected) {
        auto updated = fromCocos(selected);
        if (updated != color) {
            if (secondary) {
                currentSession().setSecondary(updated);
            } else {
                currentSession().setPrimary(updated);
            }
            this->updatePreview();
        }
    });
    PopupManager::get().manage(picker).showInstant();
}

void SingleIconCustomizer::openGlowPicker() {
    auto color = currentGlow();
    auto picker = geode::ColorPickPopup::create(toCocos(color));
    if (!picker) {
        return;
    }

    picker->setCallback([this, color](cocos2d::ccColor4B const& selected) {
        auto updated = fromCocos(selected);
        if (updated != color) {
            currentGlowSession().set(updated);
            this->updatePreview();
        }
    });
    PopupManager::get().manage(picker).showInstant();
}

void SingleIconCustomizer::updatePreview() {
    auto language = hive::i18n::currentLanguage();
    this->updateModeButtons();
    if (m_modeLabel) {
        m_modeLabel->setText(fmt::format("{}: {}", hive::i18n::text(hive::i18n::Text::ModeLabel, language), modeName(m_mode)));
    }
    if (m_iconLabel) {
        m_iconLabel->setText(fmt::format("{}: {}", hive::i18n::text(hive::i18n::Text::IconLabel, language), m_iconID));
    }

    if (m_previewPlayer) {
        m_previewPlayer->updatePlayerFrame(m_iconID, m_mode);
        auto const& colors = currentSession().staged();
        m_previewPlayer->setColors(toCocos(colors.primary), toCocos(colors.secondary));
        m_previewPlayer->enableCustomGlowColor(toCocos(currentGlow()));
        if (m_primaryButton) {
            m_primaryButton->setDisplayNode(ButtonSprite::create(
                colorButtonText(hive::i18n::Text::PrimaryColor, colors.primary).c_str(),
                "goldFont.fnt", "GJ_button_01.png", .55f
            ));
        }
        if (m_secondaryButton) {
            m_secondaryButton->setDisplayNode(ButtonSprite::create(
                colorButtonText(hive::i18n::Text::SecondaryColor, colors.secondary).c_str(),
                "goldFont.fnt", "GJ_button_01.png", .55f
            ));
        }
        if (m_glowButton) {
            m_glowButton->setDisplayNode(ButtonSprite::create(
                colorButtonText(hive::i18n::Text::GlowColor, currentGlow()).c_str(),
                "goldFont.fnt", "GJ_button_01.png", .55f
            ));
        }
    }
}

void SingleIconCustomizer::resetCurrentIcon(cocos2d::CCObject*) {
    currentSession().reset(
        resolveIconColors(std::nullopt, IconColorCustomizer::displayColors(m_mode), defaultColors())
    );
    currentGlowSession().reset();
    this->updatePreview();
}

void SingleIconCustomizer::confirmChanges(cocos2d::CCObject* sender) {
    for (auto& [key, session] : m_sessions) {
        if (session.isModified()) {
            saveColors(static_cast<IconType>(key.first), key.second, session.confirm());
        }
    }
    for (auto& [key, session] : m_glowSessions) {
        if (session.isModified()) {
            saveGlow(static_cast<IconType>(key.first), key.second, session.confirm());
        }
    }

    m_confirmed = true;
    IconColorCustomizer::refreshGaragePreview();
    Popup::onClose(sender);
}

void SingleIconCustomizer::onClose(cocos2d::CCObject* sender) {
    if (!m_confirmed) {
        IconColorCustomizer::refreshGaragePreview();
    }
    Popup::onClose(sender);
}

SingleIconCustomizer* SingleIconCustomizer::create() {
    auto ret = new SingleIconCustomizer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }

    delete ret;
    return nullptr;
}

}