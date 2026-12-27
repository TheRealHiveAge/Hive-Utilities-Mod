#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <ctime>
#include <string>

using namespace geode::prelude;

namespace hive {
    int inputPresses = 0;
    int inputReleases = 0;
    std::string lastInput = "No input recorded";

    int getInt(char const* key, int fallback = 0) {
        return Mod::get()->getSavedValue<int>(key, fallback);
    }
    void setInt(char const* key, int value) {
        Mod::get()->setSavedValue<int>(key, value);
    }
    bool getBool(char const* key, bool fallback = false) {
        return Mod::get()->getSavedValue<bool>(key, fallback);
    }
    void setBool(char const* key, bool value) {
        Mod::get()->setSavedValue<bool>(key, value);
    }
    std::string getString(char const* key, std::string fallback = {}) {
        return Mod::get()->getSavedValue<std::string>(key, fallback);
    }
    void setString(char const* key, std::string const& value) {
        Mod::get()->setSavedValue<std::string>(key, value);
    }
    std::string timeNow() {
        auto now = std::time(nullptr);
        std::tm local{};
    #if defined(_WIN32)
        localtime_s(&local, &now);
    #else
        localtime_r(&now, &local);
    #endif
        char out[32]{};
        std::strftime(out, sizeof(out), "%Y-%m-%d %H:%M", &local);
        return out;
    }
    void alert(std::string const& title, std::string const& body) {
        setString("notification-last", title + ": " + body);
        setInt("notification-count", getInt("notification-count") + 1);
        FLAlertLayer::create(title, body, "Close")->show();
    }
    CCMenuItemSpriteExtra* button(char const* text, CCObject* target, SEL_MenuHandler cb) {
        auto sprite = ButtonSprite::create(text);
        if (!sprite) return nullptr;
        return CCMenuItemSpriteExtra::create(sprite, target, cb);
    }
}

class $modify(HiveUtilitiesMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto menu = CCMenu::create();
        auto launch = hive::button("HIVE", this, menu_selector(HiveUtilitiesMenuLayer::onHive));
        if (!menu || !launch) return true;
        launch->setID("hive-launch-button"_spr);
        menu->addChild(launch);
        menu->setPosition({72.f, 38.f});
        menu->setID("hive-launcher-menu"_spr);
        this->addChild(menu, 100);

        if (hive::getBool("widget-enabled", false)) {
            auto widget = CCLabelBMFont::create("HIVE | Session active", "bigFont.fnt");
            if (widget) {
                widget->setID("hive-session-widget"_spr);
                widget->setScale(.35f);
                auto size = CCDirector::sharedDirector()->getWinSize();
                widget->setPosition({size.width / 2.f, size.height - 18.f});
                this->addChild(widget, 99);
            }
        }
        return true;
    }

    void onHive(CCObject*) {
        if (auto existing = this->getChildByID("hive-tools-menu"_spr)) {
            existing->removeFromParentAndCleanup(true);
            return;
        }
        if (!hive::getBool("modules-enabled", true)) {
            hive::alert("Hive Modules", "Built-in modules are disabled. Open Hive Modules from Settings to enable them again.");
            return;
        }

        auto size = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setID("hive-tools-menu"_spr);
        menu->setPosition({size.width / 2.f, size.height / 2.f});

        struct Item { char const* name; SEL_MenuHandler callback; };
        Item items[] = {
            {"Dashboard", menu_selector(HiveUtilitiesMenuLayer::onDashboard)},
            {"Goals", menu_selector(HiveUtilitiesMenuLayer::onGoals)},
            {"Input Monitor", menu_selector(HiveUtilitiesMenuLayer::onInputMonitor)},
            {"Trigger Organizer", menu_selector(HiveUtilitiesMenuLayer::onTriggerOrganizer)},
            {"Build Notes", menu_selector(HiveUtilitiesMenuLayer::onBuildNotes)},
            {"Modules", menu_selector(HiveUtilitiesMenuLayer::onModules)},
            {"Themes", menu_selector(HiveUtilitiesMenuLayer::onThemes)},
            {"Profiles", menu_selector(HiveUtilitiesMenuLayer::onProfiles)},
            {"Notifications", menu_selector(HiveUtilitiesMenuLayer::onNotifications)},
            {"Commands", menu_selector(HiveUtilitiesMenuLayer::onCommands)},
            {"Widgets", menu_selector(HiveUtilitiesMenuLayer::onWidgets)},
            {"Extensions", menu_selector(HiveUtilitiesMenuLayer::onExtensions)},
            {"Cloud", menu_selector(HiveUtilitiesMenuLayer::onCloud)},
            {"Settings", menu_selector(HiveUtilitiesMenuLayer::onSettings)}
        };

        constexpr int columns = 3;
        constexpr float xGap = 112.f;
        constexpr float yGap = 45.f;
        for (int i = 0; i < 14; ++i) {
            auto item = hive::button(items[i].name, this, items[i].callback);
            if (!item) continue;
            item->setScale(.58f);
            item->setPosition({
                (static_cast<float>(i % columns) - 1.f) * xGap,
                (2.f - static_cast<float>(i / columns)) * yGap
            });
            menu->addChild(item);
        }
        auto close = hive::button("Close", this, menu_selector(HiveUtilitiesMenuLayer::onClose));
        if (close) {
            close->setScale(.58f);
            close->setPosition({0.f, -3.f * yGap});
            menu->addChild(close);
        }
        this->addChild(menu, 101);
    }

    void onClose(CCObject*) {
        if (auto menu = this->getChildByID("hive-tools-menu"_spr))
            menu->removeFromParentAndCleanup(true);
    }

    void onDashboard(CCObject*) {
        hive::alert("Hive | Dashboard", fmt::format(
            "SESSION SUMMARY\n\nInput presses: {}\nInput releases: {}\nLast input: {}\n\nGoal: {}/{} inputs\nBuild notes: {}\nProfile: {}\nTheme: {}\nModules: {}",
            hive::inputPresses, hive::inputReleases, hive::lastInput,
            hive::getInt("goal-progress"), hive::getInt("goal-target", 100),
            hive::getInt("notes-count"),
            hive::getString("profile", "Default"),
            hive::getString("theme", "Violet"),
            hive::getBool("modules-enabled", true) ? "Enabled" : "Disabled"
        ));
    }

    void onGoals(CCObject*) {
        int target = hive::getInt("goal-target", 100);
        target = target == 100 ? 250 : target == 250 ? 500 : 100;
        hive::setInt("goal-target", target);
        hive::alert("Session Goals", fmt::format(
            "Session goal set to {} registered gameplay inputs. Current progress: {}.",
            target, hive::getInt("goal-progress")
        ));
    }

    void onInputMonitor(CCObject*) {
        bool enabled = !hive::getBool("input-monitor-enabled", true);
        hive::setBool("input-monitor-enabled", enabled);
        hive::alert("Input Monitor", fmt::format(
            "Monitor: {}\nPresses: {}\nReleases: {}\nLast event: {}\n\nInput events are captured from PlayerObject press/release callbacks.",
            enabled ? "ON" : "OFF", hive::inputPresses, hive::inputReleases, hive::lastInput
        ));
    }

    void onTriggerOrganizer(CCObject*) {
        hive::alert("Trigger Organizer",
            "Not active yet. Safe trigger scanning requires a verified editor object/group traversal API. This build does not alter level objects or claim to have scanned them.");
    }

    void onBuildNotes(CCObject*) {
        int count = hive::getInt("notes-count") + 1;
        hive::setInt("notes-count", count);
        auto note = fmt::format("Session checkpoint #{} | {}", count, hive::timeNow());
        hive::setString("notes-last", note);
        hive::alert("Build Notes", fmt::format("{}\n\nLatest saved note:\n{}", note, hive::getString("notes-last")));
    }

    void onModules(CCObject*) {
        bool enabled = !hive::getBool("modules-enabled", true);
        hive::setBool("modules-enabled", enabled);
        hive::alert("Hive Modules", enabled ? "Built-in Hive modules enabled." : "Built-in Hive modules disabled. The HIVE launcher remains available.");
    }

    void onThemes(CCObject*) {
        bool midnight = hive::getString("theme", "Violet") != "Midnight";
        hive::setString("theme", midnight ? "Midnight" : "Violet");
        hive::alert("Hive Themes", fmt::format("{} theme selected and saved.", midnight ? "Midnight" : "Violet"));
    }

    void onProfiles(CCObject*) {
        int index = (hive::getInt("profile-index") + 1) % 3;
        char const* names[] = {"Default", "Creator", "Practice"};
        hive::setInt("profile-index", index);
        hive::setString("profile", names[index]);
        hive::alert("Hive Profiles", fmt::format("Active profile: {}. Profile selection is saved locally.", names[index]));
    }

    void onNotifications(CCObject*) {
        hive::alert("Hive Notifications", fmt::format(
            "Local notification count: {}\n\nLatest:\n{}",
            hive::getInt("notification-count"),
            hive::getString("notification-last", "No notifications yet.")
        ));
    }

    void onCommands(CCObject*) {
        hive::setInt("goal-progress", 0);
        hive::alert("Hive Commands", "Executed: reset-session-goal. Session goal progress was reset.");
    }

    void onWidgets(CCObject*) {
        bool enabled = !hive::getBool("widget-enabled", false);
        hive::setBool("widget-enabled", enabled);
        if (enabled) {
            auto widget = CCLabelBMFont::create("HIVE | Session widget", "bigFont.fnt");
            if (widget) {
                widget->setID("hive-session-widget"_spr);
                widget->setScale(.35f);
                auto size = CCDirector::sharedDirector()->getWinSize();
                widget->setPosition({size.width / 2.f, size.height - 18.f});
                this->addChild(widget, 99);
            }
        } else if (auto widget = this->getChildByID("hive-session-widget"_spr)) {
            widget->removeFromParentAndCleanup(true);
        }
        hive::alert("Hive Widgets", enabled ? "Session widget enabled on the main menu." : "Session widget disabled.");
    }

    void onExtensions(CCObject*) {
        hive::alert("Hive Extensions", fmt::format(
            "{} Geode mods are loaded. Geode manages installation and loading; Hive does not execute downloaded code itself.",
            Loader::get()->getAllMods().size()
        ));
    }

    void onCloud(CCObject*) {
        hive::alert("Hive Cloud", "Unavailable: no backend or account service is configured. Current preferences and session data are stored locally.");
    }

    void onSettings(CCObject*) {
        hive::alert("Hive Settings", fmt::format(
            "Theme: {}\nProfile: {}\nInput Monitor: {}\nSession Widget: {}\nModules: {}",
            hive::getString("theme", "Violet"),
            hive::getString("profile", "Default"),
            hive::getBool("input-monitor-enabled", true) ? "ON" : "OFF",
            hive::getBool("widget-enabled", false) ? "ON" : "OFF",
            hive::getBool("modules-enabled", true) ? "ON" : "OFF"
        ));
    }
};

class $modify(HiveInputMonitorPlayer, PlayerObject) {
    bool pushButton(PlayerButton button) {
        bool result = PlayerObject::pushButton(button);
        if (hive::getBool("input-monitor-enabled", true)) {
            ++hive::inputPresses;
            hive::lastInput = fmt::format("Press: button {}", static_cast<int>(button));
            hive::setInt("goal-progress", hive::getInt("goal-progress") + 1);
        }
        return result;
    }

    bool releaseButton(PlayerButton button) {
        bool result = PlayerObject::releaseButton(button);
        if (hive::getBool("input-monitor-enabled", true)) {
            ++hive::inputReleases;
            hive::lastInput = fmt::format("Release: button {}", static_cast<int>(button));
        }
        return result;
    }
};
