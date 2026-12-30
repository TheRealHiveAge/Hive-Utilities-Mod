#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <ctime>
#include <chrono>
#include <deque>
#include <string>

using namespace geode::prelude;

namespace hive {
    int inputPresses = 0;
    int inputReleases = 0;
    std::string lastInput = "No input recorded";
    bool jumpHeld = false;
    std::deque<std::chrono::steady_clock::time_point> inputTimestamps;
    void registerInput(bool pressed, PlayerButton button) {
        auto now = std::chrono::steady_clock::now();
        if (pressed) {
            ++inputPresses;
            jumpHeld = true;
            inputTimestamps.push_back(now);
            lastInput = "JUMP pressed";
        } else {
            ++inputReleases;
            jumpHeld = false;
            lastInput = "JUMP released";
        }
        while (!inputTimestamps.empty() && now - inputTimestamps.front() > std::chrono::seconds(1))
            inputTimestamps.pop_front();
    }
    int getInputCPS() {
        auto now = std::chrono::steady_clock::now();
        while (!inputTimestamps.empty() && now - inputTimestamps.front() > std::chrono::seconds(1))
            inputTimestamps.pop_front();
        return static_cast<int>(inputTimestamps.size());
    }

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
        FLAlertLayer::create(title.c_str(), body, "Close")->show();
    }
    // Hive-native control: fixed geometry and no Geode ButtonSprite zoom.
    CCMenuItemSprite* button(char const* text, CCObject* target, SEL_MenuHandler cb) {
        auto makeState = [text](ccColor4B background, ccColor3B foreground) -> CCNode* {
            std::string labelText = text ? text : "";
            float width = std::clamp(28.f + static_cast<float>(labelText.size()) * 6.2f, 76.f, 148.f);
            constexpr float height = 24.f;
            auto root = CCNode::create();
            if (!root) return nullptr;
            root->setContentSize({width, height});
            auto plate = CCLayerColor::create(background, width, height);
            if (!plate) return nullptr;
            plate->setAnchorPoint({0.f, 0.f});
            plate->setPosition({0.f, 0.f});
            root->addChild(plate);
            auto edge = CCLayerColor::create(ccc4(92, 202, 214, 255), width, 1.f);
            if (edge) {
                edge->setAnchorPoint({0.f, 0.f});
                edge->setPosition({0.f, height - 1.f});
                root->addChild(edge);
            }
            auto label = CCLabelBMFont::create(labelText.c_str(), "bigFont.fnt");
            if (label) {
                label->setPosition({width / 2.f, height / 2.f});
                label->setScale(.235f);
                label->setColor(foreground);
                root->addChild(label);
            }
            return root;
        };
        bool midnight = getString("theme", "Violet") == "Midnight";
        auto normal = makeState(midnight ? ccc4(31, 43, 61, 255) : ccc4(35, 48, 68, 255), ccc3(222, 239, 245));
        auto selected = makeState(midnight ? ccc4(46, 69, 87, 255) : ccc4(49, 76, 91, 255), ccc3(255, 255, 255));
        if (!normal || !selected) return nullptr;
        auto item = CCMenuItemSprite::create(normal, selected, target, cb);
        if (item) item->setAnchorPoint({.5f, .5f});
        return item;
    }
}


class HiveInputMonitorOverlay : public CCLayer {
    CCLayerColor* m_jumpTile = nullptr;
    CCLabelBMFont* m_cps = nullptr;
    CCLabelBMFont* m_state = nullptr;
    float m_refresh = 0.f;
public:
    static HiveInputMonitorOverlay* create() {
        auto ret = new HiveInputMonitorOverlay();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
    bool init() override {
        if (!CCLayer::init()) return false;
        this->setID("hive-input-monitor-overlay"_spr);
        constexpr float w = 184.f, h = 82.f;
        this->setContentSize({w, h});
        this->setAnchorPoint({0.f, 0.f});
        this->setPosition({14.f, 42.f});
        auto panel = CCLayerColor::create(ccc4(10, 17, 28, 245), w, h);
        if (!panel) return false;
        panel->setAnchorPoint({0.f, 0.f});
        panel->setPosition({0.f, 0.f});
        this->addChild(panel);
        auto accent = CCLayerColor::create(ccc4(83, 199, 213, 255), w, 2.f);
        accent->setPosition({0.f, h - 2.f});
        panel->addChild(accent);

        auto title = CCLabelBMFont::create("INPUT MONITOR", "bigFont.fnt");
        if (title) {
            title->setAnchorPoint({0.f, .5f});
            title->setPosition({9.f, 67.f});
            title->setScale(.30f);
            title->setColor(ccc3(125, 216, 226));
            panel->addChild(title);
        }

        m_jumpTile = CCLayerColor::create(ccc4(34, 49, 68, 255), 74.f, 38.f);
        if (!m_jumpTile) return false;
        m_jumpTile->setAnchorPoint({0.f, 0.f});
        m_jumpTile->setPosition({9.f, 10.f});
        panel->addChild(m_jumpTile);

        auto jump = CCLabelBMFont::create("JUMP", "bigFont.fnt");
        if (jump) {
            jump->setPosition({37.f, 29.f});
            jump->setScale(.34f);
            jump->setColor(ccc3(235, 244, 250));
            m_jumpTile->addChild(jump);
        }
        auto binding = CCLabelBMFont::create("SPACE / UP / CLICK", "chatFont.fnt");
        if (binding) {
            binding->setPosition({37.f, 9.f});
            binding->setScale(.25f);
            binding->setColor(ccc3(150, 173, 190));
            m_jumpTile->addChild(binding);
        }

        auto cpsTitle = CCLabelBMFont::create("INPUTS / SEC", "chatFont.fnt");
        if (cpsTitle) {
            cpsTitle->setAnchorPoint({0.f, .5f});
            cpsTitle->setPosition({94.f, 43.f});
            cpsTitle->setScale(.30f);
            cpsTitle->setColor(ccc3(150, 180, 198));
            panel->addChild(cpsTitle);
        }
        m_cps = CCLabelBMFont::create("0 CPS", "bigFont.fnt");
        if (m_cps) {
            m_cps->setAnchorPoint({0.f, .5f});
            m_cps->setPosition({94.f, 25.f});
            m_cps->setScale(.43f);
            m_cps->setColor(ccc3(240, 247, 250));
            panel->addChild(m_cps);
        }
        m_state = CCLabelBMFont::create("RELEASED", "chatFont.fnt");
        if (m_state) {
            m_state->setAnchorPoint({0.f, .5f});
            m_state->setPosition({94.f, 11.f});
            m_state->setScale(.29f);
            m_state->setColor(ccc3(145, 166, 184));
            panel->addChild(m_state);
        }
        this->scheduleUpdate();
        return true;
    }
    void update(float dt) override {
        CCLayer::update(dt);
        m_refresh += dt;
        if (m_refresh < .05f) return;
        m_refresh = 0.f;
        bool held = hive::jumpHeld;
        if (m_jumpTile) {
            m_jumpTile->setColor(held ? ccc3(50, 112, 126) : ccc3(34, 49, 68));
            m_jumpTile->setOpacity(held ? 255 : 225);
        }
        if (m_cps) {
            auto text = fmt::format("{} CPS", hive::getInputCPS());
            m_cps->setString(text.c_str());
        }
        if (m_state) {
            m_state->setString(held ? "PRESSED" : "RELEASED");
            m_state->setColor(held ? ccc3(112, 224, 190) : ccc3(145, 166, 184));
        }
    }
};

void hiveAttachInputMonitor() {
    if (!hive::getBool("input-monitor-enabled", false)) return;
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene || scene->getChildByID("hive-input-monitor-overlay"_spr)) return;
    if (auto overlay = HiveInputMonitorOverlay::create())
        scene->addChild(overlay, 20000);
}

void hiveRemoveInputMonitor() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (scene) {
        if (auto overlay = scene->getChildByID("hive-input-monitor-overlay"_spr))
            overlay->removeFromParentAndCleanup(true);
    }
}

class $modify(HiveInputMonitorPlayLayer, PlayLayer) {
    void onEnter() {
        PlayLayer::onEnter();
        hiveAttachInputMonitor();
    }

    void onExit() {
        hiveRemoveInputMonitor();
        PlayLayer::onExit();
    }
};

class $modify(HiveUtilitiesMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = CCMenu::create();
        auto launch = hive::button("HIVE", this, menu_selector(HiveUtilitiesMenuLayer::onHive));
        if (!menu || !launch) return true;

        menu->addChild(launch);
        menu->setPosition({48.f, 28.f});
        menu->setID("hive-launcher-menu"_spr);
        this->addChild(menu, 100);

        if (hive::getBool("widget-enabled", false)) {
            auto widget = CCLabelBMFont::create("HIVE  /  SESSION ACTIVE", "bigFont.fnt");
            if (widget) {
                widget->setID("hive-session-widget"_spr);
                widget->setScale(.28f);
                widget->setColor(ccc3(125, 215, 225));
                auto size = CCDirector::sharedDirector()->getWinSize();
                widget->setPosition({size.width / 2.f, size.height - 16.f});
                this->addChild(widget, 99);
            }
        }
        return true;
    }

    void addText(CCNode* parent, char const* value, CCPoint position, float scale, ccColor3B color) {
        auto label = CCLabelBMFont::create(value, "bigFont.fnt");
        if (!label) return;
        label->setAnchorPoint({0.f, .5f});
        label->setPosition(position);
        label->setScale(scale);
        label->setColor(color);
        parent->addChild(label);
    }

    void addAction(CCNode* parent, char const* title, char const* subtitle,
                   CCPoint position, SEL_MenuHandler callback) {
        auto button = hive::button(title, this, callback);
        if (!button) return;
        button->setPosition(position);
        parent->addChild(button);

        auto hint = CCLabelBMFont::create(subtitle, "chatFont.fnt");
        if (hint) {
            hint->setAnchorPoint({.5f, 1.f});
            hint->setPosition({position.x, position.y - 15.f});
            hint->setScale(.42f);
            hint->setColor(ccc3(170, 185, 198));
            parent->addChild(hint);
        }
    }

    void onHive(CCObject*) {
        if (auto existing = this->getChildByID("hive-workspace-overlay"_spr)) {
            existing->removeFromParentAndCleanup(true);
            return;
        }

        auto win = CCDirector::sharedDirector()->getWinSize();
        auto overlay = CCLayerColor::create(ccc4(5, 9, 18, 205), win.width, win.height);
        if (!overlay) return;
        overlay->setID("hive-workspace-overlay"_spr);
        overlay->setTouchEnabled(true);

        float panelW = std::min(520.f, win.width - 36.f);
        float panelH = std::min(310.f, win.height - 30.f);
        auto panel = CCLayerColor::create(ccc4(20, 29, 43, 255), panelW, panelH);
        if (!panel) return;
        panel->setPosition({(win.width - panelW) / 2.f, (win.height - panelH) / 2.f});
        overlay->addChild(panel);

        auto top = CCLayerColor::create(ccc4(74, 190, 205, 255), panelW, 3.f);
        top->setAnchorPoint({0.f, 1.f});
        top->setPosition({0.f, panelH});
        panel->addChild(top);

        addText(panel, "HIVE UTILITIES", {18.f, panelH - 23.f}, .62f, ccc3(235, 244, 250));
        addText(panel, "A focused workspace for Geometry Dash", {19.f, panelH - 43.f}, .34f, ccc3(145, 170, 188));

        auto close = hive::button("X", this, menu_selector(HiveUtilitiesMenuLayer::onClose));
        if (close) {
            close->setPosition({panelW - 24.f, panelH - 25.f});
            panel->addChild(close);
        }

        auto sidebar = CCLayerColor::create(ccc4(14, 21, 33, 255), 116.f, panelH - 70.f);
        sidebar->setPosition({0.f, 0.f});
        panel->addChild(sidebar);

        struct Tab { char const* name; SEL_MenuHandler callback; };
        Tab tabs[] = {
            {"OVERVIEW", menu_selector(HiveUtilitiesMenuLayer::onTabDashboard)},
            {"GAMEPLAY", menu_selector(HiveUtilitiesMenuLayer::onTabGameplay)},
            {"CREATOR", menu_selector(HiveUtilitiesMenuLayer::onTabCreator)},
            {"SOCIAL", menu_selector(HiveUtilitiesMenuLayer::onTabSocial)},
            {"EXTENSIONS", menu_selector(HiveUtilitiesMenuLayer::onTabExtensions)},
            {"SETTINGS", menu_selector(HiveUtilitiesMenuLayer::onTabSettings)}
        };
        auto nav = CCMenu::create();
        nav->setPosition({0.f, 0.f});
        for (int i = 0; i < 6; ++i) {
            auto item = hive::button(tabs[i].name, this, tabs[i].callback);
            if (!item) continue;
            item->setPosition({58.f, panelH - 91.f - i * 36.f});
            nav->addChild(item);
        }
        panel->addChild(nav);

        auto content = CCLayerColor::create(ccc4(25, 36, 52, 255), panelW - 116.f, panelH - 70.f);
        content->setPosition({116.f, 0.f});
        content->setID("hive-workspace-content"_spr);
        panel->addChild(content);

        addText(content, "DASHBOARD", {18.f, panelH - 91.f}, .48f, ccc3(120, 210, 220));
        addText(content, "Your session at a glance", {18.f, panelH - 111.f}, .32f, ccc3(160, 180, 196));

        auto card1 = CCLayerColor::create(ccc4(34, 49, 68, 255), 174.f, 62.f);
        card1->setPosition({16.f, panelH - 190.f});
        content->addChild(card1);
        addText(card1, "SESSION GOAL", {10.f, 45.f}, .29f, ccc3(140, 185, 205));
        addText(card1, fmt::format("{} / {}", hive::getInt("goal-progress"), hive::getInt("goal-target", 100)).c_str(),
                {10.f, 20.f}, .42f, ccc3(240, 245, 250));

        auto card2 = CCLayerColor::create(ccc4(34, 49, 68, 255), 174.f, 62.f);
        card2->setPosition({202.f, panelH - 190.f});
        content->addChild(card2);
        addText(card2, "INPUT EVENTS", {10.f, 45.f}, .29f, ccc3(140, 185, 205));
        addText(card2, fmt::format("{}  /  {}", hive::inputPresses, hive::inputReleases).c_str(),
                {10.f, 20.f}, .42f, ccc3(240, 245, 250));

        addText(content, "QUICK ACCESS", {18.f, panelH - 214.f}, .35f, ccc3(150, 185, 200));
        auto actions = CCMenu::create();
        actions->setPosition({0.f, 0.f});
        auto goal = hive::button("SESSION GOALS", this, menu_selector(HiveUtilitiesMenuLayer::onGoals));
        auto monitor = hive::button("INPUT MONITOR", this, menu_selector(HiveUtilitiesMenuLayer::onInputMonitor));
        auto notes = hive::button("BUILD NOTES", this, menu_selector(HiveUtilitiesMenuLayer::onBuildNotes));
        // These controls were previously created but never inserted into the menu.
        // As a result, Input Monitor could not actually be enabled from the UI.
        if (goal) {
            goal->setPosition({105.f, 91.f});
            actions->addChild(goal);
        }
        if (monitor) {
            monitor->setPosition({295.f, 91.f});
            actions->addChild(monitor);
        }
        if (notes) {
            notes->setPosition({200.f, 48.f});
            actions->addChild(notes);
        }
        content->addChild(actions);

        auto footer = CCLabelBMFont::create("HIVE 2.0   /   LOCAL WORKSPACE", "chatFont.fnt");
        if (footer) {
            footer->setAnchorPoint({0.f, .5f});
            footer->setPosition({18.f, 13.f});
            footer->setScale(.38f);
            footer->setColor(ccc3(110, 145, 165));
            panel->addChild(footer);
        }

        auto closeMenu = CCMenu::create();
        auto closeBg = hive::button("CLOSE", this, menu_selector(HiveUtilitiesMenuLayer::onClose));
        if (closeBg) {
            closeBg->setPosition({panelW - 50.f, 13.f});
            closeMenu->addChild(closeBg);
        }
        closeMenu->setPosition({0.f, 0.f});
        panel->addChild(closeMenu);
        this->addChild(overlay, 1000);
    }

    void showSection(char const* title, char const* description, char const* feature1,
                     SEL_MenuHandler action1, char const* feature2, SEL_MenuHandler action2) {
        hive::alert(title, fmt::format("{}\n\n{}\n{}", description, feature1, feature2));
    }

    void onTabDashboard(CCObject*) { hive::alert("Dashboard", "Session summary, recent activity and quick access."); }
    void onTabGameplay(CCObject*) { hive::alert("Gameplay", "Session Goals and Input Monitor are available from the dashboard."); }
    void onTabCreator(CCObject*) { hive::alert("Creator", "Build Notes are available. Trigger Organizer awaits verified editor traversal."); }
    void onTabSocial(CCObject*) { onNotifications(nullptr); }
    void onTabExtensions(CCObject*) { onExtensions(nullptr); }
    void onTabSettings(CCObject*) { onSettings(nullptr); }

    void onClose(CCObject*) {
        if (auto overlay = this->getChildByID("hive-workspace-overlay"_spr))
            overlay->removeFromParentAndCleanup(true);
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
        bool enabled = !hive::getBool("input-monitor-enabled", false);
        hive::setBool("input-monitor-enabled", enabled);
        hive::alert("Input Monitor", enabled
            ? "Enabled. Start or resume a level to show the compact gameplay keystrokes HUD."
            : "Disabled. The Input Monitor HUD will stay hidden.");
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
        if (hive::getBool("input-monitor-enabled", false)) {
            hive::registerInput(true, button);
            hive::setInt("goal-progress", hive::getInt("goal-progress") + 1);
        }
        return result;
    }

    bool releaseButton(PlayerButton button) {
        bool result = PlayerObject::releaseButton(button);
        if (hive::getBool("input-monitor-enabled", false))
            hive::registerInput(false, button);
        return result;
    }
};
