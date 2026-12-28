#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/binding/UILayer.hpp>

#include <algorithm>
#include <chrono>
#include <deque>
#include <string>
#include <ctime>

using namespace geode::prelude;

namespace hivev3 {
    constexpr char const* INPUT_ENABLED = "hive-v3.input.enabled";
    constexpr char const* GOAL_TARGET = "hive-v3.goal.target";
    constexpr char const* GOAL_PROGRESS = "hive-v3.goal.progress";
    constexpr char const* THEME = "hive-v3.theme";
    constexpr char const* PROFILE = "hive-v3.profile";
    constexpr char const* NOTES = "hive-v3.notes.count";
    constexpr char const* MODULES = "hive-v3.modules.enabled";
    constexpr char const* WIDGET = "hive-v3.widget.enabled";
    constexpr char const* NOTIFICATIONS = "hive-v3.notifications.count";
    constexpr char const* LAST_NOTIFICATION = "hive-v3.notifications.last";

    int presses = 0;
    int releases = 0;
    bool jumpHeld = false;
    std::deque<std::chrono::steady_clock::time_point> pressTimes;

    bool enabled() { return Mod::get()->getSavedValue<bool>(INPUT_ENABLED, true); }
    void setEnabled(bool value) { Mod::get()->setSavedValue<bool>(INPUT_ENABLED, value); }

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

    void beginLevel() {
        presses = 0;
        releases = 0;
        jumpHeld = false;
        pressTimes.clear();
    }
    void press() {
        ++presses;
        jumpHeld = true;
        pressTimes.push_back(std::chrono::steady_clock::now());
        setInt(GOAL_PROGRESS, getInt(GOAL_PROGRESS) + 1);
    }
    void release() {
        ++releases;
        jumpHeld = false;
    }
    int cps() {
        auto now = std::chrono::steady_clock::now();
        while (!pressTimes.empty() && now - pressTimes.front() > std::chrono::seconds(1))
            pressTimes.pop_front();
        return static_cast<int>(pressTimes.size());
    }

    std::string timeStamp() {
        auto now = std::time(nullptr);
        std::tm local{};
    #if defined(_WIN32)
        localtime_s(&local, &now);
    #else
        localtime_r(&now, &local);
    #endif
        char buffer[32]{};
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local);
        return buffer;
    }

    void notify(std::string const& title, std::string const& message) {
        setInt(NOTIFICATIONS, getInt(NOTIFICATIONS) + 1);
        setString(LAST_NOTIFICATION, title + ": " + message);
        log::info("{}: {}", title, message);
    }

    ccColor4B panelColor() {
        return getString(THEME, "Obsidian") == "Arctic"
            ? ccc4(24, 42, 56, 255) : ccc4(18, 27, 41, 255);
    }
    ccColor4B buttonColor() {
        return getString(THEME, "Obsidian") == "Arctic"
            ? ccc4(42, 70, 84, 255) : ccc4(34, 48, 67, 255);
    }
    ccColor3B accent() {
        return getString(THEME, "Obsidian") == "Arctic"
            ? ccc3(109, 209, 220) : ccc3(101, 190, 211);
    }

    CCLabelBMFont* addLabel(
        CCNode* parent, std::string const& text, CCPoint pos, float scale,
        ccColor3B color, char const* font = "bigFont.fnt"
    ) {
        auto label = CCLabelBMFont::create(text.c_str(), font);
        if (!label) return nullptr;
        label->setAnchorPoint({0.f, .5f});
        label->setPosition(pos);
        label->setScale(scale);
        label->setColor(color);
        parent->addChild(label);
        return label;
    }

    CCMenuItemSprite* makeButton(
        std::string const& text, CCObject* target, SEL_MenuHandler selector,
        float width = 160.f, float height = 36.f
    ) {
        auto state = [&text, width, height](ccColor4B fill, ccColor3B ink) -> CCNode* {
            auto root = CCNode::create();
            if (!root) return nullptr;
            root->setContentSize({width, height});

            auto plate = CCLayerColor::create(fill, width, height);
            if (!plate) return nullptr;
            plate->setAnchorPoint({0.f, 0.f});
            root->addChild(plate);

            auto accentLine = CCLayerColor::create(ccc4(96, 194, 211, 255), width, 2.f);
            if (accentLine) {
                accentLine->setAnchorPoint({0.f, 0.f});
                accentLine->setPosition({0.f, height - 2.f});
                root->addChild(accentLine);
            }

            auto caption = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
            if (caption) {
                caption->setPosition({width / 2.f, height / 2.f});
                caption->setScale(.27f);
                caption->setColor(ink);
                root->addChild(caption);
            }
            return root;
        };

        auto normal = state(buttonColor(), ccc3(226, 239, 245));
        auto selected = state(ccc4(55, 85, 102, 255), ccc3(255, 255, 255));
        if (!normal || !selected) return nullptr;
        return CCMenuItemSprite::create(normal, selected, target, selector);
    }

    void putButton(CCMenu* menu, std::string const& title, CCObject* target,
                   SEL_MenuHandler selector, CCPoint pos, float width = 160.f) {
        auto item = makeButton(title, target, selector, width, 34.f);
        if (!menu || !item) return;
        item->setPosition(pos);
        menu->addChild(item);
    }
}

class HiveInputMonitorHUD final : public CCLayer {
    CCLayerColor* m_jump = nullptr;
    CCLabelBMFont* m_rate = nullptr;
    CCLabelBMFont* m_total = nullptr;
    CCLabelBMFont* m_state = nullptr;
    float m_elapsed = 0.f;

public:
    static HiveInputMonitorHUD* create() {
        auto node = new HiveInputMonitorHUD();
        if (node && node->init()) {
            node->autorelease();
            return node;
        }
        CC_SAFE_DELETE(node);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        constexpr float w = 224.f;
        constexpr float h = 104.f;
        setID("hive-v3-input-monitor"_spr);
        setContentSize({w, h});
        setAnchorPoint({0.f, 0.f});
        auto visibleOrigin = CCDirector::sharedDirector()->getVisibleOrigin();
        setPosition({visibleOrigin.x + 18.f, visibleOrigin.y + 42.f});

        auto panel = CCLayerColor::create(ccc4(8, 14, 24, 245), w, h);
        if (!panel) return false;
        panel->setAnchorPoint({0.f, 0.f});
        addChild(panel);

        auto top = CCLayerColor::create(ccc4(100, 198, 215, 255), w, 3.f);
        top->setAnchorPoint({0.f, 0.f});
        top->setPosition({0.f, h - 3.f});
        panel->addChild(top);

        hivev3::addLabel(panel, "INPUT MONITOR", {11.f, 85.f}, .38f, ccc3(110, 211, 225));
        hivev3::addLabel(panel, "GEOMETRY DASH  /  LIVE INPUT", {11.f, 69.f}, .20f,
            ccc3(143, 168, 186), "chatFont.fnt");

        m_jump = CCLayerColor::create(ccc4(34, 50, 69, 255), 82.f, 44.f);
        if (!m_jump) return false;
        m_jump->setAnchorPoint({0.f, 0.f});
        m_jump->setPosition({10.f, 12.f});
        panel->addChild(m_jump);

        auto jumpText = CCLabelBMFont::create("JUMP", "bigFont.fnt");
        if (jumpText) {
            jumpText->setPosition({41.f, 28.f});
            jumpText->setScale(.43f);
            jumpText->setColor(ccc3(241, 246, 249));
            m_jump->addChild(jumpText);
        }
        auto actionText = CCLabelBMFont::create("ACTION", "chatFont.fnt");
        if (actionText) {
            actionText->setPosition({41.f, 9.f});
            actionText->setScale(.21f);
            actionText->setColor(ccc3(146, 169, 185));
            m_jump->addChild(actionText);
        }

        hivev3::addLabel(panel, "RATE", {107.f, 52.f}, .21f, ccc3(145, 176, 193), "chatFont.fnt");
        m_rate = hivev3::addLabel(panel, "0 CPS", {107.f, 32.f}, .40f, ccc3(240, 246, 249));
        hivev3::addLabel(panel, "TOTAL", {174.f, 52.f}, .21f, ccc3(145, 176, 193), "chatFont.fnt");
        m_total = hivev3::addLabel(panel, "0", {174.f, 32.f}, .40f, ccc3(240, 246, 249));
        m_state = hivev3::addLabel(panel, "RELEASED", {107.f, 14.f}, .22f, ccc3(145, 176, 193), "chatFont.fnt");

        scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        CCLayer::update(dt);
        m_elapsed += dt;
        if (m_elapsed < .04f) return;
        m_elapsed = 0.f;

        bool down = hivev3::jumpHeld;
        if (m_jump) {
            m_jump->setColor(down ? ccc3(44, 111, 128) : ccc3(34, 50, 69));
        }
        if (m_rate) {
            auto value = fmt::format("{} CPS", hivev3::cps());
            m_rate->setString(value.c_str());
        }
        if (m_total) {
            auto value = fmt::format("{}", hivev3::presses);
            m_total->setString(value.c_str());
        }
        if (m_state) {
            m_state->setString(down ? "PRESSED" : "RELEASED");
            m_state->setColor(down ? ccc3(111, 222, 188) : ccc3(145, 176, 193));
        }
    }
};

class HiveWorkspace final : public CCLayer {
    CCLayerColor* m_panel = nullptr;
    CCNode* m_page = nullptr;
    int m_pageIndex = 0;

    void pageTitle(std::string const& title, std::string const& subtitle) {
        float pageH = m_page->getContentSize().height;
        hivev3::addLabel(m_page, title, {28.f, pageH - 48.f}, .48f, hivev3::accent());
        hivev3::addLabel(m_page, subtitle, {29.f, pageH - 73.f}, .23f,
            ccc3(158, 180, 196), "chatFont.fnt");
    }

    void card(CCPoint pos, CCSize size, std::string const& name, std::string const& value) {
        auto node = CCLayerColor::create(ccc4(31, 45, 63, 255), size.width, size.height);
        if (!node) return;
        node->setAnchorPoint({0.f, 0.f});
        node->setPosition(pos);
        m_page->addChild(node);
        hivev3::addLabel(node, name, {12.f, size.height - 17.f}, .23f,
            ccc3(145, 183, 199), "chatFont.fnt");
        hivev3::addLabel(node, value, {12.f, 23.f}, .41f, ccc3(241, 246, 249));
    }

    void pageButton(std::string const& text, SEL_MenuHandler callback,
                    CCPoint pos, float width = 180.f) {
        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setPosition({0.f, 0.f});
        hivev3::putButton(menu, text, this, callback, pos, width);
        m_page->addChild(menu);
    }

    void replacePage(int index) {
        m_pageIndex = index;
        if (m_page) {
            m_page->removeFromParentAndCleanup(true);
            m_page = nullptr;
        }
        auto host = m_panel ? m_panel->getChildByID("hive-v3-page-host"_spr) : nullptr;
        if (!host) return;
        m_page = CCNode::create();
        if (!m_page) return;
        m_page->setContentSize(host->getContentSize());
        m_page->setAnchorPoint({0.f, 0.f});
        host->addChild(m_page);
        switch (index) {
            case 0: dashboard(); break;
            case 1: gameplay(); break;
            case 2: creator(); break;
            case 3: social(); break;
            case 4: extensions(); break;
            case 5: settings(); break;
            default: dashboard(); break;
        }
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
        auto director = CCDirector::sharedDirector();
        auto win = director->getVisibleSize();
        auto origin = director->getVisibleOrigin();
        setID("hive-v3-workspace"_spr);
        setContentSize(win);
        setPosition(origin);
        setAnchorPoint({0.f, 0.f});

        auto dim = CCLayerColor::create(ccc4(2, 6, 12, 215), win.width, win.height);
        if (!dim) return false;
        dim->setAnchorPoint({0.f, 0.f});
        addChild(dim);

        float panelW = std::min(1040.f, win.width * .92f);
        float panelH = std::min(640.f, win.height * .88f);
        panelW = std::max(420.f, panelW);
        panelH = std::max(320.f, panelH);

        m_panel = CCLayerColor::create(hivev3::panelColor(), panelW, panelH);
        if (!m_panel) return false;
        m_panel->setAnchorPoint({0.f, 0.f});
        m_panel->setPosition({(win.width - panelW) / 2.f, (win.height - panelH) / 2.f});
        addChild(m_panel);

        auto header = CCLayerColor::create(ccc4(12, 20, 32, 255), panelW, 82.f);
        header->setAnchorPoint({0.f, 0.f});
        header->setPosition({0.f, panelH - 82.f});
        m_panel->addChild(header);
        auto line = CCLayerColor::create(ccc4(99, 196, 213, 255), panelW, 3.f);
        line->setPosition({0.f, 79.f});
        header->addChild(line);
        hivev3::addLabel(header, "HIVE UTILITIES", {22.f, 53.f}, .55f, ccc3(240, 246, 249));
        hivev3::addLabel(header, "A FOCUSED WORKSPACE FOR GEOMETRY DASH", {23.f, 27.f},
            .25f, ccc3(151, 177, 193), "chatFont.fnt");

        auto closeMenu = CCMenu::create();
        if (closeMenu) {
            closeMenu->setPosition({0.f, 0.f});
            hivev3::putButton(closeMenu, "CLOSE", this,
                menu_selector(HiveWorkspace::closeWorkspace),
                {panelW - 62.f, panelH - 42.f}, 92.f);
            m_panel->addChild(closeMenu, 10);
        }

        float sideW = std::clamp(panelW * .19f, 142.f, 190.f);
        auto side = CCLayerColor::create(ccc4(10, 17, 28, 255), sideW, panelH - 82.f);
        side->setAnchorPoint({0.f, 0.f});
        m_panel->addChild(side);

        auto nav = CCMenu::create();
        nav->setPosition({0.f, 0.f});
        struct Tab { char const* name; SEL_MenuHandler callback; };
        Tab tabs[] = {
            {"DASHBOARD", menu_selector(HiveWorkspace::showDashboard)},
            {"GAMEPLAY", menu_selector(HiveWorkspace::showGameplay)},
            {"CREATOR", menu_selector(HiveWorkspace::showCreator)},
            {"SOCIAL", menu_selector(HiveWorkspace::showSocial)},
            {"EXTENSIONS", menu_selector(HiveWorkspace::showExtensions)},
            {"SETTINGS", menu_selector(HiveWorkspace::showSettings)}
        };
        for (int i = 0; i < 6; ++i) {
            auto item = hivev3::makeButton(tabs[i].name, this, tabs[i].callback, 146.f, 34.f);
            if (!item) continue;
            item->setPosition({sideW / 2.f, panelH - 112.f - i * 54.f});
            nav->addChild(item);
        }
        m_panel->addChild(nav, 5);

        auto host = CCLayerColor::create(ccc4(23, 34, 50, 255), panelW - sideW, panelH - 82.f);
        host->setAnchorPoint({0.f, 0.f});
        host->setPosition({sideW, 0.f});
        host->setID("hive-v3-page-host"_spr);
        m_panel->addChild(host);
        replacePage(0);
        return true;
    }

    void dashboard() {
        pageTitle("DASHBOARD", "YOUR SESSION AT A GLANCE");
        float hostW = m_page->getContentSize().width;
        float hostH = m_page->getContentSize().height;
        float margin = 28.f;
        float gap = 20.f;
        float cardW = (hostW - margin * 2.f - gap) / 2.f;
        float cardY = hostH - 218.f;
        card({margin, cardY}, {cardW, 104.f}, "SESSION GOAL",
            fmt::format("{}/{}", hivev3::getInt(hivev3::GOAL_PROGRESS),
                hivev3::getInt(hivev3::GOAL_TARGET, 100)));
        card({margin + cardW + gap, cardY}, {cardW, 104.f}, "INPUT EVENTS",
            fmt::format("{} PRESSES", hivev3::presses));
        hivev3::addLabel(m_page, "QUICK ACTIONS", {margin, cardY - 42.f}, .27f,
            ccc3(153, 184, 199), "chatFont.fnt");
        float rowY = cardY - 100.f;
        float actionW = std::min(220.f, (hostW - margin * 2.f - 24.f) / 2.f);
        pageButton("INPUT MONITOR", menu_selector(HiveWorkspace::toggleInput),
            {margin + actionW / 2.f, rowY}, actionW);
        pageButton("SESSION GOAL", menu_selector(HiveWorkspace::cycleGoal),
            {margin + actionW + 24.f + actionW / 2.f, rowY}, actionW);
        pageButton("SAVE BUILD NOTE", menu_selector(HiveWorkspace::saveNote),
            {margin + actionW / 2.f, rowY - 52.f}, actionW);
        hivev3::addLabel(m_page, fmt::format("{}  /  {}",
            hivev3::getString(hivev3::PROFILE, "Default"),
            hivev3::getString(hivev3::THEME, "Obsidian")),
            {margin, 18.f}, .22f, ccc3(137, 160, 177), "chatFont.fnt");
    }

    void gameplay() {
        pageTitle("GAMEPLAY", "SESSION TOOLS AND LIVE INPUT");
        card({24.f, 190.f}, {m_page->getContentSize().width - 48.f, 75.f},
            "INPUT MONITOR", hivev3::enabled() ? "ENABLED  /  HUD IN LEVELS" : "DISABLED");
        pageButton(hivev3::enabled() ? "DISABLE INPUT MONITOR" : "ENABLE INPUT MONITOR",
            menu_selector(HiveWorkspace::toggleInput), {155.f, 143.f}, 240.f);
        card({24.f, 52.f}, {190.f, 68.f}, "SESSION GOAL",
            fmt::format("{}/{}", hivev3::getInt(hivev3::GOAL_PROGRESS),
                hivev3::getInt(hivev3::GOAL_TARGET, 100)));
        pageButton("CHANGE GOAL", menu_selector(HiveWorkspace::cycleGoal), {355.f, 88.f}, 170.f);
        pageButton("RESET PROGRESS", menu_selector(HiveWorkspace::resetGoal), {355.f, 49.f}, 170.f);
    }

    void creator() {
        pageTitle("CREATOR", "TOOLS FOR LEVEL BUILDING");
        card({24.f, 190.f}, {m_page->getContentSize().width - 48.f, 76.f},
            "BUILD NOTES", fmt::format("{} CHECKPOINTS", hivev3::getInt(hivev3::NOTES)));
        pageButton("SAVE BUILD NOTE", menu_selector(HiveWorkspace::saveNote), {140.f, 137.f}, 190.f);
        pageButton("TRIGGER ORGANIZER", menu_selector(HiveWorkspace::triggerOrganizer), {365.f, 137.f}, 190.f);
        hivev3::addLabel(m_page,
            "Trigger scanning is disabled until editor object traversal is verified.",
            {24.f, 82.f}, .22f, ccc3(151, 175, 190), "chatFont.fnt");
    }

    void social() {
        pageTitle("SOCIAL", "HIVE NOTIFICATION CENTER");
        card({24.f, 190.f}, {m_page->getContentSize().width - 48.f, 76.f},
            "LOCAL NOTIFICATIONS", fmt::format("{} EVENTS", hivev3::getInt(hivev3::NOTIFICATIONS)));
        hivev3::addLabel(m_page, hivev3::getString(hivev3::LAST_NOTIFICATION, "No notifications yet."),
            {24.f, 143.f}, .22f, ccc3(196, 214, 225), "chatFont.fnt");
        hivev3::addLabel(m_page, "Friends and account messages are not connected.",
            {24.f, 105.f}, .22f, ccc3(148, 171, 188), "chatFont.fnt");
    }

    void extensions() {
        pageTitle("EXTENSIONS", "MODULES AND INTEGRATIONS");
        card({24.f, 190.f}, {m_page->getContentSize().width - 48.f, 76.f},
            "HIVE MODULES", hivev3::getBool(hivev3::MODULES, true) ? "ENABLED" : "DISABLED");
        pageButton(hivev3::getBool(hivev3::MODULES, true) ? "DISABLE MODULES" : "ENABLE MODULES",
            menu_selector(HiveWorkspace::toggleModules), {145.f, 137.f}, 200.f);
        pageButton("HIVE CLOUD STATUS", menu_selector(HiveWorkspace::cloudStatus), {375.f, 137.f}, 200.f);
        hivev3::addLabel(m_page,
            "Geode manages third-party mod installation and loading.",
            {24.f, 82.f}, .22f, ccc3(151, 175, 190), "chatFont.fnt");
    }

    void settings() {
        pageTitle("SETTINGS", "PERSONALIZE YOUR HIVE WORKSPACE");
        card({24.f, 190.f}, {m_page->getContentSize().width - 48.f, 76.f},
            "ACTIVE THEME", hivev3::getString(hivev3::THEME, "Obsidian"));
        pageButton("CHANGE THEME", menu_selector(HiveWorkspace::cycleTheme), {140.f, 137.f}, 190.f);
        pageButton("CHANGE PROFILE", menu_selector(HiveWorkspace::cycleProfile), {365.f, 137.f}, 190.f);
        hivev3::addLabel(m_page,
            "PROFILE: " + hivev3::getString(hivev3::PROFILE, "Default"),
            {24.f, 82.f}, .22f, ccc3(151, 175, 190), "chatFont.fnt");
    }

    void showDashboard(CCObject*) { replacePage(0); }
    void showGameplay(CCObject*) { replacePage(1); }
    void showCreator(CCObject*) { replacePage(2); }
    void showSocial(CCObject*) { replacePage(3); }
    void showExtensions(CCObject*) { replacePage(4); }
    void showSettings(CCObject*) { replacePage(5); }

    void toggleInput(CCObject*) {
        bool on = !hivev3::enabled();
        hivev3::setEnabled(on);
        hivev3::notify("Input Monitor", on ? "Enabled. The HUD will appear when a level starts." : "Disabled.");
        replacePage(m_pageIndex);
    }
    void cycleGoal(CCObject*) {
        int value = hivev3::getInt(hivev3::GOAL_TARGET, 100);
        value = value == 100 ? 250 : value == 250 ? 500 : 100;
        hivev3::setInt(hivev3::GOAL_TARGET, value);
        hivev3::notify("Session Goals", fmt::format("Goal changed to {} inputs.", value));
        replacePage(m_pageIndex);
    }
    void resetGoal(CCObject*) {
        hivev3::setInt(hivev3::GOAL_PROGRESS, 0);
        hivev3::notify("Session Goals", "Progress reset.");
        replacePage(m_pageIndex);
    }
    void saveNote(CCObject*) {
        int count = hivev3::getInt(hivev3::NOTES) + 1;
        hivev3::setInt(hivev3::NOTES, count);
        hivev3::setString("hive-v3.notes.latest", fmt::format("Checkpoint {} | {}", count, hivev3::timeStamp()));
        hivev3::notify("Build Notes", "Checkpoint saved.");
        replacePage(m_pageIndex);
    }
    void triggerOrganizer(CCObject*) {
        hivev3::notify("Trigger Organizer", "Disabled until safe editor object scanning is validated.");
    }
    void toggleModules(CCObject*) {
        bool value = !hivev3::getBool(hivev3::MODULES, true);
        hivev3::setBool(hivev3::MODULES, value);
        hivev3::notify("Hive Modules", value ? "Enabled." : "Disabled.");
        replacePage(m_pageIndex);
    }
    void cloudStatus(CCObject*) {
        hivev3::notify("Hive Cloud", "Unavailable: this project has no configured backend.");
    }
    void cycleTheme(CCObject*) {
        bool arctic = hivev3::getString(hivev3::THEME, "Obsidian") != "Arctic";
        hivev3::setString(hivev3::THEME, arctic ? "Arctic" : "Obsidian");
        hivev3::notify("Hive Themes", arctic ? "Arctic selected." : "Obsidian selected.");
        replacePage(m_pageIndex);
    }
    void cycleProfile(CCObject*) {
        auto current = hivev3::getString(hivev3::PROFILE, "Default");
        auto next = current == "Default" ? "Creator" : current == "Creator" ? "Practice" : "Default";
        hivev3::setString(hivev3::PROFILE, next);
        hivev3::notify("Hive Profiles", std::string("Profile: ") + next);
        replacePage(m_pageIndex);
    }
    void closeWorkspace(CCObject*) { removeFromParentAndCleanup(true); }
};

class $modify(HiveUtilitiesMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto menu = CCMenu::create();
        if (!menu) return true;
        menu->setID("hive-v3-launcher"_spr);
        menu->setPosition({0.f, 0.f});
        auto item = hivev3::makeButton("HIVE", this,
            menu_selector(HiveUtilitiesMenuLayer::openHive), 112.f, 38.f);
        if (item) {
            item->setPosition({72.f, 34.f});
            menu->addChild(item);
        }
        this->addChild(menu, 500);
        return true;
    }
    void openHive(CCObject*) {
        if (getChildByID("hive-v3-workspace"_spr)) return;
        auto workspace = HiveWorkspace::create();
        if (!workspace) {
            log::error("Hive Utilities v3: workspace creation failed.");
            return;
        }
        workspace->setID("hive-v3-workspace"_spr);
        addChild(workspace, 10000);
    }
};

class $modify(HiveUtilitiesPlayLayer, PlayLayer) {
    void onEnter() {
        PlayLayer::onEnter();
        hivev3::beginLevel();
    }
};

class $modify(HiveUtilitiesUILayer, UILayer) {
    void onEnter() {
        UILayer::onEnter();
        if (!hivev3::enabled()) return;
        if (getChildByID("hive-v3-input-monitor"_spr)) return;

        auto hud = HiveInputMonitorHUD::create();
        if (!hud) {
            log::error("Hive Utilities v3: Input Monitor HUD creation failed.");
            return;
        }
        hud->setVisible(true);
        addChild(hud, 100000);
        log::info("Hive Utilities v3: Input Monitor HUD attached to active UILayer.");
    }
};

class $modify(HiveUtilitiesPlayerObject, PlayerObject) {
    bool pushButton(PlayerButton button) {
        bool result = PlayerObject::pushButton(button);
        if (hivev3::enabled()) hivev3::press();
        return result;
    }
    bool releaseButton(PlayerButton button) {
        bool result = PlayerObject::releaseButton(button);
        if (hivev3::enabled()) hivev3::release();
        return result;
    }
};
