#include "Macro.hpp"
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
    static constexpr float kSidebar = 150.f;
    static constexpr float kLeft = 176.f;
    static constexpr float kWidth = 466.f;

    CCNode* m_page = nullptr;
    int m_pageIndex = 0;
    float m_y = 0.f; // topo livre da pagina; cada bloco desce este cursor

    struct Action {
        std::string text;
        std::function<void()> run;
        bool on = false;
    };
    struct Stat {
        char const* name;
        std::string value;
    };

    // Reconstroi no proximo frame para nao apagar o botao durante o toque.
    void open(int page) {
        queueInMainThread([self = Ref(this), page] {
            if (self->getParent()) self->changePage(page);
        });
    }

    void reload() {
        queueInMainThread([self = Ref(this)] {
            if (!self->getParent()) return;
            const int page = self->m_pageIndex;
            self->removeFromParentAndCleanup(true);
            if (auto next = HiveWorkspace::create()) {
                next->setID("hive-utilities-workspace"_spr);
                next->show();
                next->changePage(page);
            }
        });
    }

    void section(std::string const& name) {
        hive::ui::label(m_page, name, {kLeft, m_y - 8.f}, 10.f, ccc3(165, 175, 195));
        m_y -= 22.f;
    }

    void stats(std::vector<Stat> const& items) {
        const float gap = 8.f;
        const float width = (kWidth - gap * (items.size() - 1)) / items.size();
        float x = kLeft;
        for (auto const& item : items) {
            if (auto node = hive::ui::panel(m_page, {width, 54.f}, {x + width * .5f, m_y - 27.f})) {
                hive::ui::label(node, item.name, {10.f, 40.f}, 9.f,
                    ccc3(165, 175, 195), {0.f, .5f}, width - 20.f);
                hive::ui::label(node, item.value, {10.f, 18.f}, 19.f,
                    ccc3(245, 248, 255), {0.f, .5f}, width - 20.f);
            }
            x += width + gap;
        }
        m_y -= 66.f;
    }

    void grid(std::vector<Action> const& actions, int columns = 2) {
        const float gap = 8.f;
        const float width = (kWidth - gap * (columns - 1)) / columns;
        for (size_t i = 0; i < actions.size(); ++i) {
            const auto run = actions[i].run;
            hive::ui::button(m_page, actions[i].text, {width, 30.f},
                {kLeft + (i % columns) * (width + gap) + width * .5f,
                    m_y - 15.f - (i / columns) * 36.f},
                [run](geode::Button*) { run(); }, actions[i].on);
        }
        m_y -= ((actions.size() + columns - 1) / columns) * 36.f + 6.f;
    }

    void buildSidebar() {
        static constexpr char const* names[] = {"Home", "Bot", "Creator", "Data", "Settings"};
        const float height = 430.f - 54.f;
        hive::ui::label(m_page, "HIVE", {24.f, height - 28.f}, 22.f, ccc3(246, 248, 255));
        for (int i = 0; i < 5; ++i) {
            hive::ui::button(m_page, names[i], {kSidebar - 24.f, 32.f},
                {kSidebar * .5f + 4.f, height - 72.f - i * 38.f},
                [this, i](geode::Button*) { open(i); }, i == m_pageIndex);
        }
    }

    void heading(std::string const& text) {
        hive::ui::label(m_page, text, {kLeft, m_y - 14.f}, 20.f, ccc3(245, 248, 255));
        m_y -= 40.f;
    }

    void buildHome() {
        heading("Home");
        stats({
            {"SESSION GOAL", fmt::format("{}/{}", readInt(goalProgressKey), readInt(goalTargetKey, 100))},
            {"INPUTS (ATTEMPT)", fmt::format("{}", hive::input::pressCount())},
            {"BEST CPS", fmt::format("{}", hive::input::bestCps())},
        });
        section("HUD");
        const bool input = hive::input::isEnabled();
        const bool fps = hive::performance::isEnabled();
        const bool session = hive::features::sessionHudEnabled();
        grid({
            {input ? "Input monitor: ON" : "Input monitor: OFF", [this, input] { hive::input::setEnabled(!input); open(0); }, input},
            {fps ? "FPS monitor: ON" : "FPS monitor: OFF", [this, fps] { hive::performance::setEnabled(!fps); open(0); }, fps},
            {session ? "Session HUD: ON" : "Session HUD: OFF", [this, session] { hive::features::setSessionHudEnabled(!session); open(0); }, session},
            {"Edit input HUD", [] { hive::input::openEditor(); }},
        });
        section("PROGRESS");
        grid({
            {"Goal center", [] { hive::session::openGoalManager(); }},
            {"Save bookmark", [] {
                notify("Progress bookmark", hive::progress::saveBookmark() ? "Saved." : "No new progress to save.");
            }},
            {"View bookmarks", [] { hive::progress::openBookmarks(); }},
        });
    }

    void buildBot() {
        using hive::macro::Mode;
        const auto mode = hive::macro::mode();
        heading("Bot");
        stats({
            {"STATUS", mode == Mode::Record ? "Recording" : mode == Mode::Play ? "Playing" : "Off"},
            {"INPUTS", fmt::format("{}", hive::macro::inputCount())},
            {"SAVED MACROS", fmt::format("{}", hive::macro::savedCount())},
        });
        section("MODE (applies when the level starts or restarts)");
        const auto pick = [this](Mode next) { hive::macro::setMode(next); open(1); };
        grid({
            {"Record", [pick] { pick(Mode::Record); }, mode == Mode::Record},
            {"Play", [pick] { pick(Mode::Play); }, mode == Mode::Play},
            {"Stop", [pick] { pick(Mode::Off); }, mode == Mode::Off},
        }, 3);
        section("MACRO SLOT (per level)");
        std::vector<Action> slots;
        for (int i = 1; i <= 5; ++i) {
            slots.push_back({fmt::format("{}", i), [this, i] { hive::macro::setSlot(i); open(1); },
                i == hive::macro::slot()});
        }
        grid(slots, 5);
        section("RECORDING: C = frame stepper, V = next frame (keyboard)");
        section("Playback and frame stepper never save progress.");
    }

    void buildCreator() {
        const int level = hive::creator::currentLevelId();
        heading("Creator");
        section(level == 0 ? "NO LEVEL SELECTED" : hive::creator::currentLevelName());
        stats({
            {"TASKS", fmt::format("{}", hive::creator::taskCount())},
            {"CHECKPOINTS", fmt::format("{}", hive::creator::checkpointCount())},
            {"CHANGES", fmt::format("{}", hive::creator::historyCount())},
        });
        grid({
            {"Creator notes", [] { hive::creator::openEditor(); }, true},
            {"Save checkpoint", [] {
                const int count = readInt(notesCountKey) + 1;
                saveInt(notesCountKey, count);
                saveString(notesLastKey, fmt::format("Checkpoint {} saved locally", count));
                notify("Creator workspace", "Checkpoint saved.");
            }},
        });
    }

    void buildData() {
        const auto data = hive::attempts::currentStats();
        const bool has = data.levelId != 0;
        heading("Data");
        stats({
            {"ATTEMPTS", has ? fmt::format("{}", data.attempts) : "--"},
            {"BEST", has ? fmt::format("{}%", data.bestProgress) : "--"},
            {"DEATHS", has ? fmt::format("{}", data.deaths) : "--"},
            {"LIFETIME INPUTS", fmt::format("{}", hive::input::lifetimePressCount())},
        });
        const bool alerts = hive::session::milestoneAlertsEnabled();
        section("TOOLS");
        grid({
            {"Attempt analyzer", [] { hive::session::openAttemptAnalyzer(); }},
            {"Frame time", [] { hive::performance::openFrameAnalyzer(); }},
            {"Rhythm", [] { hive::input::openRhythmAnalyzer(); }},
            {"Hold time", [] { hive::input::openHoldAnalyzer(); }},
            {"Breakdown", [] { hive::input::openBreakdownAnalyzer(); }},
            {"Feature suite", [] { hive::features::open(); }},
            {alerts ? "Alerts: ON" : "Alerts: OFF",
                [this, alerts] { hive::session::setMilestoneAlertsEnabled(!alerts); open(3); }, alerts},
            {"Export CSV", [] {
                const auto path = hive::progress::exportReport();
                notify("Session report", path.empty() ? "Export failed." : fmt::format("Saved to {}", path));
            }},
            {"Reset inputs", [this] {
                hive::input::resetLifetimeStats();
                saveInt(goalProgressKey, 0);
                open(3);
            }},
        }, 3);
    }

    void buildSettings() {
        heading("Settings");
        section("THEME");
        std::vector<Action> themes;
        for (auto const& item : hive::ui::themes) {
            const std::string name = item.name;
            themes.push_back({name, [this, name] { saveString(themeKey, name); reload(); },
                name == hive::ui::theme().name});
        }
        grid(themes, 3);
        section("GENERAL");
        const bool glass = hive::ui::glassEnabled();
        const bool modules = readBool(modulesEnabledKey, true);
        const auto profile = readString(profileKey, "Default");
        grid({
            {glass ? "Glass blur: ON" : "Glass blur: OFF", [this, glass] { saveBool("hive-v4.glass", !glass); reload(); }, glass},
            {modules ? "Modules: ON" : "Modules: OFF", [this, modules] { saveBool(modulesEnabledKey, !modules); open(4); }, modules},
            {"Profile: " + profile, [this, profile] {
                saveString(profileKey, profile == "Default" ? "Creator" : profile == "Creator" ? "Practice" : "Default");
                open(4);
            }},
        });
    }

    void changePage(int index) {
        m_pageIndex = std::clamp(index, 0, 4);
        if (m_page) m_page->removeFromParentAndCleanup(true);
        m_page = CCNode::create();
        m_page->setContentSize({660.f, 430.f});
        m_mainLayer->addChild(m_page, 5);
        m_y = 430.f - 54.f - 8.f;
        buildSidebar();
        switch (m_pageIndex) {
            case 0: buildHome(); break;
            case 1: buildBot(); break;
            case 2: buildCreator(); break;
            case 3: buildData(); break;
            case 4: buildSettings(); break;
        }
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
        if (!Window::init(660.f, 430.f)) return false;
        setTitle("HIVE UTILITIES");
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
