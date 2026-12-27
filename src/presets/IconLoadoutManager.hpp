#pragma once

#include "IconLoadoutCodec.hpp"

#include <Geode/ui/Popup.hpp>

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace geode {
class Label;
class TextInput;
}

namespace hive::presets {

struct LoadoutApplyResult {
    bool found = false;
    int unavailableIcons = 0;
    int unavailableIndividualColors = 0;
};

class IconLoadoutManager : public geode::Popup {
protected:
    bool init() override;

public:
    static IconLoadoutManager* create();
    static bool saveColorPreset(std::string_view name);
    static bool saveLoadout(std::string_view name);
    static bool applyColorPreset(std::string_view name);
    static LoadoutApplyResult applyLoadout(std::string_view name);
    static std::optional<IconLoadoutArchive> readArchive();

    void onClose(cocos2d::CCObject* sender) override;

private:
    void refreshEntries();
    void moveSelection(int direction);
    void saveColorPresetFromInput(cocos2d::CCObject* sender);
    void saveLoadoutFromInput(cocos2d::CCObject* sender);
    void applySelected(cocos2d::CCObject* sender);
    void updateSelectionLabel();
    void setStatus(std::string const& text);

    std::vector<std::pair<bool, std::string>> m_entries;
    std::size_t m_selection = 0;
    geode::TextInput* m_nameInput = nullptr;
    geode::Label* m_selectionLabel = nullptr;
    geode::Label* m_statusLabel = nullptr;
};

}