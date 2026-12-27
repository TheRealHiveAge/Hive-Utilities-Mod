#pragma once

#include "IconColorSession.hpp"
#include "IconSelection.hpp"

#include <Geode/Enums.hpp>
#include <Geode/ui/Popup.hpp>

#include <array>
#include <map>
#include <optional>
#include <utility>
#include <vector>

class PlayerObject;
class SimplePlayer;

namespace geode {
class Button;
class Label;
}

namespace hive::icons {

struct SingleIconColorEntry {
    IconType mode;
    int iconID;
    std::optional<IconColorPair> colors;
    std::optional<RGBColor> glow;
};

class SingleIconCustomizer : public geode::Popup {
protected:
    bool init() override;

public:
    static SingleIconCustomizer* create();
    static std::optional<IconColorPair> getColors(IconType mode, int iconID);
    static std::optional<RGBColor> getGlow(IconType mode, int iconID);
    static bool applyToPlayer(PlayerObject* player, IconType mode, int iconID);
    static std::vector<SingleIconColorEntry> savedColorEntries();
    static void replaceSavedColors(std::vector<SingleIconColorEntry> const& entries);
    static void setSavedColors(IconType mode, int iconID, std::optional<IconColorPair> colors);
    static void setSavedGlow(IconType mode, int iconID, std::optional<RGBColor> glow);

    void onClose(cocos2d::CCObject* sender) override;

private:
    using IconKey = std::pair<int, int>;

    IconColorSession& currentSession();
    IconGlowSession& currentGlowSession();
    RGBColor currentGlow();
    void selectMode(IconType mode);
    void updateModeButtons();
    void moveIcon(int direction);
    void openColorPicker(bool secondary);
    void openGlowPicker();
    void updatePreview();
    void resetCurrentIcon(cocos2d::CCObject* sender);
    void confirmChanges(cocos2d::CCObject* sender);

    std::map<IconKey, IconColorSession> m_sessions;
    std::map<IconKey, IconGlowSession> m_glowSessions;
    std::array<geode::Button*, 9> m_modeButtons{};
    IconType m_mode = IconType::Cube;
    int m_iconID = 1;
    SimplePlayer* m_previewPlayer = nullptr;
    geode::Label* m_modeLabel = nullptr;
    geode::Label* m_iconLabel = nullptr;
    geode::Button* m_primaryButton = nullptr;
    geode::Button* m_secondaryButton = nullptr;
    geode::Button* m_glowButton = nullptr;
    bool m_confirmed = false;
};

}