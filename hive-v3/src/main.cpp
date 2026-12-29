#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "InputMonitor.hpp"
#include "GameplayTools.hpp"
#include "CreatorNotes.hpp"
#include "FeatureSuite.hpp"

#include <algorithm>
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

    bool arcticTheme() {
        return readString(themeKey, "Obsidian") == "Arctic";
    }

    char const* mainButtonTexture() {
        return arcticTheme() ? "GJ_button_02.png" : "GJ_button_01.png";
    }

    char const* actionButtonTexture() {
        return arcticTheme() ? "GJ_button_04.png" : "GJ_button_02.png";
    }

    void notify(std::string const& title, std::string const& message) {
        saveInt(notificationsCountKey, readInt(notificationsCountKey) + 1);
        saveString(notificationsLastKey, title + ": " + message);
        log::info("{}: {}", title, message);

        if (auto alert = FLAlertLayer::create(title.c_str(), message, "OK")) {
            alert->show();
        }
    }

    CCLabelBMFont* createLabel(
        CCNode* parent,
        std::string const& text,
        CCPoint position,
        float scale,
        ccColor3B color,
        char const* font = "bigFont.fnt",
        float maxWidth = 0.f
    ) {
        if (!parent || text.empty()) return nullptr;
        auto result = CCLabelBMFont::create(text.c_str(), font);
        if (!result) return nullptr;
        if (maxWidth > 0.f && result->getContentSize().width > 0.f) {
            scale = std::min(scale, maxWidth / result->getContentSize().width);
        }
        result->setAnchorPoint({0.f, .5f});
        result->setPosition(position);
        result->setScale(scale);
        result->setColor(color);
        parent->addChild(result);
        return result;
    }

    CCMenuItemSpriteExtra* createButton(
        std::string const& text,
        CCObject* target,
        SEL_MenuHandler selector,
        float scale = .66f,
        bool action = false
    ) {
        auto sprite = ButtonSprite::create(
            text.c_str(),
            "goldFont.fnt",
            action ? actionButtonTexture() : mainButtonTexture(),
            scale
        );
        if (!sprite) return nullptr;
        return CCMenuItemSpriteExtra::create(sprite, target, selector);
    }

    void addButton(
        CCMenu* menu,
        std::string const& text,
        CCObject* target,
        SEL_MenuHandler selector,
        CCPoint position,
        float scale = .66f,
        bool action = false
    ) {
        if (!menu) return;
        auto item = createButton(text, target, selector, scale, action);
        if (!item) return;
        item->setPosition(position);
        menu->addChild(item);
    }

    CCScale9Sprite* createPanel(CCSize size, GLubyte opacity = 220) {
        auto panel = CCScale9Sprite::create("square02b_small.png");
        if (!panel) return nullptr;
        panel->setContentSize(size);
        panel->setOpacity(0);
        static_cast<void>(opacity);
        return panel;
    }

    char const* hudCornerName(int corner) {
        switch (corner) {
            case 1: return "Top right";
            case 2: return "Bottom left";
            case 3: return "Bottom right";
            default: return "Top left";
        }
    }
}

class HiveWorkspace final : public Popup {
    CCNode* m_page = nullptr;
    int m_pageIndex = 0;
    float m_popupWidth = 620.f;
    float m_popupHeight = 420.f;
    float m_sidebarWidth = 138.f;
    float m_pageX = 168.f;
    float m_pageY = 24.f;
    float m_pageWidth = 430.f;
    float m_pageHeight = 372.f;
    float m_sidebarCenterX = 87.f;

    void pageTitle(std::string const& title, std::string const& subtitle) {
        hive::createLabel(m_page, title, {18.f, m_pageHeight - 30.f}, .78f,
            ccc3(255, 255, 255), "goldFont.fnt", m_pageWidth - 36.f);
        hive::createLabel(m_page, subtitle, {19.f, m_pageHeight - 58.f}, .43f,
            ccc3(225, 225, 225), "chatFont.fnt", m_pageWidth - 38.f);
    }

    void addCard(
        CCNode* parent,
        CCPoint position,
        CCSize size,
        std::string const& heading,
        std::string const& value,
        std::string const& detail = {}
    ) {
        auto card = hive::createPanel(size, 225);
        if (!card) return;
        card->setPosition(position);
        parent->addChild(card);

        hive::createLabel(card, heading, {12.f, size.height - 18.f}, .43f,
            ccc3(255, 225, 110), "goldFont.fnt", size.width - 24.f);
        hive::createLabel(card, value, {12.f, size.height * .52f}, .72f,
            ccc3(255, 255, 255), "bigFont.fnt", size.width - 24.f);

        if (!detail.empty()) {
            hive::createLabel(card, detail, {12.f, 14.f}, .38f,
                ccc3(232, 232, 232), "chatFont.fnt", size.width - 24.f);
        }
    }

    void pageButton(
        std::string const& text,
        SEL_MenuHandler selector,
        CCPoint position,
        float scale = .66f
    ) {
        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setPosition({0.f, 0.f});
        hive::addButton(menu, text, this, selector, position, scale, true);
        m_page->addChild(menu);
    }

    void calculateLayout() {
        auto size = m_mainLayer->getContentSize();
        m_popupWidth = size.width;
        m_popupHeight = size.height;

        m_sidebarWidth = std::clamp(m_popupWidth * .235f, 112.f, 164.f);
        m_pageX = 18.f + m_sidebarWidth + 12.f;
        m_pageY = 24.f;
        m_pageWidth = std::max(220.f, m_popupWidth - m_pageX - 18.f);
        m_pageHeight = std::max(260.f, m_popupHeight - 48.f);
        m_sidebarCenterX = 18.f + m_sidebarWidth * .5f;
    }

    void replacePage(int index) {
        m_pageIndex = index;

        if (m_page) {
            m_page->removeFromParentAndCleanup(true);
            m_page = nullptr;
        }

        m_page = CCNode::create();
        if (!m_page) return;
        m_page->setContentSize({m_pageWidth, m_pageHeight});
        m_page->setAnchorPoint({0.f, 0.f});
        m_page->setPosition({m_pageX, m_pageY});
        m_mainLayer->addChild(m_page, 2);

        switch (index) {
            case 0: buildDashboard(); break;
            case 1: buildGameplay(); break;
            case 2: buildCreator(); break;
            case 3: buildSocial(); break;
            case 4: buildExtensions(); break;
            case 5: buildSettings(); break;
            case 6: buildStats(); break;
            case 7: buildFeatureSuite(); break;
            default: buildDashboard(); break;
        }
    }

    void buildSidebar() {
        const float sideHeight = m_popupHeight - 60.f;
        auto side = hive::createPanel({m_sidebarWidth, sideHeight}, 240);
        if (!side) return;
        side->setPosition({m_sidebarCenterX, m_popupHeight * .5f});
        m_mainLayer->addChild(side, 1);

        hive::createLabel(side, "HIVE", {m_sidebarWidth * .5f - 23.f, sideHeight - 31.f}, .72f,
            ccc3(255, 255, 255), "goldFont.fnt");
        hive::createLabel(side, "UTILITIES", {m_sidebarWidth * .5f - 27.f, sideHeight - 54.f}, .39f,
            ccc3(220, 220, 220), "chatFont.fnt");

        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setPosition({0.f, 0.f});

        struct Tab {
            char const* title;
            SEL_MenuHandler callback;
        };
        Tab tabs[] = {
            {"DASHBOARD", menu_selector(HiveWorkspace::navDashboard)},
            {"GAMEPLAY", menu_selector(HiveWorkspace::navGameplay)},
            {"CREATOR", menu_selector(HiveWorkspace::navCreator)},
            {"SOCIAL", menu_selector(HiveWorkspace::navSocial)},
            {"MODULES", menu_selector(HiveWorkspace::navExtensions)},
            {"SETTINGS", menu_selector(HiveWorkspace::navSettings)},
            {"STATISTICS", menu_selector(HiveWorkspace::navStats)},
            {"FEATURES", menu_selector(HiveWorkspace::navFeatureSuite)}
        };

        const float step = std::max(28.f, (sideHeight - 112.f) / 7.f);
        const float bottom = (m_popupHeight - sideHeight) * .5f + 45.f;
        for (int i = 0; i < 8; ++i) {
            auto item = hive::createButton(tabs[i].title, this, tabs[i].callback, .54f);
            if (!item) continue;
            item->setPosition({m_sidebarCenterX, bottom + static_cast<float>(7 - i) * step});
            item->setTag(i);
            menu->addChild(item);
        }

        m_mainLayer->addChild(menu, 3);
    }

    void buildDashboard() {
        pageTitle("DASHBOARD", "YOUR SESSION AT A GLANCE");

        const bool compact = m_pageHeight < 340.f;
        const float cardWidth = (m_pageWidth - 48.f) * .5f;
        const float cardY = m_pageHeight - (compact ? 130.f : 154.f);
        addCard(m_page, {18.f + cardWidth * .5f, cardY},
            {cardWidth, compact ? 76.f : 88.f}, "SESSION GOAL",
            fmt::format("{}/{}", hive::readInt(hive::goalProgressKey),
                hive::readInt(hive::goalTargetKey, 100)),
            "jump inputs registered");
        addCard(m_page, {30.f + cardWidth * 1.5f, cardY},
            {cardWidth, compact ? 76.f : 88.f}, "INPUTS THIS ATTEMPT",
            fmt::format("{}", hive::input::pressCount()),
            "registered press events");

        hive::createLabel(m_page, "QUICK ACTIONS",
            {19.f, m_pageHeight - (compact ? 190.f : 225.f)}, .46f,
            ccc3(255, 225, 110), "goldFont.fnt");

        const float left = m_pageWidth * .28f;
        const float right = m_pageWidth * .73f;
        const float firstRow = m_pageHeight - (compact ? 230.f : 270.f);
        pageButton("INPUT MONITOR", menu_selector(HiveWorkspace::toggleInputMonitor),
            {left, firstRow}, .64f);
        pageButton("CHANGE GOAL", menu_selector(HiveWorkspace::cycleGoal),
            {right, firstRow}, .64f);
        if (!compact) {
            pageButton("HUD POSITION", menu_selector(HiveWorkspace::cycleHudCorner),
                {left, m_pageHeight - 323.f}, .64f);
            pageButton("CREATOR NOTES", menu_selector(HiveWorkspace::openCreatorNotes),
                {right, m_pageHeight - 323.f}, .64f);
            hive::createLabel(m_page,
                fmt::format("PROFILE: {}     THEME: {}",
                    hive::readString(hive::profileKey, "Default"),
                    hive::readString(hive::themeKey, "Obsidian")),
                {19.f, 17.f}, .39f, ccc3(225, 225, 225), "chatFont.fnt",
                m_pageWidth - 38.f);
        }
    }

    void buildGameplay() {
        pageTitle("GAMEPLAY", "PERFORMANCE, ATTEMPTS AND INPUT ANALYSIS");

        const auto stats = hive::attempts::currentStats();
        const bool hasLevel = stats.levelId != 0;
        const float cardWidth = (m_pageWidth - 54.f) * .5f;
        const float firstY = m_pageHeight * .64f;
        const float secondY = m_pageHeight * .43f;
        const CCSize cardSize{cardWidth, 58.f};

        addCard(m_page, {18.f + cardWidth * .5f, firstY}, cardSize,
            "ATTEMPTS", hasLevel ? fmt::format("{}", stats.attempts) : "--",
            "tracked for the last level");
        addCard(m_page, {36.f + cardWidth * 1.5f, firstY}, cardSize,
            "BEST PROGRESS", hasLevel ? fmt::format("{}%", stats.bestProgress) : "--",
            "highest recorded run");
        addCard(m_page, {18.f + cardWidth * .5f, secondY}, cardSize,
            "AVERAGE PROGRESS", hasLevel ? fmt::format("{}%", stats.averageProgress) : "--",
            "average of recorded outcomes");
        addCard(m_page, {36.f + cardWidth * 1.5f, secondY}, cardSize,
            "DEATHS", hasLevel ? fmt::format("{}", stats.deaths) : "--",
            "recorded failed attempts");

        std::string progressHistory = "RECENT PROGRESS: ";
        if (stats.recentProgress.empty()) {
            progressHistory += hasLevel ? "No outcomes yet" : "Play a level to start tracking";
        } else {
            const size_t count = std::min<size_t>(6, stats.recentProgress.size());
            for (size_t i = stats.recentProgress.size() - count; i < stats.recentProgress.size(); ++i) {
                if (i != stats.recentProgress.size() - count) progressHistory += "  |  ";
                progressHistory += fmt::format("{}%", stats.recentProgress[i]);
            }
        }
        hive::createLabel(m_page, progressHistory,
            {19.f, m_pageHeight * .285f}, .38f, ccc3(220, 225, 235),
            "chatFont.fnt", m_pageWidth - 38.f);

        const float left = m_pageWidth * .27f;
        const float right = m_pageWidth * .73f;
        const float rowOne = m_pageHeight * .17f;
        const float rowTwo = m_pageHeight * .075f;
        pageButton(hive::input::isEnabled() ? "INPUT MONITOR: ON" : "INPUT MONITOR: OFF",
            menu_selector(HiveWorkspace::toggleInputMonitor), {left, rowOne}, .47f);
        pageButton(hive::performance::isEnabled() ? "FPS MONITOR: ON" : "FPS MONITOR: OFF",
            menu_selector(HiveWorkspace::togglePerformanceMonitor), {right, rowOne}, .47f);
        pageButton("INPUT HISTORY", menu_selector(HiveWorkspace::openInputHistory),
            {left, rowTwo}, .48f);
        pageButton("EDIT INPUT HUD", menu_selector(HiveWorkspace::editInputMonitor),
            {right, rowTwo}, .48f);
    }

    void buildFeatureSuite() {
        pageTitle("FEATURE SUITE", "100 LIVE INSIGHTS AND SESSION TOOLS");
        addCard(m_page, {m_pageWidth * .5f, m_pageHeight - 126.f},
            {m_pageWidth - 36.f, 84.f}, "FEATURE LIBRARY", "100 INSIGHTS",
            "Ten categories covering session, performance, input, attempts and creator data");
        pageButton("OPEN FEATURE SUITE", menu_selector(HiveWorkspace::openFeatureSuite),
            {m_pageWidth * .5f, m_pageHeight - 222.f}, .66f);
        const float left = m_pageWidth * .27f;
        const float right = m_pageWidth * .73f;
        pageButton(hive::features::sessionHudEnabled() ? "SESSION HUD: ON" : "SESSION HUD: OFF",
            menu_selector(HiveWorkspace::toggleSessionHud), {left, 66.f}, .48f);
        pageButton("INPUT HISTORY", menu_selector(HiveWorkspace::openInputHistory),
            {right, 66.f}, .48f);
        hive::createLabel(m_page,
            "The session overlay is local and does not hook game audio.",
            {19.f, 25.f}, .37f, ccc3(190, 205, 220), "chatFont.fnt",
            m_pageWidth - 38.f);
    }

    void buildCreator() {
        pageTitle("CREATOR", "LEVEL-SPECIFIC NOTES AND BUILD HISTORY");

        const int levelId = hive::creator::currentLevelId();
        const auto levelName = hive::creator::currentLevelName();
        const std::string levelDisplay = levelId == 0 ? "NO LEVEL SELECTED" : levelName;
        addCard(m_page, {m_pageWidth * .5f, m_pageHeight - 132.f},
            {m_pageWidth - 36.f, 88.f}, "CREATOR NOTES",
            levelDisplay,
            fmt::format("{} tasks  |  {} checkpoints  |  {} updates",
                hive::creator::taskCount(),
                hive::creator::checkpointCount(),
                hive::creator::historyCount()));
        pageButton("OPEN CREATOR NOTES",
            menu_selector(HiveWorkspace::openCreatorNotes),
            {m_pageWidth * .5f, m_pageHeight - 224.f}, .65f);

        hive::createLabel(m_page,
            "Notes, tasks, checkpoints and change history are saved per level.",
            {19.f, 58.f}, .40f, ccc3(235, 235, 235), "chatFont.fnt",
            m_pageWidth - 38.f);
        hive::createLabel(m_page,
            "Enter a level editor once to select its notes workspace.",
            {19.f, 32.f}, .38f, ccc3(190, 190, 190), "chatFont.fnt",
            m_pageWidth - 38.f);
    }

    void buildSocial() {
        pageTitle("SOCIAL", "LOCAL ACTIVITY AND NOTIFICATION HISTORY");

        addCard(m_page, {m_pageWidth * .5f, m_pageHeight - 132.f},
            {m_pageWidth - 36.f, 92.f}, "LOCAL NOTIFICATIONS",
            fmt::format("{} EVENTS", hive::readInt(hive::notificationsCountKey)),
            hive::readString(hive::notificationsLastKey, "No notifications yet."));
        pageButton("CLEAR LOCAL HISTORY",
            menu_selector(HiveWorkspace::clearNotifications),
            {m_pageWidth * .5f, m_pageHeight - 225.f}, .68f);

        hive::createLabel(m_page,
            "Friend lists and account messages need an online service.",
            {19.f, 62.f}, .42f, ccc3(230, 230, 230), "chatFont.fnt",
            m_pageWidth - 38.f);
        hive::createLabel(m_page,
            "This page only displays events generated on this device.",
            {19.f, 34.f}, .39f, ccc3(190, 190, 190), "chatFont.fnt",
            m_pageWidth - 38.f);
    }

    void buildExtensions() {
        pageTitle("MODULES", "LOCAL FEATURES AND INTEGRATION STATUS");

        bool enabled = hive::readBool(hive::modulesEnabledKey, true);
        addCard(m_page, {m_pageWidth * .5f, m_pageHeight - 130.f},
            {m_pageWidth - 36.f, 86.f}, "HIVE MODULES",
            enabled ? "ENABLED" : "DISABLED",
            "Master switch for Hive Utilities features");
        pageButton(enabled ? "DISABLE MODULES" : "ENABLE MODULES",
            menu_selector(HiveWorkspace::toggleModules),
            {m_pageWidth * .5f, m_pageHeight - 220.f}, .68f);
        pageButton("HIVE CLOUD STATUS",
            menu_selector(HiveWorkspace::cloudStatus),
            {m_pageWidth * .5f, m_pageHeight - 274.f}, .66f);

        hive::createLabel(m_page,
            "Geode handles third-party mod installation and loading.",
            {19.f, 48.f}, .41f, ccc3(225, 225, 225), "chatFont.fnt",
            m_pageWidth - 38.f);
    }

    void buildSettings() {
        pageTitle("SETTINGS", "PERSONALIZE YOUR HIVE WORKSPACE");

        const bool compact = m_pageHeight < 340.f;
        addCard(m_page, {m_pageWidth * .5f, m_pageHeight - 130.f},
            {m_pageWidth - 36.f, 86.f}, "ACTIVE THEME",
            hive::readString(hive::themeKey, "Obsidian"),
            "Uses native Geometry Dash button textures");

        const float left = m_pageWidth * .28f;
        const float right = m_pageWidth * .73f;
        if (compact) {
            pageButton("CHANGE THEME", menu_selector(HiveWorkspace::cycleTheme),
                {left, 68.f}, .58f);
            pageButton("CHANGE PROFILE", menu_selector(HiveWorkspace::cycleProfile),
                {right, 68.f}, .56f);
            pageButton("EDIT INPUT HUD", menu_selector(HiveWorkspace::editInputMonitor),
                {left, 24.f}, .50f);
            pageButton(hive::performance::isEnabled() ? "FPS: ON" : "FPS: OFF",
                menu_selector(HiveWorkspace::togglePerformanceMonitor),
                {right, 24.f}, .50f);
            return;
        }

        pageButton("CHANGE THEME", menu_selector(HiveWorkspace::cycleTheme),
            {left, m_pageHeight - 222.f}, .66f);
        pageButton("CHANGE PROFILE", menu_selector(HiveWorkspace::cycleProfile),
            {right, m_pageHeight - 222.f}, .66f);
        pageButton("EDIT INPUT HUD", menu_selector(HiveWorkspace::editInputMonitor),
            {left, m_pageHeight - 278.f}, .62f);
        pageButton(hive::performance::isEnabled() ? "FPS MONITOR: ON" : "FPS MONITOR: OFF",
            menu_selector(HiveWorkspace::togglePerformanceMonitor),
            {right, m_pageHeight - 278.f}, .58f);

        hive::createLabel(m_page,
            fmt::format("PROFILE: {}", hive::readString(hive::profileKey, "Default")),
            {19.f, 47.f}, .43f, ccc3(225, 225, 225), "chatFont.fnt",
            m_pageWidth - 38.f);
    }

    void buildStats() {
        pageTitle("STATISTICS", "PERSISTENT INPUT AND SESSION RECORDS");

        const bool compact = m_pageHeight < 340.f;
        const float cardWidth = (m_pageWidth - 48.f) * .5f;
        if (compact) {
            addCard(m_page, {18.f + cardWidth * .5f, m_pageHeight - 138.f},
                {cardWidth, 72.f}, "LIFETIME INPUTS",
                fmt::format("{}", hive::input::lifetimePressCount()),
                "saved on this device");
            addCard(m_page, {30.f + cardWidth * 1.5f, m_pageHeight - 138.f},
                {cardWidth, 72.f}, "PERSONAL CPS BEST",
                fmt::format("{}", hive::input::bestCps()),
                "highest one-second rate");
            pageButton("RESET SAVED STATISTICS",
                menu_selector(HiveWorkspace::resetStats),
                {m_pageWidth * .5f, 28.f}, .58f);
            return;
        }

        const float topY = m_pageHeight - 145.f;
        const float bottomY = m_pageHeight - 244.f;
        addCard(m_page, {18.f + cardWidth * .5f, topY},
            {cardWidth, 82.f}, "LIFETIME INPUTS",
            fmt::format("{}", hive::input::lifetimePressCount()),
            "saved on this device");
        addCard(m_page, {30.f + cardWidth * 1.5f, topY},
            {cardWidth, 82.f}, "PERSONAL CPS BEST",
            fmt::format("{}", hive::input::bestCps()),
            "highest one-second input rate");
        addCard(m_page, {18.f + cardWidth * .5f, bottomY},
            {cardWidth, 82.f}, "THIS ATTEMPT",
            fmt::format("{}", hive::input::pressCount()),
            "registered press events");
        addCard(m_page, {30.f + cardWidth * 1.5f, bottomY},
            {cardWidth, 82.f}, "RELEASE EVENTS",
            fmt::format("{}", hive::input::releaseCount()),
            "current attempt");
        pageButton("RESET SAVED STATISTICS",
            menu_selector(HiveWorkspace::resetStats),
            {m_pageWidth * .5f, 35.f}, .65f);
    }

public:
    static HiveWorkspace* create() {
        auto node = new HiveWorkspace();
        if (node && node->init()) {
            node->autorelease();
            return node;
        }
        CC_SAFE_DELETE(node);
        return nullptr;
    }

    bool init() override {
        auto screen = CCDirector::sharedDirector()->getWinSize();
        float width = std::min(760.f, screen.width * .84f);
        float height = std::min(480.f, screen.height * .84f);
        width = std::min(width, screen.width - 24.f);
        height = std::min(height, screen.height - 24.f);
        width = std::max(420.f, width);
        height = std::max(320.f, height);

        if (!Popup::init(width, height)) return false;

        calculateLayout();
        setTitle("HIVE UTILITIES", "goldFont.fnt", .82f, 18.f);
        setKeypadEnabled(true);

        buildSidebar();
        replacePage(0);
        return true;
    }

    void navDashboard(CCObject*) { replacePage(0); }
    void navGameplay(CCObject*) { replacePage(1); }
    void navCreator(CCObject*) { replacePage(2); }
    void navSocial(CCObject*) { replacePage(3); }
    void navExtensions(CCObject*) { replacePage(4); }
    void navSettings(CCObject*) { replacePage(5); }
    void navStats(CCObject*) { replacePage(6); }
    void navFeatureSuite(CCObject*) { replacePage(7); }

    void openFeatureSuite(CCObject*) { hive::features::open(); }

    void toggleSessionHud(CCObject*) {
        const bool enabled = !hive::features::sessionHudEnabled();
        hive::features::setSessionHudEnabled(enabled);
        hive::notify("Session HUD", enabled ? "Enabled for active and future levels." : "Disabled.");
        replacePage(m_pageIndex);
    }

    void toggleInputMonitor(CCObject*) {
        bool enabled = !hive::input::isEnabled();
        hive::input::setEnabled(enabled);
        hive::notify("Input Monitor",
            enabled ? "Enabled. Start or restart a level to show the HUD." : "Disabled.");
        replacePage(m_pageIndex);
    }

    void cycleGoal(CCObject*) {
        int current = hive::readInt(hive::goalTargetKey, 100);
        int next = current == 100 ? 250 : current == 250 ? 500 : 100;
        hive::saveInt(hive::goalTargetKey, next);
        hive::saveInt(hive::goalProgressKey, 0);
        hive::notify("Session Goals", fmt::format("Goal set to {} jump inputs. Progress reset.", next));
        replacePage(m_pageIndex);
    }

    void editInputMonitor(CCObject*) {
        hive::input::openEditor();
    }

    void openInputHistory(CCObject*) {
        hive::input::openHistory();
    }

    void togglePerformanceMonitor(CCObject*) {
        const bool enabled = !hive::performance::isEnabled();
        hive::performance::setEnabled(enabled);
        hive::notify("FPS & Performance Monitor",
            enabled ? "Performance overlay enabled." : "Performance overlay disabled.");
        replacePage(m_pageIndex);
    }

    void openCreatorNotes(CCObject*) {
        hive::creator::openEditor();
    }

    void cycleHudCorner(CCObject*) {
        int next = (hive::input::hudCorner() + 1) % 4;
        hive::input::setHudCorner(next);
        hive::notify("Input Monitor", std::string("HUD corner: ") + hive::hudCornerName(next)
            + ". Applies the next time a level starts.");
        replacePage(m_pageIndex);
    }

    void saveBuildNote(CCObject*) {
        int count = hive::readInt(hive::notesCountKey) + 1;
        hive::saveInt(hive::notesCountKey, count);
        hive::saveString(hive::notesLastKey,
            fmt::format("Checkpoint {} | saved locally", count));
        hive::notify("Build Notes", "Checkpoint saved locally.");
        replacePage(m_pageIndex);
    }

    void triggerOrganizer(CCObject*) {
        hive::notify("Trigger Organizer",
            "Not active yet: safe editor object traversal is still required.");
    }

    void toggleModules(CCObject*) {
        bool enabled = !hive::readBool(hive::modulesEnabledKey, true);
        hive::saveBool(hive::modulesEnabledKey, enabled);
        hive::notify("Hive Modules", enabled ? "Enabled." : "Disabled.");
        replacePage(m_pageIndex);
    }

    void cloudStatus(CCObject*) {
        hive::notify("Hive Cloud", "Unavailable: no remote backend is configured.");
    }

    void clearNotifications(CCObject*) {
        hive::saveInt(hive::notificationsCountKey, 0);
        hive::saveString(hive::notificationsLastKey, "");
        hive::notify("Notifications", "Local history cleared.");
        hive::saveInt(hive::notificationsCountKey, 0);
        hive::saveString(hive::notificationsLastKey, "");
        replacePage(m_pageIndex);
    }

    void resetStats(CCObject*) {
        hive::input::resetLifetimeStats();
        hive::saveInt(hive::goalProgressKey, 0);
        hive::notify("Statistics", "Saved input totals and session goal progress were reset.");
        replacePage(m_pageIndex);
    }

    void cycleTheme(CCObject*) {
        bool arctic = !hive::arcticTheme();
        hive::saveString(hive::themeKey, arctic ? "Arctic" : "Obsidian");
        hive::notify("Hive Themes",
            arctic ? "Arctic theme selected." : "Obsidian theme selected.");
        replacePage(m_pageIndex);
    }

    void cycleProfile(CCObject*) {
        auto current = hive::readString(hive::profileKey, "Default");
        auto next = current == "Default" ? "Creator"
            : current == "Creator" ? "Practice" : "Default";
        hive::saveString(hive::profileKey, next);
        hive::notify("Hive Profiles", std::string("Profile set to ") + next + ".");
        replacePage(m_pageIndex);
    }
};

class $modify(HiveUtilitiesMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto sprite = ButtonSprite::create(
            "HIVE", "goldFont.fnt", "GJ_button_01.png", .62f
        );
        if (!sprite) {
            log::error("Hive Utilities: could not create the main menu button.");
            return true;
        }

        auto item = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(HiveUtilitiesMenuLayer::openHive)
        );
        if (!item) return true;
        item->setID("hive-utilities-launcher"_spr);

        if (auto bottomMenu = typeinfo_cast<CCMenu*>(getChildByID("bottom-menu"))) {
            bottomMenu->addChild(item);
            bottomMenu->updateLayout();
        } else {
            auto menu = CCMenu::create();
            if (!menu) return true;
            menu->setPosition({0.f, 0.f});
            item->setPosition({72.f, 35.f});
            menu->addChild(item);
            addChild(menu, 500);
        }

        return true;
    }

    void openHive(CCObject*) {
        if (auto popup = HiveWorkspace::create()) {
            popup->show();
        }
    }
};
