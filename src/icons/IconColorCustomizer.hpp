#pragma once

#include "IconColorSession.hpp"

#include <Geode/Enums.hpp>
#include <Geode/ui/Popup.hpp>

#include <array>
#include <optional>

class PlayerObject;
class SimplePlayer;

namespace geode {
class Label;
}

namespace hive::icons {

class IconColorCustomizer : public geode::Popup {
protected:
    bool init() override;

public:
    static IconColorCustomizer* create();
    static std::optional<IconColorPair> displayColors(IconType mode);
    static std::optional<IconColorPair> storedColors(IconType mode);
    static void setStoredColors(IconType mode, std::optional<IconColorPair> colors);
    static void applyToPlayer(PlayerObject* player, IconType mode);
    static void applyToCurrentPlayer(PlayerObject* player);
    static void applyToCurrentPlayer(PlayerObject* player, IconType mode, int iconID);
    static void refreshGaragePreview();

    void onClose(cocos2d::CCObject* sender) override;

private:
    void selectMode(IconType mode);
    void openColorPicker(bool secondary);
    void updatePreview();
    void confirmChanges(cocos2d::CCObject* sender);
    void resetCurrentMode(cocos2d::CCObject* sender);

    std::array<IconColorSession, 8> m_sessions;
    IconType m_mode = IconType::Cube;
    SimplePlayer* m_previewPlayer = nullptr;
    geode::Label* m_modeLabel = nullptr;
    bool m_confirmed = false;
};

}