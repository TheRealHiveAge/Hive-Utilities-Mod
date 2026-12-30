#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "ModernUI.hpp"
#include "InputMonitor.hpp"
#include "GameplayTools.hpp"
#include "CreatorNotes.hpp"
#include "FeatureSuite.hpp"
#include "SessionTools.hpp"
#include "ProgressTools.hpp"
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>

#include <algorithm>
#include <array>
#include <string>

using namespace geode::prelude;

namespace hive {
    constexpr char const* goalTargetKey = "hive-v4.session-goal.target";
    constexpr char const* goalProgressKey = "hive-v4.session-goal.progress";
    constexpr char const* themeKey = "hive-v4.theme";
    constexpr char const* profileKey = "hive-v4.profile";
    constexpr char const* notesCountKey = "hive-v4.build-notes.count";
    constexpr char const* notesLastKey = "hive-v4.build-notes.last";
    constexpr char const* modulesEnabledKey = "hive-v4.modules.enabled";
    constexpr char const* notificationsCountKey = "hive-v4.notifications.count";
    constexpr char const* notificationsLastKey = "hive-v4.notifications.last";

    int readInt(char const* key, int fallback = 0) {
        return Mod::get()->getSavedValue<int>(key, fallback);
    }
    void saveInt(char const* key, int value) {
        Mod::get()->setSavedValue<int>(key, value);
    }
    bool readBool(char const* key, bool fallback) {
        return Mod::get()->getSavedValue<bool>(key, fallback);
    }
    void saveBool(char const* key, bool value) {
        Mod::get()->setSavedValue<bool>(key, value);
    }
    std::string readString(char const* key, std::string fallback = {}) {
        return Mod::get()->getSavedValue<std::string>(key, fallback);
    }
    void saveString(char const* key, std::string const& value) {
        Mod::get()->setSavedValue<std::string>(key, value);
    }
    void notify(std::string const& title, std::string const& message) {
        saveInt(notificationsCountKey, readInt(notificationsCountKey) + 1);
        saveString(notificationsLastKey, title + ": " + message);
        log::info("{}: {}", title, message);
    }
}

using namespace hive;

class HiveWorkspace final : public hive::ui::Window {
    CCLayerColor* m_page = nullptr;
    int m_pageIndex = 0;
    float m_popupWidth = 0.f;
    float m_popupHeight = 0.f;
    float m_sidebarWidth = 194.f;
    float m_contentX = 218.f;
    float m_contentWidth = 0.f;
    float m_contentHeight = 0.f;

    void title(std::string const& heading, std::string const& subtitle) {
        hive::ui::label(m_page, heading, {26.f, m_contentHeight - 36.f},
            22.f, ccc3(245, 248, 255), {0.f, .5f}, m_contentWidth - 52.f);
        hive::ui::label(m_page, subtitle, {27.f, m_contentHeight - 66.f},
            11.f, ccc3(145, 160, 182), {0.f, .5f}, m_contentWidth - 54.f);
    }

    void card(
        CCNode* parent, CCPoint center, CCSize size,
        std::string const& eyebrow, std::string const& value,
        std::string const& detail, bool highlight = false
    ) {
        auto node = hive::ui::panel(parent, size, center,
            highlight ? ccc4(39, 39, 68, 255) : hive::ui::colors::card);
        if (!node) return;

        hive::ui::label(node, eyebrow, {15.f, size.height - 19.f},
            10.f, ccc3(154, 169, 193), {0.f, .5f}, size.width - 30.f);
        hive::ui::label(node, value, {15.f, size.height * .51f},
            22.f, highlight ? ccc3(190, 177, 255) : ccc3(245, 248, 255),
            {0.f, .5f}, size.width - 30.f);
        hive::ui::label(node, detail, {15.f, 16.f},
            10.f, ccc3(143, 158, 180), {0.f, .5f}, size.width - 30.f);

        node->setScale(.96f);
        node->runAction(CCEaseSineOut::create(CCScaleTo::create(.22f, 1.f)));
    }

    void pageButton(
        std::string const& text,
        CCPoint center,
        geode::Button::ButtonCallback callback,
        bool primary = false,
        float width = 174.f
    ) {
        hive::ui::button(m_page, text, {width, 38.f}, center,
            std::move(callback), primary);
    }

    void changePage(int index) {
        m_pageIndex = std::clamp(index, 0, 7);
        if (m_page) {
            m_page->removeFromParentAndCleanup(true);
            m_page = nullptr;
        }

        m_page = CCLayerColor::create(ccc4(0, 0, 0, 0), m_contentWidth, m_contentHeight);
        if (!m_page) return;
        m_page->setContentSize({m_contentWidth, m_contentHeight});
        m_page->ignoreAnchorPointForPosition(false);
        m_page->setAnchorPoint({0.f, 0.f});
        m_page->setPosition({m_contentX, 0.f});
        m_mainLayer->addChild(m_page, 5);
        m_page->setOpacity(0);
        m_page->setPositionY(-8.f);
        m_page->runAction(CCSpawn::create(
            CCFadeIn::create(.18f),
            CCEaseSineOut::create(CCMoveTo::create(.22f, {m_contentX, 0.f})),
            nullptr
        ));

        switch (m_pageIndex) {
            case 0: buildDashboard(); break;
            case 1: buildGameplay(); break;
            case 2: buildCreator(); break;
            case 3: buildSocial(); break;
            case 4: buildModules(); break;
            case 5: buildSettings(); break;
            case 6: buildAnalytics(); break;
            case 7: buildFeatures(); break;
        }
    }

    void buildSidebar() {
        auto sidebar = hive::ui::panel(m_mainLayer,
            {m_sidebarWidth, m_contentHeight - 22.f},
            {m_sidebarWidth * .5f + 12.f, m_contentHeight * .5f},
            hive::ui::colors::raised);
        if (!sidebar) return;

        hive::ui::label(sidebar, "HIVE", {19.f, m_contentHeight - 54.f},
            24.f, ccc3(246, 248, 255));
        hive::ui::label(sidebar, "UTILITIES / V3", {20.f, m_contentHeight - 77.f},
            9.f, ccc3(144, 160, 186));

        auto accentBar = CCLayerColor::create(hive::ui::accent(), 35.f, 3.f);
        if (accentBar) {
            accentBar->ignoreAnchorPointForPosition(false);
            accentBar->setAnchorPoint({0.f, .5f});
            accentBar->setPosition({20.f, m_contentHeight - 96.f});
            sidebar->addChild(accentBar);
        }

        struct NavItem { const char* text; int index; };
        static constexpr NavItem items[] = {
            {"OVERVIEW", 0}, {"GAMEPLAY", 1}, {"CREATOR", 2}, {"SOCIAL", 3},
            {"MODULES", 4}, {"SETTINGS", 5}, {"ANALYTICS", 6}, {"FEATURE LIBRARY", 7}
        };

        float y = m_contentHeight - 132.f;
        for (auto const& item : items) {
            const int page = item.index;
            const bool selected = page == m_pageIndex;
            auto nav = hive::ui::button(sidebar, item.text,
                {m_sidebarWidth - 28.f, 34.f}, {m_sidebarWidth * .5f, y},
                [this, page](geode::Button*) { changePage(page); },
                selected, true);
            if (nav) nav->setTouchMultiplier(1.08f);
            y -= 40.f;
        }

        hive::ui::label(sidebar, "LOCAL WORKSPACE", {20.f, 28.f},
            9.f, ccc3(114, 132, 159));
        hive::ui::label(sidebar,
            readString(themeKey, "Obsidian") + "  •  " +
                readString(profileKey, "Default"),
            {20.f, 13.f}, 9.f, ccc3(183, 194, 213), {0.f, .5f},
            m_sidebarWidth - 36.f);
    }

    void buildDashboard() {
        title("Overview", "Your Geometry Dash session, without the Geometry Dash UI.");
        const float gap = 14.f;
        const float width = (m_contentWidth - 66.f) * .5f;
        const float top = m_contentHeight - 154.f;
        card(m_page, {26.f + width * .5f, top}, {width, 98.f},
            "SESSION GOAL",
            fmt::format("{}/{}", readInt(goalProgressKey), readInt(goalTargetKey, 100)),
            "jump inputs registered", true);
        card(m_page, {40.f + width * 1.5f, top}, {width, 98.f},
            "INPUT EVENTS", fmt::format("{}", hive::input::pressCount()),
            "registered during this attempt");

        hive::ui::label(m_page, "QUICK ACTIONS",
            {27.f, m_contentHeight - 236.f}, 11.f, ccc3(169, 183, 205));
        const float rowY = m_contentHeight - 282.f;
        pageButton("INPUT MONITOR", {m_contentWidth * .29f, rowY},
            [](geode::Button*) {
                const bool enabled = !hive::input::isEnabled();
                hive::input::setEnabled(enabled);
                hive::notify("Input Monitor", enabled ? "Enabled." : "Disabled.");
            }, true);
        pageButton("GOAL CENTER", {m_contentWidth * .70f, rowY},
            [](geode::Button*) { hive::session::openGoalManager(); });
        pageButton("PERFORMANCE HUD", {m_contentWidth * .29f, rowY - 52.f},
            [this](geode::Button*) { togglePerformance(); });
        pageButton("CREATOR NOTES", {m_contentWidth * .70f, rowY - 52.f},
            [](geode::Button*) { hive::creator::openEditor(); });
        pageButton("ATTEMPT ANALYZER", {m_contentWidth * .29f, rowY - 104.f},
            [](geode::Button*) { hive::session::openAttemptAnalyzer(); }, false, 184.f);
        pageButton("FEATURE SUITE", {m_contentWidth * .70f, rowY - 104.f},
            [](geode::Button*) { hive::features::open(); }, false, 184.f);
        pageButton("SAVE PROGRESS BOOKMARK", {m_contentWidth * .29f, rowY - 156.f},
            [](geode::Button*) {
                const bool saved = hive::progress::saveBookmark();
                hive::notify("Progress bookmark",
                    saved ? "Current progress saved." : "No new progress point to save.");
            }, false, 184.f);
        pageButton("VIEW PROGRESS BOOKMARKS", {m_contentWidth * .70f, rowY - 156.f},
            [](geode::Button*) { hive::progress::openBookmarks(); }, false, 184.f);
        pageButton("RHYTHM ANALYZER", {m_contentWidth * .29f, rowY - 208.f},
            [](geode::Button*) { hive::input::openRhythmAnalyzer(); }, false, 184.f);
        pageButton("HOLD ANALYZER", {m_contentWidth * .70f, rowY - 208.f},
            [](geode::Button*) { hive::input::openHoldAnalyzer(); }, true, 184.f);

        hive::ui::label(m_page,
            "A focused desktop-style control center for your sessions and editor work.",
            {27.f, 36.f}, 11.f, ccc3(132, 149, 174), {0.f, .5f},
            m_contentWidth - 54.f);
    }

    void buildGameplay() {
        const auto stats = hive::attempts::currentStats();
        const bool hasLevel = stats.levelId != 0;
        title("Gameplay", "Live performance, input activity and attempt analysis.");

        const float gap = 12.f;
        const float width = (m_contentWidth - 66.f) * .5f;
        const float top = m_contentHeight - 148.f;
        card(m_page, {26.f + width * .5f, top}, {width, 76.f},
            "ATTEMPTS", hasLevel ? fmt::format("{}", stats.attempts) : "--",
            hasLevel ? "tracked for current level" : "play a level to begin");
        card(m_page, {40.f + width * 1.5f, top}, {width, 76.f},
            "BEST PROGRESS", hasLevel ? fmt::format("{}%", stats.bestProgress) : "--",
            "highest recorded outcome");
        card(m_page, {26.f + width * .5f, top - 89.f}, {width, 76.f},
            "AVERAGE PROGRESS", hasLevel ? fmt::format("{}%", stats.averageProgress) : "--",
            "average of recorded outcomes");
        card(m_page, {40.f + width * 1.5f, top - 89.f}, {width, 76.f},
            "DEATHS", hasLevel ? fmt::format("{}", stats.deaths) : "--",
            "recorded failed runs");

        pageButton("ATTEMPT ANALYZER", {m_contentWidth * .27f, 158.f},
            [](geode::Button*) { hive::session::openAttemptAnalyzer(); }, false, 182.f);
        pageButton("FRAME TIME ANALYZER", {m_contentWidth * .72f, 158.f},
            [](geode::Button*) { hive::performance::openFrameAnalyzer(); }, true, 182.f);
        pageButton("INPUT RHYTHM ANALYZER", {m_contentWidth * .27f, 116.f},
            [](geode::Button*) { hive::input::openRhythmAnalyzer(); }, false, 182.f);
        pageButton("INPUT HOLD ANALYZER", {m_contentWidth * .72f, 116.f},
            [](geode::Button*) { hive::input::openHoldAnalyzer(); }, true, 182.f);
        const float y = 78.f;
        pageButton(hive::input::isEnabled() ? "INPUT MONITOR ON" : "INPUT MONITOR OFF",
            {m_contentWidth * .27f, y},
            [](geode::Button*) {
                const bool enabled = !hive::input::isEnabled();
                hive::input::setEnabled(enabled);
                hive::notify("Input Monitor", enabled ? "Enabled." : "Disabled.");
            }, true, 182.f);
        pageButton(hive::performance::isEnabled() ? "FPS MONITOR ON" : "FPS MONITOR OFF",
            {m_contentWidth * .72f, y},
            [this](geode::Button*) { togglePerformance(); }, false, 182.f);
        pageButton("INPUT HISTORY", {m_contentWidth * .27f, 32.f},
            [](geode::Button*) { hive::input::openHistory(); }, false, 182.f);
        pageButton("INPUT BREAKDOWN", {m_contentWidth * .72f, 32.f},
            [](geode::Button*) { hive::input::openBreakdownAnalyzer(); }, true, 182.f);
    }

    void buildCreator() {
        title("Creator workspace", "Level notes, task tracking and checkpoints.");
        const int levelId = hive::creator::currentLevelId();
        const auto name = hive::creator::currentLevelName();
        const float width = m_contentWidth - 54.f;
        card(m_page, {m_contentWidth * .5f, m_contentHeight - 154.f},
            {width, 112.f}, "ACTIVE LEVEL",
            levelId == 0 ? "No level selected" : name,
            fmt::format("{} tasks  /  {} checkpoints  /  {} changes",
                hive::creator::taskCount(), hive::creator::checkpointCount(),
                hive::creator::historyCount()), true);
        pageButton("OPEN CREATOR NOTES", {m_contentWidth * .5f, 145.f},
            [](geode::Button*) { hive::creator::openEditor(); }, true, 230.f);
        pageButton("SAVE WORKSPACE CHECKPOINT", {m_contentWidth * .5f, 92.f},
            [this](geode::Button*) {
                const auto key = fmt::format("hive-v4.build-notes.count");
                const int count = readInt(key.c_str()) + 1;
                saveInt(key.c_str(), count);
                saveString("hive-v4.build-notes.last",
                    fmt::format("Checkpoint {} saved locally", count));
                notify("Creator workspace", "Checkpoint saved.");
            }, false, 230.f);
        hive::ui::label(m_page,
            "Creator Notes are stored per level on this device.",
            {27.f, 42.f}, 11.f, ccc3(140, 156, 180));
    }

    void buildSocial() {
        title("Social", "Local activity feed and connection status.");
        const int events = readInt(notificationsCountKey);
        card(m_page, {m_contentWidth * .5f, m_contentHeight - 150.f},
            {m_contentWidth - 54.f, 106.f}, "LOCAL EVENTS",
            fmt::format("{} EVENTS", events),
            readString(notificationsLastKey, "No notifications recorded yet."), true);
        hive::ui::label(m_page,
            "Online friends, chat and cloud sync are not configured in this build.",
            {27.f, 104.f}, 11.f, ccc3(147, 163, 187), {0.f, .5f},
            m_contentWidth - 54.f);
        pageButton("CLEAR LOCAL ACTIVITY", {m_contentWidth * .5f, 55.f},
            [this](geode::Button*) {
                saveInt(notificationsCountKey, 0);
                saveString(notificationsLastKey, "");
                notify("Social", "Local activity cleared.");
                changePage(m_pageIndex);
            }, false, 220.f);
    }

    void buildModules() {
        title("Modules", "Control local features and inspect integration availability.");
        const bool enabled = readBool(modulesEnabledKey, true);
        card(m_page, {m_contentWidth * .5f, m_contentHeight - 148.f},
            {m_contentWidth - 54.f, 98.f}, "HIVE CORE",
            enabled ? "ENABLED" : "DISABLED",
            "Master switch for local Hive Utilities modules", enabled);
        pageButton(enabled ? "DISABLE ALL MODULES" : "ENABLE ALL MODULES",
            {m_contentWidth * .5f, 176.f},
            [this](geode::Button*) {
                const bool next = !readBool(modulesEnabledKey, true);
                saveBool(modulesEnabledKey, next);
                notify("Hive modules", next ? "Enabled." : "Disabled.");
                changePage(m_pageIndex);
            }, true, 240.f);
        card(m_page, {m_contentWidth * .5f, 84.f},
            {m_contentWidth - 54.f, 78.f}, "HIVE CLOUD",
            "NOT CONNECTED",
            "No remote backend is configured.");
    }

    void buildSettings() {
        title("Settings", "Personalize the workspace appearance and defaults.");
        const auto theme = readString(themeKey, "Obsidian");
        const auto profile = readString(profileKey, "Default");
        card(m_page, {m_contentWidth * .5f, m_contentHeight - 132.f},
            {m_contentWidth - 54.f, 84.f}, "ACTIVE THEME", theme,
            "Obsidian: violet / Arctic: cyan", true);
        pageButton("SWITCH THEME", {m_contentWidth * .5f, 214.f},
            [this](geode::Button*) {
                const bool arctic = readString(themeKey, "Obsidian") != "Arctic";
                saveString(themeKey, arctic ? "Arctic" : "Obsidian");
                notify("Appearance", arctic ? "Arctic theme selected." : "Obsidian theme selected.");
                changePage(m_pageIndex);
            }, true, 210.f);

        card(m_page, {m_contentWidth * .5f, 128.f},
            {m_contentWidth - 54.f, 66.f}, "WORKSPACE PROFILE", profile,
            "Default / Creator / Practice");
        pageButton("CYCLE PROFILE", {m_contentWidth * .5f, 72.f},
            [this](geode::Button*) {
                const auto current = readString(profileKey, "Default");
                const auto next = current == "Default" ? "Creator"
                    : current == "Creator" ? "Practice" : "Default";
                saveString(profileKey, next);
                notify("Profile", std::string("Profile set to ") + next + ".");
                changePage(m_pageIndex);
            }, false, 210.f);
    }

    void buildAnalytics() {
        const auto stats = hive::attempts::currentStats();
        title("Analytics", "Long-term input metrics and per-level performance.");
        const float width = (m_contentWidth - 66.f) * .5f;
        const float top = m_contentHeight - 145.f;
        card(m_page, {26.f + width * .5f, top}, {width, 82.f},
            "LIFETIME INPUTS", fmt::format("{}", hive::input::lifetimePressCount()),
            "saved on this device");
        card(m_page, {40.f + width * 1.5f, top}, {width, 82.f},
            "PERSONAL CPS BEST", fmt::format("{}", hive::input::bestCps()),
            "highest one-second rate", true);
        card(m_page, {26.f + width * .5f, top - 96.f}, {width, 82.f},
            "CURRENT CPS", fmt::format("{}", hive::input::currentCps()),
            "rolling one-second window");
        card(m_page, {40.f + width * 1.5f, top - 96.f}, {width, 82.f},
            "LEVEL COMPLETIONS", fmt::format("{}", stats.completions),
            "for the last selected level");
        pageButton(hive::session::milestoneAlertsEnabled() ? "MILESTONE ALERTS ON" : "MILESTONE ALERTS OFF",
            {m_contentWidth * .30f, 50.f},
            [this](geode::Button*) {
                const bool next = !hive::session::milestoneAlertsEnabled();
                hive::session::setMilestoneAlertsEnabled(next);
                notify("Milestone alerts", next ? "Enabled." : "Disabled.");
                changePage(m_pageIndex);
            }, false, 190.f);
        pageButton("ATTEMPT ANALYZER", {m_contentWidth * .70f, 50.f},
            [](geode::Button*) { hive::session::openAttemptAnalyzer(); }, false, 190.f);
        pageButton("RESET INPUT STATISTICS", {m_contentWidth * .30f, 16.f},
            [this](geode::Button*) {
                hive::input::resetLifetimeStats();
                saveInt(goalProgressKey, 0);
                notify("Analytics", "Saved input totals and goal progress reset.");
                changePage(m_pageIndex);
            }, false, 190.f);
        pageButton("EXPORT CSV REPORT", {m_contentWidth * .70f, 16.f},
            [](geode::Button*) {
                const auto path = hive::progress::exportReport();
                hive::notify("Session report", path.empty()
                    ? "Export failed. Check the Geode log."
                    : fmt::format("Saved to {}", path));
            }, true, 190.f);
    }

    void buildFeatures() {
        title("Feature library", "One organized place for all 100 live insights.");
        card(m_page, {m_contentWidth * .5f, m_contentHeight - 142.f},
            {m_contentWidth - 54.f, 98.f}, "FEATURE SUITE",
            "100 INSIGHTS",
            "Session / Performance / Input / Attempts / Creator / System", true);
        pageButton("OPEN FEATURE SUITE", {m_contentWidth * .5f, 188.f},
            [](geode::Button*) { hive::features::open(); }, true, 240.f);
        pageButton(hive::features::sessionHudEnabled() ? "SESSION HUD: ON" : "SESSION HUD: OFF",
            {m_contentWidth * .5f, 130.f},
            [this](geode::Button*) {
                const bool next = !hive::features::sessionHudEnabled();
                hive::features::setSessionHudEnabled(next);
                notify("Session HUD", next ? "Enabled." : "Disabled.");
                changePage(m_pageIndex);
            }, false, 240.f);
        pageButton("INPUT EVENT HISTORY", {m_contentWidth * .5f, 72.f},
            [](geode::Button*) { hive::input::openHistory(); }, false, 240.f);
    }

    void cycleGoal() {
        const int current = hive::readInt(hive::goalTargetKey, 100);
        const int next = current == 100 ? 250 : current == 250 ? 500 : 100;
        hive::saveInt(hive::goalTargetKey, next);
        hive::saveInt(hive::goalProgressKey, 0);
        notify("Session Goals", fmt::format("Goal set to {} jump inputs.", next));
        changePage(m_pageIndex);
    }

    void togglePerformance() {
        const bool next = !hive::performance::isEnabled();
        hive::performance::setEnabled(next);
        notify("Performance Monitor", next ? "Enabled." : "Disabled.");
        changePage(m_pageIndex);
    }

public:
    static HiveWorkspace* create() {
        auto node = new HiveWorkspace();
        if (node && node->initWorkspace()) {
            node->autorelease();
            return node;
        }
        CC_SAFE_DELETE(node);
        return nullptr;
    }

    bool initWorkspace() {
        const auto screen = CCDirector::sharedDirector()->getWinSize();
        const float safeWidth = std::max(320.f, screen.width - 32.f);
        const float safeHeight = std::max(260.f, screen.height - 32.f);
        const float width = std::min(1120.f, safeWidth * .96f);
        const float height = std::min(680.f, safeHeight * .96f);
        if (!Window::init(width, height)) return false;

        m_popupWidth = width;
        m_popupHeight = height;
        m_sidebarWidth = std::clamp(width * .205f, 164.f, 218.f);
        m_contentX = m_sidebarWidth + 28.f;
        m_contentWidth = std::max(180.f, width - m_contentX - 24.f);
        m_contentHeight = std::max(160.f, height - 66.f);
        setTitle("HIVE UTILITIES");
        buildSidebar();
        changePage(0);
        return true;
    }
};

class $modify(HiveUtilitiesMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto button = hive::ui::button(this, "HIVE", {92.f, 42.f}, {78.f, 42.f},
            [](geode::Button*) {
                if (auto popup = HiveWorkspace::create()) {
                    popup->setID("hive-utilities-workspace"_spr);
                    popup->show();
                }
            }, true);
        if (button) {
            button->setID("hive-utilities-launcher"_spr);
            button->setZOrder(9000);
        }
        return true;
    }
};


$on_game(Loaded) {
    listenForKeybindSettingPresses("open-workspace",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) return;
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            if (!scene) return;
            if (auto existing = scene->getChildByID("hive-utilities-workspace"_spr)) {
                static_cast<hive::ui::Window*>(existing)->close();
                return;
            }
            if (auto popup = HiveWorkspace::create()) {
                popup->setID("hive-utilities-workspace"_spr);
                popup->show();
            }
        });

    listenForKeybindSettingPresses("toggle-input-monitor",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::input::setEnabled(!hive::input::isEnabled());
        });

    listenForKeybindSettingPresses("toggle-performance-hud",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::performance::setEnabled(!hive::performance::isEnabled());
        });

    listenForKeybindSettingPresses("toggle-session-hud",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) {
                hive::features::setSessionHudEnabled(!hive::features::sessionHudEnabled());
            }
        });

    listenForKeybindSettingPresses("open-creator-notes",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::creator::openEditor();
        });

    listenForKeybindSettingPresses("open-attempt-analyzer",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::session::openAttemptAnalyzer();
        });

    listenForKeybindSettingPresses("open-goal-center",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::session::openGoalManager();
        });

    listenForKeybindSettingPresses("open-rhythm-analyzer",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::input::openRhythmAnalyzer();
        });

    listenForKeybindSettingPresses("open-hold-analyzer",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::input::openHoldAnalyzer();
        });

    listenForKeybindSettingPresses("open-frame-analyzer",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::performance::openFrameAnalyzer();
        });

    listenForKeybindSettingPresses("open-input-breakdown",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::input::openBreakdownAnalyzer();
        });
}
