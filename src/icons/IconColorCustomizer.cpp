#include "IconColorCustomizer.hpp"
#include "SingleIconCustomizer.hpp"
#include "../PopupLayout.hpp"
#include "../Localization.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/GJGarageLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/SimplePlayer.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/PopupManager.hpp>
#include <Geode/utils/cocos.hpp>

#include <array>
#include <string>
#include <utility>

using namespace geode::prelude;

namespace hive::icons {

namespace {

constexpr std::array<IconType, 8> kIconModes{
    IconType::Cube,
    IconType::Ship,
    IconType::Ball,
    IconType::Ufo,
    IconType::Wave,
    IconType::Robot,
    IconType::Spider,
    IconType::Swing,
};

struct PreviewColors {
    IconType mode;
    IconColorPair colors;
};

std::optional<PreviewColors> g_preview;

bool isSupportedMode(IconType mode) {
    auto index = static_cast<int>(mode);
    return index >= 0 && static_cast<std::size_t>(index) < kIconModes.size();
}

IconType playerMode(PlayerObject* player) {
    if (player->m_isSwing) return IconType::Swing;
    if (player->m_isSpider) return IconType::Spider;
    if (player->m_isRobot) return IconType::Robot;
    if (player->m_isDart) return IconType::Wave;
    if (player->m_isBird) return IconType::Ufo;
    if (player->m_isBall) return IconType::Ball;
    if (player->m_isShip) return IconType::Ship;
    return IconType::Cube;
}

std::size_t modeIndex(IconType mode) {
    return static_cast<std::size_t>(static_cast<int>(mode));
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

std::string savedKey(IconType mode, char const* channel) {
    return fmt::format("icon-colors-{}-{}", static_cast<int>(mode), channel);
}

std::optional<IconColorPair> savedColors(IconType mode) {
    if (!isSupportedMode(mode)) {
        return std::nullopt;
    }

    auto mod = Mod::get();
    if (!mod->getSavedValue<bool>(savedKey(mode, "enabled"), false)) {
        return std::nullopt;
    }

    auto fallback = defaultColors();
    return IconColorPair{
        fromCocos(mod->getSavedValue<cocos2d::ccColor3B>(savedKey(mode, "primary"), toCocos(fallback.primary))),
        fromCocos(mod->getSavedValue<cocos2d::ccColor3B>(savedKey(mode, "secondary"), toCocos(fallback.secondary))),
    };
}

void saveColors(IconType mode, std::optional<IconColorPair> colors) {
    auto mod = Mod::get();
    if (!colors) {
        mod->setSavedValue(savedKey(mode, "enabled"), false);
        return;
    }

    mod->setSavedValue(savedKey(mode, "enabled"), true);
    mod->setSavedValue(savedKey(mode, "primary"), toCocos(colors->primary));
    mod->setSavedValue(savedKey(mode, "secondary"), toCocos(colors->secondary));
}

int iconID(IconType mode) {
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

void updateGarageNode(cocos2d::CCNode* node) {
    if (!node) {
        return;
    }

    if (auto garage = geode::cast::typeinfo_cast<GJGarageLayer*>(node)) {
        garage->updatePlayerColors();
        return;
    }

    for (auto child : node->getChildrenExt<cocos2d::CCNode*>()) {
        updateGarageNode(child);
    }
}

}

std::optional<IconColorPair> IconColorCustomizer::displayColors(IconType mode) {
    if (g_preview && g_preview->mode == mode) {
        return g_preview->colors;
    }
    return savedColors(mode);
}

std::optional<IconColorPair> IconColorCustomizer::storedColors(IconType mode) {
    return savedColors(mode);
}

void IconColorCustomizer::setStoredColors(IconType mode, std::optional<IconColorPair> colors) {
    if (isSupportedMode(mode)) {
        saveColors(mode, std::move(colors));
    }
}

void IconColorCustomizer::applyToPlayer(PlayerObject* player, IconType mode) {
    if (!player) {
        return;
    }

    if (auto colors = savedColors(mode)) {
        player->setColor(toCocos(colors->primary));
        player->setSecondColor(toCocos(colors->secondary));
    }
}

void IconColorCustomizer::applyToCurrentPlayer(PlayerObject* player, IconType mode, int iconID) {
    if (!player) {
        return;
    }

    SingleIconCustomizer::applyToPlayer(player, mode, iconID);
}

void IconColorCustomizer::applyToCurrentPlayer(PlayerObject* player) {
    if (player) {
        auto mode = playerMode(player);
        applyToCurrentPlayer(player, mode, iconID(mode));
    }
}

void IconColorCustomizer::refreshGaragePreview() {
    auto scene = cocos2d::CCDirector::sharedDirector()->getRunningScene();
    updateGarageNode(scene);
}

bool IconColorCustomizer::init() {
    constexpr float popupWidth = 440.f;
    constexpr float popupHeight = 390.f;
    if (!Popup::init(popupWidth, popupHeight)) {
        return false;
    }
    hive::ui::fitPopupToScreen(this, popupWidth, popupHeight);

    auto language = hive::i18n::currentLanguage();
    this->setTitle(std::string(hive::i18n::text(hive::i18n::Text::ColorsByModeTitle, language)));

    auto fallback = defaultColors();
    for (auto mode : kIconModes) {
        m_sessions[modeIndex(mode)].begin(savedColors(mode), fallback);
    }

    m_modeLabel = Label::create(
        fmt::format("{}: {}", hive::i18n::text(hive::i18n::Text::ModeLabel, language), modeName(m_mode)).c_str(),
        "goldFont.fnt"
    );
    m_modeLabel->setScale(.65f);
    m_mainLayer->addChildAtPosition(m_modeLabel, Anchor::Top, {0.f, -43.f});

    for (std::size_t index = 0; index < kIconModes.size(); ++index) {
        auto mode = kIconModes[index];
        auto buttonSprite = ButtonSprite::create(modeName(mode).c_str(), "goldFont.fnt", "GJ_button_01.png", .55f);
        auto button = Button::createWithNode(buttonSprite, [this, mode](Button*) {
            this->selectMode(mode);
        });
        button->setScale(.75f);
        auto column = static_cast<float>(index % 3);
        auto row = static_cast<float>(index / 3);
        m_mainLayer->addChildAtPosition(button, Anchor::Center, {-130.f + column * 130.f, 105.f - row * 38.f});
    }

    m_previewPlayer = SimplePlayer::create(iconID(m_mode));
    if (!m_previewPlayer) {
        return false;
    }
    m_previewPlayer->updatePlayerFrame(iconID(m_mode), m_mode);
    m_mainLayer->addChildAtPosition(m_previewPlayer, Anchor::Center, {0.f, -1.f});

    auto primaryButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::PrimaryColor, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .55f),
        [this](Button*) { this->openColorPicker(false); }
    );
    primaryButton->setScale(.8f);
    m_mainLayer->addChildAtPosition(primaryButton, Anchor::Center, {-95.f, -65.f});

    auto secondaryButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::SecondaryColor, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .55f),
        [this](Button*) { this->openColorPicker(true); }
    );
    secondaryButton->setScale(.8f);
    m_mainLayer->addChildAtPosition(secondaryButton, Anchor::Center, {95.f, -65.f});

    auto resetButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::DefaultColors, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .5f),
        [this](Button* sender) { this->resetCurrentMode(sender); }
    );
    resetButton->setScale(.75f);
    m_mainLayer->addChildAtPosition(resetButton, Anchor::Center, {0.f, -110.f});

    auto confirmButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::Confirm, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .6f),
        [this](Button* sender) { this->confirmChanges(sender); }
    );
    confirmButton->setScale(.8f);
    m_mainLayer->addChildAtPosition(confirmButton, Anchor::Bottom, {-65.f, 25.f});

    auto cancelButton = Button::createWithNode(
        ButtonSprite::create(std::string(hive::i18n::text(hive::i18n::Text::Cancel, language)).c_str(),
            "goldFont.fnt", "GJ_button_01.png", .6f),
        [this](Button* sender) { this->onClose(sender); }
    );
    cancelButton->setScale(.8f);
    m_mainLayer->addChildAtPosition(cancelButton, Anchor::Bottom, {65.f, 25.f});

    this->updatePreview();
    return true;
}

void IconColorCustomizer::selectMode(IconType mode) {
    if (!isSupportedMode(mode)) {
        return;
    }

    m_mode = mode;
    this->updatePreview();
}

void IconColorCustomizer::openColorPicker(bool secondary) {
    auto index = modeIndex(m_mode);
    auto color = secondary ? m_sessions[index].staged().secondary : m_sessions[index].staged().primary;
    auto initialColor = toCocos(color);
    auto picker = geode::ColorPickPopup::create(initialColor);
    if (!picker) {
        return;
    }

    picker->setCallback([this, index, secondary, color](cocos2d::ccColor4B const& selected) {
        auto updated = fromCocos(selected);
        if (updated != color) {
            if (secondary) {
                m_sessions[index].setSecondary(updated);
            } else {
                m_sessions[index].setPrimary(updated);
            }
            this->updatePreview();
        }
    });
    PopupManager::get().manage(picker).showInstant();
}

void IconColorCustomizer::updatePreview() {
    auto language = hive::i18n::currentLanguage();
    auto index = modeIndex(m_mode);
    auto const& colors = m_sessions[index].staged();
    if (m_modeLabel) {
        m_modeLabel->setText(fmt::format("{}: {}", hive::i18n::text(hive::i18n::Text::ModeLabel, language), modeName(m_mode)));
    }
    if (m_previewPlayer) {
        auto frame = iconID(m_mode);
        m_previewPlayer->updatePlayerFrame(frame, m_mode);
        m_previewPlayer->setColors(toCocos(colors.primary), toCocos(colors.secondary));
    }

    g_preview = PreviewColors{m_mode, colors};
    refreshGaragePreview();
}

void IconColorCustomizer::confirmChanges(cocos2d::CCObject* sender) {
    for (auto mode : kIconModes) {
        auto& session = m_sessions[modeIndex(mode)];
        if (session.isModified()) {
            saveColors(mode, session.confirm());
        }
    }

    m_confirmed = true;
    g_preview.reset();
    refreshGaragePreview();
    Popup::onClose(sender);
}

void IconColorCustomizer::resetCurrentMode(cocos2d::CCObject*) {
    m_sessions[modeIndex(m_mode)].reset(defaultColors());
    this->updatePreview();
}

void IconColorCustomizer::onClose(cocos2d::CCObject* sender) {
    if (!m_confirmed) {
        g_preview.reset();
        refreshGaragePreview();
    }
    Popup::onClose(sender);
}

IconColorCustomizer* IconColorCustomizer::create() {
    auto ret = new IconColorCustomizer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }

    delete ret;
    return nullptr;
}

}

class $modify(HiveGarageColorPreview, GJGarageLayer) {
    void updatePlayerColors() {
        GJGarageLayer::updatePlayerColors();
        if (!m_playerObject) {
            return;
        }

        auto colors = hive::icons::SingleIconCustomizer::getColors(m_iconType, m_iconID);
        if (colors) {
            m_playerObject->setColors(
                {colors->primary.red, colors->primary.green, colors->primary.blue},
                {colors->secondary.red, colors->secondary.green, colors->secondary.blue}
            );
        }
    }
};

class $modify(HivePlayerColorOverride, PlayerObject) {
    void switchedToMode(GameObjectType type) {
        PlayerObject::switchedToMode(type);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this);
    }

    void updatePlayerArt() {
        PlayerObject::updatePlayerArt();
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this);
    }

    void updatePlayerFrame(int frame) {
        PlayerObject::updatePlayerFrame(frame);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this, IconType::Cube, frame);
    }

    void updatePlayerShipFrame(int frame) {
        PlayerObject::updatePlayerShipFrame(frame);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this, IconType::Ship, frame);
    }

    void updatePlayerRollFrame(int frame) {
        PlayerObject::updatePlayerRollFrame(frame);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this, IconType::Ball, frame);
    }

    void updatePlayerBirdFrame(int frame) {
        PlayerObject::updatePlayerBirdFrame(frame);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this, IconType::Ufo, frame);
    }

    void updatePlayerDartFrame(int frame) {
        PlayerObject::updatePlayerDartFrame(frame);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this, IconType::Wave, frame);
    }

    void updatePlayerSwingFrame(int frame) {
        PlayerObject::updatePlayerSwingFrame(frame);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this, IconType::Swing, frame);
    }

    void updatePlayerJetpackFrame(int frame) {
        PlayerObject::updatePlayerJetpackFrame(frame);
        hive::icons::IconColorCustomizer::applyToCurrentPlayer(this, IconType::Jetpack, frame);
    }
};