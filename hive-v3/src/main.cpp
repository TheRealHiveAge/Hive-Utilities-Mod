#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "InputMonitor.hpp"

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
        char const* font = "bigFont.fnt"
    ) {
        if (!parent) return nullptr;
        auto result = CCLabelBMFont::create(text.c_str(), font);
        if (!result) return nullptr;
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
        float scale = .62f,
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
        float scale = .62f,
        bool action = false
    ) {
        if (!menu) return;
        auto item = button(text, target, selector, scale, action);
        if (!item) return;
        item->setPosition(position);
        menu->addChild(item);
    }

    CCScale9Sprite* createPanel(CCSize size, GLubyte opacity = 215) {
        auto panel = CCScale9Sprite::create("square02b_small.png");
        if (!panel) return nullptr;
        panel->setContentSize(size);
        panel->setOpacity(opacity);
        return panel;
    }
}

class HiveWorkspace final : public Popup {
    CCNode* m_page = nullptr;
    int m_pageIndex = 0;

    static constexpr float pageX = 164.f;
    static constexpr float pageY = 38.f;
    static constexpr float pageWidth = 430.f;
    static constexpr float pageHeight = 314.f;

    void pageTitle(std::string const& title, std::string const& subtitle) {
        hive::createLabel(m_page, title, {18.f, pageHeight - 32.f}, .55f,
            ccc3(255, 255, 255), "goldFont.fnt");
        hive::createLabel(m_page, subtitle, {19.f, pageHeight - 57.f}, .34f,
            ccc3(225, 225, 225), "chatFont.fnt");
    }

    void addCard(
        CCNode* parent,
        CCPoint position,
        CCSize size,
        std::string const& heading,
        std::string const& value,
        std::string const& detail = {}
    ) {
        auto card = hive::createPanel(size, 205);
        if (!card) return;
        card->setPosition(position);
        parent->addChild(card);

        hive::createLabel(card, heading, {12.f, size.height - 17.f}, .30f,
            ccc3(255, 225, 110), "goldFont.fnt");
        hive::createLabel(card, value, {12.f, 39.f}, .48f,
            ccc3(255, 255, 255), "bigFont.fnt");

        if (!detail.empty()) {
            hive::createLabel(card, detail, {12.f, 15.f}, .27f,
                ccc3(225, 225, 225), "chatFont.fnt");
        }
    }

    void pageButton(
        std::string const& text,
        SEL_MenuHandler selector,
        CCPoint position,
        float scale = .58f
    ) {
        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setPosition({0.f, 0.f});
        hive::addButton(menu, text, this, selector, position, scale, true);
        m_page->addChild(menu);
    }

    void replacePage(int index) {
        m_pageIndex = index;

        if (m_page) {
            m_page->removeFromParentAndCleanup(true);
            m_page = nullptr;
        }

        m_page = CCNode::create();
        if (!m_page) return;
        m_page->setContentSize({pageWidth, pageHeight});
        m_page->setAnchorPoint({0.f, 0.f});
        m_page->setPosition({pageX, pageY});
        m_mainLayer->addChild(m_page, 2);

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

    void buildSidebar() {
        auto side = hive::createPanel({132.f, 315.f}, 230);
        if (!side) return;
        side->setPosition({82.f, 195.f});
        m_mainLayer->addChild(side, 1);

        hive::createLabel(side, "HIVE", {66.f, 290.f}, .45f,
            ccc3(255, 255, 255), "goldFont.fnt");
        hive::createLabel(side, "TOOLS", {66.f, 270.f}, .26f,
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
            {"EXTENSIONS", menu_selector(HiveWorkspace::navExtensions)},
            {"SETTINGS", menu_selector(HiveWorkspace::navSettings)}
        };

        for (int i = 0; i < 6; ++i) {
            auto item = hive::createButton(tabs[i].title, this, tabs[i].callback, .50f);
            if (!item) continue;
            item->setPosition({82.f, 236.f - static_cast<float>(i) * 43.f});
            item->setTag(i);
            menu->addChild(item);
        }

        m_mainLayer->addChild(menu, 3);
    }

    void buildDashboard() {
        pageTitle("DASHBOARD", "YOUR SESSION AT A GLANCE");

        addCard(m_page, {16.f, 178.f}, {192.f, 86.f}, "SESSION GOAL",
            fmt::format("{}/{}", hive::readInt(hive::goalProgressKey),
                hive::readInt(hive::goalTargetKey, 100)),
            "jump inputs registered");

        addCard(m_page, {222.f, 178.f}, {192.f, 86.f}, "INPUT EVENTS",
            fmt::format("{}", hive::input::pressCount()),
            "this attempt");

        hive::createLabel(m_page, "QUICK ACCESS", {18.f, 146.f}, .34f,
            ccc3(255, 225, 110), "goldFont.fnt");

        pageButton("INPUT MONITOR", menu_selector(HiveWorkspace::toggleInputMonitor),
            {111.f, 108.f}, .58f);
        pageButton("SESSION GOAL", menu_selector(HiveWorkspace::cycleGoal),
            {322.f, 108.f}, .58f);
        pageButton("SAVE BUILD NOTE", menu_selector(HiveWorkspace::saveBuildNote),
            {111.f, 58.f}, .58f);

        hive::createLabel(m_page,
            fmt::format("profileKey: {}    themeKey: {}",
                hive::readString(hive::profileKey, "Default"),
                hive::readString(hive::themeKey, "Obsidian")),
            {18.f, 19.f}, .27f, ccc3(220, 220, 220), "chatFont.fnt");
    }

    void buildGameplay() {
        pageTitle("GAMEPLAY", "LIVE INPUT AND SESSION TOOLS");

        addCard(m_page, {16.f, 190.f}, {398.f, 70.f}, "INPUT MONITOR",
            hive::input::isEnabled() ? "ENABLED" : "DISABLED",
            "HUD appears during a level");

        pageButton(
            hive::input::isEnabled() ? "DISABLE MONITOR" : "ENABLE MONITOR",
            menu_selector(HiveWorkspace::toggleInputMonitor),
            {215.f, 146.f}, .60f
        );

        addCard(m_page, {16.f, 66.f}, {190.f, 72.f}, "SESSION GOAL",
            fmt::format("{}/{}", hive::readInt(hive::goalProgressKey),
                hive::readInt(hive::goalTargetKey, 100)),
            "jump inputs");
        addCard(m_page, {222.f, 66.f}, {192.f, 72.f}, "THIS ATTEMPT",
            fmt::format("{} PRESSES", hive::input::pressCount()),
            "current level");

        pageButton("CHANGE GOAL", menu_selector(HiveWorkspace::cycleGoal),
            {215.f, 25.f}, .54f);
    }

    void buildCreator() {
        pageTitle("CREATOR", "TOOLS FOR LEVEL BUILDING");

        addCard(m_page, {16.f, 188.f}, {398.f, 78.f}, "BUILD NOTES",
            fmt::format("{} CHECKPOINTS", hive::readInt(hive::notesCountKey)),
            hive::readString(hive::notesLastKey, "No build note saved yet."));

        pageButton("SAVE BUILD NOTE", menu_selector(HiveWorkspace::saveBuildNote),
            {111.f, 128.f}, .58f);
        pageButton("TRIGGER ORGANIZER", menu_selector(HiveWorkspace::triggerOrganizer),
            {322.f, 128.f}, .54f);

        hive::createLabel(m_page,
            "Trigger scanning is not enabled until editor object traversal is validated.",
            {18.f, 73.f}, .27f, ccc3(225, 225, 225), "chatFont.fnt");
    }

    void buildSocial() {
        pageTitle("SOCIAL", "HIVE NOTIFICATION CENTER");

        addCard(m_page, {16.f, 188.f}, {398.f, 78.f}, "LOCAL NOTIFICATIONS",
            fmt::format("{} EVENTS", hive::readInt(hive::notificationsCountKey)),
            hive::readString(hive::notificationsLastKey, "No notifications yet."));

        hive::createLabel(m_page, "Friends and account messages are not connected.",
            {18.f, 128.f}, .30f, ccc3(230, 230, 230), "chatFont.fnt");
    }

    void buildExtensions() {
        pageTitle("EXTENSIONS", "MODULES AND INTEGRATIONS");

        bool enabled = hive::readBool(hive::modulesEnabledKey, true);
        addCard(m_page, {16.f, 188.f}, {398.f, 78.f}, "HIVE MODULES",
            enabled ? "ENABLED" : "DISABLED",
            "Local feature modules");

        pageButton(enabled ? "DISABLE MODULES" : "ENABLE MODULES",
            menu_selector(HiveWorkspace::toggleModules), {111.f, 128.f}, .56f);
        pageButton("HIVE CLOUD STATUS", menu_selector(HiveWorkspace::cloudStatus),
            {322.f, 128.f}, .52f);

        hive::createLabel(m_page,
            "Third-party mods are installed and loaded by Geode.",
            {18.f, 73.f}, .29f, ccc3(225, 225, 225), "chatFont.fnt");
    }

    void buildSettings() {
        pageTitle("SETTINGS", "PERSONALIZE YOUR HIVE WORKSPACE");

        addCard(m_page, {16.f, 188.f}, {398.f, 78.f}, "ACTIVE themeKey",
            hive::readString(hive::themeKey, "Obsidian"),
            "Geometry Dash button textures");

        pageButton("CHANGE themeKey", menu_selector(HiveWorkspace::cycleTheme),
            {111.f, 128.f}, .58f);
        pageButton("CHANGE profileKey", menu_selector(HiveWorkspace::cycleProfile),
            {322.f, 128.f}, .56f);

        hive::createLabel(m_page,
            fmt::format("ACTIVE profileKey: {}", hive::readString(hive::profileKey, "Default")),
            {18.f, 73.f}, .29f, ccc3(225, 225, 225), "chatFont.fnt");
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
        if (!Popup::init(620.f, 420.f)) return false;

        setTitle("HIVE UTILITIES", "goldFont.fnt", .72f, 18.f);
        setKeypadEnabled(true);

        auto size = m_mainLayer->getContentSize();
        if (size.width < 500.f || size.height < 340.f) {
            log::warn("Hive Utilities: popup content size is smaller than expected ({} x {}).",
                size.width, size.height);
        }

        auto pageBg = CCScale9Sprite::create("square02b_small.png");
        if (pageBg) {
            pageBg->setContentSize({450.f, 326.f});
            pageBg->setPosition({387.f, 195.f});
            pageBg->setOpacity(220);
            m_mainLayer->addChild(pageBg, 0);
        }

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

    void toggleInputMonitor(CCObject*) {
        bool enabled = !hive::input::isEnabled();
        hive::input::setEnabled(enabled);
        hive::notify("Input Monitor",
            enabled ? "Enabled. Start a new level to show the HUD." : "Disabled.");
        replacePage(m_pageIndex);
    }

    void cycleGoal(CCObject*) {
        int current = hive::readInt(hive::goalTargetKey, 100);
        int next = current == 100 ? 250 : current == 250 ? 500 : 100;
        hive::saveInt(hive::goalTargetKey, next);
        hive::notify("Session Goals", fmt::format("Goal set to {} jump inputs.", next));
        replacePage(m_pageIndex);
    }

    void saveBuildNote(CCObject*) {
        int count = hive::readInt(hive::notesCountKey) + 1;
        hive::saveInt(hive::notesCountKey, count);
        hive::saveString(hive::notesLastKey,
            fmt::format("Checkpoint {} | saved", count));
        hive::notify("Build Notes", "Checkpoint saved.");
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
            "HIVE", "goldFont.fnt", "GJ_button_01.png", .55f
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
