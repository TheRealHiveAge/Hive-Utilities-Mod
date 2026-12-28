#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "InputMonitor.hpp"

#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace hivev4 {
    constexpr char const* GOAL_TARGET = "hive-v4.session-goal.target";
    constexpr char const* GOAL_PROGRESS = "hive-v4.session-goal.progress";
    constexpr char const* THEME = "hive-v4.theme";
    constexpr char const* PROFILE = "hive-v4.profile";
    constexpr char const* NOTES_COUNT = "hive-v4.build-notes.count";
    constexpr char const* NOTES_LAST = "hive-v4.build-notes.last";
    constexpr char const* MODULES_ENABLED = "hive-v4.modules.enabled";
    constexpr char const* NOTIFICATIONS_COUNT = "hive-v4.notifications.count";
    constexpr char const* NOTIFICATIONS_LAST = "hive-v4.notifications.last";

    int getInt(char const* key, int fallback = 0) {
        return Mod::get()->getSavedValue<int>(key, fallback);
    }

    void setInt(char const* key, int value) {
        Mod::get()->setSavedValue<int>(key, value);
    }

    bool getBool(char const* key, bool fallback) {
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

    void notify(std::string const& title, std::string const& message) {
        setInt(NOTIFICATIONS_COUNT, getInt(NOTIFICATIONS_COUNT) + 1);
        setString(NOTIFICATIONS_LAST, title + ": " + message);
        log::info("{}: {}", title, message);
    }

    bool arcticTheme() {
        return getString(THEME, "Obsidian") == "Arctic";
    }

    ccColor4B panelColor() {
        return arcticTheme() ? ccc4(22, 39, 52, 255) : ccc4(16, 24, 37, 255);
    }

    ccColor4B controlColor() {
        return arcticTheme() ? ccc4(37, 65, 79, 255) : ccc4(31, 45, 63, 255);
    }

    ccColor3B accentColor() {
        return arcticTheme() ? ccc3(120, 216, 225) : ccc3(102, 197, 215);
    }

    CCLabelBMFont* label(
        CCNode* parent,
        std::string const& text,
        CCPoint position,
        float scale,
        ccColor3B color,
        char const* font = "bigFont.fnt"
    ) {
        auto result = CCLabelBMFont::create(text.c_str(), font);
        if (!result) return nullptr;
        result->setAnchorPoint({0.f, .5f});
        result->setPosition(position);
        result->setScale(scale);
        result->setColor(color);
        parent->addChild(result);
        return result;
    }

    CCMenuItemSprite* button(
        std::string const& text,
        CCObject* target,
        SEL_MenuHandler selector,
        float width = 180.f,
        float height = 38.f
    ) {
        auto makeState = [text, width, height](ccColor4B fill, ccColor3B ink) -> CCNode* {
            auto root = CCNode::create();
            if (!root) return nullptr;
            root->setContentSize({width, height});

            auto plate = CCLayerColor::create(fill, width, height);
            if (!plate) return nullptr;
            plate->setAnchorPoint({0.f, 0.f});
            plate->setPosition({0.f, 0.f});
            root->addChild(plate);

            auto top = CCLayerColor::create(ccc4(98, 194, 212, 255), width, 2.f);
            if (top) {
                top->setAnchorPoint({0.f, 0.f});
                top->setPosition({0.f, height - 2.f});
                root->addChild(top);
            }

            auto caption = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
            if (caption) {
                caption->setPosition({width / 2.f, height / 2.f});
                caption->setScale(.25f);
                caption->setColor(ink);
                root->addChild(caption);
            }
            return root;
        };

        auto normal = makeState(controlColor(), ccc3(224, 238, 244));
        auto selected = makeState(ccc4(50, 79, 96, 255), ccc3(255, 255, 255));
        if (!normal || !selected) return nullptr;

        auto result = CCMenuItemSprite::create(normal, selected, target, selector);
        if (result) result->setAnchorPoint({.5f, .5f});
        return result;
    }

    void addMenuButton(
        CCMenu* menu,
        std::string const& text,
        CCObject* target,
        SEL_MenuHandler selector,
        CCPoint position,
        float width = 180.f,
        float height = 38.f
    ) {
        if (!menu) return;
        auto item = button(text, target, selector, width, height);
        if (!item) return;
        item->setPosition(position);
        menu->addChild(item);
    }
}

class HiveWorkspace final : public CCLayer {
    CCLayerColor* m_panel = nullptr;
    CCNode* m_page = nullptr;
    int m_pageIndex = 0;

    void addPageTitle(std::string const& title, std::string const& subtitle) {
        float h = m_page->getContentSize().height;
        hivev4::label(m_page, title, {28.f, h - 45.f}, .47f, hivev4::accentColor());
        hivev4::label(m_page, subtitle, {29.f, h - 72.f}, .235f,
            ccc3(158, 180, 195), "chatFont.fnt");
    }

    void addCard(
        CCNode* parent,
        CCPoint position,
        CCSize size,
        std::string const& heading,
        std::string const& value,
        std::string const& detail = {}
    ) {
        auto card = CCLayerColor::create(ccc4(30, 44, 62, 255), size.width, size.height);
        if (!card) return;
        card->setAnchorPoint({0.f, 0.f});
        card->setPosition(position);
        parent->addChild(card);

        hivev4::label(card, heading, {14.f, size.height - 20.f}, .23f,
            ccc3(143, 181, 198), "chatFont.fnt");
        hivev4::label(card, value, {14.f, 39.f}, .40f, ccc3(242, 247, 250));
        if (!detail.empty()) {
            hivev4::label(card, detail, {14.f, 17.f}, .19f,
                ccc3(143, 165, 182), "chatFont.fnt");
        }
    }

    void addPageButton(
        std::string const& text,
        SEL_MenuHandler selector,
        CCPoint position,
        float width = 210.f
    ) {
        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setPosition({0.f, 0.f});
        hivev4::addMenuButton(menu, text, this, selector, position, width, 36.f);
        m_page->addChild(menu);
    }

    void clearPage() {
        if (!m_page) return;
        m_page->removeFromParentAndCleanup(true);
        m_page = nullptr;
    }

    void showPage(int index) {
        m_pageIndex = index;
        clearPage();

        auto host = m_panel ? m_panel->getChildByID("hive-v4-content-host"_spr) : nullptr;
        if (!host) return;

        m_page = CCNode::create();
        if (!m_page) return;
        m_page->setContentSize(host->getContentSize());
        m_page->setAnchorPoint({0.f, 0.f});
        host->addChild(m_page);

        switch (index) {
            case 0: buildDashboard(); break;
            case 1: buildGameplay(); break;
            case 2: buildCreator(); break;
            case 3: buildSocial(); break;
            case 4: buildExtensions(); break;
            case 5: buildSettings(); break;
            default: buildDashboard(); break;
        }
    }

    void makePageHost() {
        auto win = CCDirector::sharedDirector()->getWinSize();
        setID("hive-v4-workspace"_spr);
        setContentSize(win);
        setAnchorPoint({0.f, 0.f});

        auto dim = CCLayerColor::create(ccc4(2, 7, 13, 205), win.width, win.height);
        if (!dim) return;
        dim->setAnchorPoint({0.f, 0.f});
        addChild(dim);

        float panelW = std::min(940.f, win.width - 48.f);
        float panelH = std::min(560.f, win.height - 48.f);
        if (panelW < 360.f) panelW = std::max(300.f, win.width - 20.f);
        if (panelH < 340.f) panelH = std::max(280.f, win.height - 20.f);

        m_panel = CCLayerColor::create(hivev4::panelColor(), panelW, panelH);
        if (!m_panel) return;
        m_panel->setAnchorPoint({0.f, 0.f});
        m_panel->setPosition({(win.width - panelW) / 2.f, (win.height - panelH) / 2.f});
        addChild(m_panel);

        constexpr float headerH = 76.f;
        constexpr float sidebarW = 168.f;

        auto header = CCLayerColor::create(ccc4(11, 18, 29, 255), panelW, headerH);
        header->setAnchorPoint({0.f, 0.f});
        header->setPosition({0.f, panelH - headerH});
        m_panel->addChild(header);

        auto accent = CCLayerColor::create(ccc4(99, 197, 214, 255), panelW, 3.f);
        accent->setAnchorPoint({0.f, 0.f});
        accent->setPosition({0.f, headerH - 3.f});
        header->addChild(accent);

        hivev4::label(header, "HIVE UTILITIES", {22.f, 48.f}, .52f, ccc3(240, 246, 249));
        hivev4::label(header, "A FOCUSED WORKSPACE FOR GEOMETRY DASH",
            {23.f, 23.f}, .235f, ccc3(151, 177, 193), "chatFont.fnt");

        auto closeMenu = CCMenu::create();
        if (closeMenu) {
            closeMenu->setPosition({0.f, 0.f});
            hivev4::addMenuButton(closeMenu, "CLOSE", this,
                menu_selector(HiveWorkspace::closeWorkspace),
                {panelW - 57.f, panelH - 38.f}, 82.f, 32.f);
            m_panel->addChild(closeMenu, 10);
        }

        float bodyH = panelH - headerH;
        auto sidebar = CCLayerColor::create(ccc4(10, 16, 26, 255), sidebarW, bodyH);
        sidebar->setAnchorPoint({0.f, 0.f});
        sidebar->setPosition({0.f, 0.f});
        m_panel->addChild(sidebar);

        auto nav = CCMenu::create();
        nav->setPosition({0.f, 0.f});
        struct Tab {
            char const* title;
            SEL_MenuHandler callback;
        };
        Tab tabs[] = {
            {"DASHBOARD", menu_selector(HiveWorkspace::navDashboard)},
            {"GAMEPLAY", menu_selector(HiveWorkspace::navGameplay)},
            {"CREATOR", menu_selector(HiveWorkspace::navCreator)},
            {"SOCIAL", menu_selector(HiveWorkspace::navSocial)},
            {"EXTENSIONS", menu_selector(HiveWorkspace::navExtensions)},
            {"SETTINGS", menu_selector(HiveWorkspace::navSettings)}
        };
        for (int i = 0; i < 6; ++i) {
            auto item = hivev4::button(tabs[i].title, this, tabs[i].callback, 142.f, 36.f);
            if (!item) continue;
            item->setPosition({sidebarW / 2.f, bodyH - 58.f - static_cast<float>(i) * 59.f});
            nav->addChild(item);
        }
        m_panel->addChild(nav, 5);

        auto host = CCLayerColor::create(
            ccc4(22, 33, 48, 255), panelW - sidebarW, bodyH
        );
        host->setAnchorPoint({0.f, 0.f});
        host->setPosition({sidebarW, 0.f});
        host->setID("hive-v4-content-host"_spr);
        m_panel->addChild(host);

        hivev4::label(sidebar, "HIVE UTILITIES  /  V4",
            {15.f, 18.f}, .18f, ccc3(108, 132, 150), "chatFont.fnt");

        showPage(0);
    }

    void buildDashboard() {
        addPageTitle("DASHBOARD", "YOUR SESSION AT A GLANCE");

        float width = m_page->getContentSize().width;
        float height = m_page->getContentSize().height;
        constexpr float margin = 26.f;
        constexpr float gap = 16.f;
        float cardW = (width - margin * 2.f - gap) / 2.f;
        float cardY = height - 200.f;

        addCard(m_page, {margin, cardY}, {cardW, 92.f}, "SESSION GOAL",
            fmt::format("{}/{}", hivev4::getInt(hivev4::GOAL_PROGRESS),
                hivev4::getInt(hivev4::GOAL_TARGET, 100)), "registered jump inputs");
        addCard(m_page, {margin + cardW + gap, cardY}, {cardW, 92.f}, "INPUT EVENTS",
            fmt::format("{}", hivev4::input::pressCount()), "presses this attempt");

        hivev4::label(m_page, "QUICK ACTIONS", {margin, cardY - 37.f},
            .24f, ccc3(151, 181, 197), "chatFont.fnt");

        float actionW = (width - margin * 2.f - gap) / 2.f;
        float rowY = cardY - 91.f;
        addPageButton("INPUT MONITOR", menu_selector(HiveWorkspace::toggleInputMonitor),
            {margin + actionW / 2.f, rowY}, actionW);
        addPageButton("SESSION GOAL", menu_selector(HiveWorkspace::cycleGoal),
            {margin + actionW + gap + actionW / 2.f, rowY}, actionW);
        addPageButton("SAVE BUILD NOTE", menu_selector(HiveWorkspace::saveBuildNote),
            {margin + actionW / 2.f, rowY - 48.f}, actionW);

        hivev4::label(m_page,
            fmt::format("PROFILE  {}     THEME  {}",
                hivev4::getString(hivev4::PROFILE, "Default"),
                hivev4::getString(hivev4::THEME, "Obsidian")),
            {margin, 20.f}, .20f, ccc3(130, 155, 173), "chatFont.fnt");
    }

    void buildGameplay() {
        addPageTitle("GAMEPLAY", "LIVE INPUT AND SESSION TOOLS");

        float width = m_page->getContentSize().width;
        addCard(m_page, {26.f, 260.f}, {width - 52.f, 88.f}, "INPUT MONITOR",
            hivev4::input::isEnabled() ? "ENABLED" : "DISABLED",
            "HUD attaches to the active level interface after level setup completes");

        addPageButton(
            hivev4::input::isEnabled() ? "DISABLE INPUT MONITOR" : "ENABLE INPUT MONITOR",
            menu_selector(HiveWorkspace::toggleInputMonitor),
            {width / 2.f, 215.f}, std::min(280.f, width - 60.f)
        );

        float cardW = (width - 68.f) / 2.f;
        addCard(m_page, {26.f, 80.f}, {cardW, 88.f}, "SESSION GOAL",
            fmt::format("{}/{}", hivev4::getInt(hivev4::GOAL_PROGRESS),
                hivev4::getInt(hivev4::GOAL_TARGET, 100)), "jump presses");
        addCard(m_page, {42.f + cardW, 80.f}, {cardW, 88.f}, "CURRENT ATTEMPT",
            fmt::format("{} PRESSES", hivev4::input::pressCount()), "live counter");
        addPageButton("CHANGE GOAL", menu_selector(HiveWorkspace::cycleGoal),
            {width / 2.f, 42.f}, 180.f);
    }

    void buildCreator() {
        addPageTitle("CREATOR", "TOOLS FOR LEVEL BUILDING");

        float width = m_page->getContentSize().width;
        addCard(m_page, {26.f, 270.f}, {width - 52.f, 88.f}, "BUILD NOTES",
            fmt::format("{} CHECKPOINTS", hivev4::getInt(hivev4::NOTES_COUNT)),
            hivev4::getString(hivev4::NOTES_LAST, "No build note saved yet."));
        addPageButton("SAVE BUILD NOTE", menu_selector(HiveWorkspace::saveBuildNote),
            {width * .28f, 208.f}, 220.f);
        addPageButton("TRIGGER ORGANIZER", menu_selector(HiveWorkspace::triggerOrganizer),
            {width * .70f, 208.f}, 220.f);
        hivev4::label(m_page,
            "Trigger scanning is not enabled until the editor object API is validated.",
            {26.f, 135.f}, .22f, ccc3(151, 175, 191), "chatFont.fnt");
    }

    void buildSocial() {
        addPageTitle("SOCIAL", "HIVE NOTIFICATION CENTER");

        float width = m_page->getContentSize().width;
        addCard(m_page, {26.f, 270.f}, {width - 52.f, 88.f}, "LOCAL NOTIFICATIONS",
            fmt::format("{} EVENTS", hivev4::getInt(hivev4::NOTIFICATIONS_COUNT)),
            hivev4::getString(hivev4::NOTIFICATIONS_LAST, "No notifications yet."));
        hivev4::label(m_page, "Game account friends and messages are not connected.",
            {26.f, 218.f}, .23f, ccc3(151, 175, 191), "chatFont.fnt");
    }

    void buildExtensions() {
        addPageTitle("EXTENSIONS", "MODULES AND INTEGRATIONS");

        float width = m_page->getContentSize().width;
        bool enabled = hivev4::getBool(hivev4::MODULES_ENABLED, true);
        addCard(m_page, {26.f, 270.f}, {width - 52.f, 88.f}, "HIVE MODULES",
            enabled ? "ENABLED" : "DISABLED",
            "Local feature modules managed by Hive Utilities");
        addPageButton(enabled ? "DISABLE MODULES" : "ENABLE MODULES",
            menu_selector(HiveWorkspace::toggleModules), {width * .30f, 208.f}, 220.f);
        addPageButton("HIVE CLOUD STATUS", menu_selector(HiveWorkspace::cloudStatus),
            {width * .70f, 208.f}, 220.f);
        hivev4::label(m_page,
            "Third-party mods remain installed and loaded by Geode.",
            {26.f, 135.f}, .23f, ccc3(151, 175, 191), "chatFont.fnt");
    }

    void buildSettings() {
        addPageTitle("SETTINGS", "PERSONALIZE YOUR HIVE WORKSPACE");

        float width = m_page->getContentSize().width;
        addCard(m_page, {26.f, 270.f}, {width - 52.f, 88.f}, "ACTIVE THEME",
            hivev4::getString(hivev4::THEME, "Obsidian"),
            "Obsidian / Arctic");
        addPageButton("CHANGE THEME", menu_selector(HiveWorkspace::cycleTheme),
            {width * .30f, 208.f}, 220.f);
        addPageButton("CHANGE PROFILE", menu_selector(HiveWorkspace::cycleProfile),
            {width * .70f, 208.f}, 220.f);
        hivev4::label(m_page,
            fmt::format("ACTIVE PROFILE  {}", hivev4::getString(hivev4::PROFILE, "Default")),
            {26.f, 135.f}, .23f, ccc3(151, 175, 191), "chatFont.fnt");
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
        if (!CCLayer::init()) return false;
        makePageHost();
        return m_panel != nullptr;
    }

    void navDashboard(CCObject*) { showPage(0); }
    void navGameplay(CCObject*) { showPage(1); }
    void navCreator(CCObject*) { showPage(2); }
    void navSocial(CCObject*) { showPage(3); }
    void navExtensions(CCObject*) { showPage(4); }
    void navSettings(CCObject*) { showPage(5); }

    void toggleInputMonitor(CCObject*) {
        bool enabled = !hivev4::input::isEnabled();
        hivev4::input::setEnabled(enabled);
        hivev4::notify("Input Monitor", enabled
            ? "Enabled. The HUD will appear after the next level finishes loading."
            : "Disabled.");
        showPage(m_pageIndex);
    }

    void cycleGoal(CCObject*) {
        int current = hivev4::getInt(hivev4::GOAL_TARGET, 100);
        int next = current == 100 ? 250 : current == 250 ? 500 : 100;
        hivev4::setInt(hivev4::GOAL_TARGET, next);
        hivev4::notify("Session Goals", fmt::format("Goal set to {} jump inputs.", next));
        showPage(m_pageIndex);
    }

    void saveBuildNote(CCObject*) {
        int count = hivev4::getInt(hivev4::NOTES_COUNT) + 1;
        hivev4::setInt(hivev4::NOTES_COUNT, count);
        hivev4::setString(hivev4::NOTES_LAST,
            fmt::format("Checkpoint {} | {}", count, "saved"));
        hivev4::notify("Build Notes", "Checkpoint saved.");
        showPage(m_pageIndex);
    }

    void triggerOrganizer(CCObject*) {
        hivev4::notify("Trigger Organizer",
            "Not active yet: safe editor object traversal is still required.");
        showPage(m_pageIndex);
    }

    void toggleModules(CCObject*) {
        bool enabled = !hivev4::getBool(hivev4::MODULES_ENABLED, true);
        hivev4::setBool(hivev4::MODULES_ENABLED, enabled);
        hivev4::notify("Hive Modules", enabled ? "Enabled." : "Disabled.");
        showPage(m_pageIndex);
    }

    void cloudStatus(CCObject*) {
        hivev4::notify("Hive Cloud", "Unavailable: no remote backend is configured.");
    }

    void cycleTheme(CCObject*) {
        bool arctic = !hivev4::arcticTheme();
        hivev4::setString(hivev4::THEME, arctic ? "Arctic" : "Obsidian");
        hivev4::notify("Hive Themes", arctic ? "Arctic theme selected." : "Obsidian theme selected.");
        showPage(m_pageIndex);
    }

    void cycleProfile(CCObject*) {
        auto current = hivev4::getString(hivev4::PROFILE, "Default");
        auto next = current == "Default" ? "Creator"
            : current == "Creator" ? "Practice" : "Default";
        hivev4::setString(hivev4::PROFILE, next);
        hivev4::notify("Hive Profiles", std::string("Profile set to ") + next + ".");
        showPage(m_pageIndex);
    }

    void closeWorkspace(CCObject*) {
        removeFromParentAndCleanup(true);
    }
};

class $modify(HiveUtilitiesMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = CCMenu::create();
        if (!menu) return true;
        menu->setPosition({0.f, 0.f});

        auto launcher = hivev4::button("HIVE", this,
            menu_selector(HiveUtilitiesMenuLayer::openHive), 112.f, 38.f);
        if (launcher) {
            launcher->setPosition({72.f, 35.f});
            menu->addChild(launcher);
        }

        addChild(menu, 500);
        return true;
    }

    void openHive(CCObject*) {
        if (getChildByID("hive-v4-workspace"_spr)) return;

        auto workspace = HiveWorkspace::create();
        if (!workspace) {
            log::error("Hive Utilities v4: workspace creation failed.");
            return;
        }
        addChild(workspace, 10000);
    }
};
