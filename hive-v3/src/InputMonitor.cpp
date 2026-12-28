#include "InputMonitor.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <array>
#include <chrono>
#include <deque>
#include <string>

using namespace geode::prelude;

namespace hivev3::input {
namespace {
    constexpr char const* kEnabledKey = "hive-v4.input-monitor.enabled";

    int s_presses = 0;
    int s_releases = 0;
    std::array<bool, 2> s_jumpDown{ false, false };
    std::deque<std::chrono::steady_clock::time_point> s_recentPresses;
    PlayLayer* s_activePlayLayer = nullptr;

    void beginAttempt() {
        s_presses = 0;
        s_releases = 0;
        s_jumpDown = { false, false };
        s_recentPresses.clear();
    }

    void registerGameInput(bool down, int button, bool isPlayer1) {
        // Geometry Dash's primary jump action is button 1. This is the same
        // handleButton path used by established input/frame-analysis mods.
        if (button != 1) return;

        size_t player = isPlayer1 ? 0u : 1u;
        s_jumpDown[player] = down;

        if (down) {
            ++s_presses;
            s_recentPresses.push_back(std::chrono::steady_clock::now());
            Mod::get()->setSavedValue<int>(
                "hive-v4.session-goal.progress",
                Mod::get()->getSavedValue<int>("hive-v4.session-goal.progress", 0) + 1
            );
        } else {
            ++s_releases;
        }
    }

    int cpsNow() {
        auto now = std::chrono::steady_clock::now();
        while (!s_recentPresses.empty() &&
               now - s_recentPresses.front() > std::chrono::seconds(1)) {
            s_recentPresses.pop_front();
        }
        return static_cast<int>(s_recentPresses.size());
    }

    CCLabelBMFont* makeHudLabel(
        CCNode* parent,
        std::string const& text,
        CCPoint position,
        float scale,
        ccColor3B color,
        char const* font = "bigFont.fnt"
    ) {
        auto label = CCLabelBMFont::create(text.c_str(), font);
        if (!label) return nullptr;
        label->setAnchorPoint({0.f, .5f});
        label->setPosition(position);
        label->setScale(scale);
        label->setColor(color);
        parent->addChild(label);
        return label;
    }

    class InputMonitorHUD final : public CCLayer {
        CCLayerColor* m_jumpTile = nullptr;
        CCLabelBMFont* m_cpsLabel = nullptr;
        CCLabelBMFont* m_totalLabel = nullptr;
        CCLabelBMFont* m_releaseLabel = nullptr;
        CCLabelBMFont* m_playersLabel = nullptr;
        float m_elapsed = 0.f;

    public:
        static InputMonitorHUD* create() {
            auto node = new InputMonitorHUD();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;

            constexpr float width = 232.f;
            constexpr float height = 98.f;
            setID("hive-v4-input-monitor-hud"_spr);
            setContentSize({width, height});
            setAnchorPoint({0.f, 1.f});

            auto background = CCLayerColor::create(ccc4(8, 15, 26, 242), width, height);
            if (!background) return false;
            background->setAnchorPoint({0.f, 0.f});
            background->setPosition({0.f, 0.f});
            addChild(background);

            auto accent = CCLayerColor::create(ccc4(93, 198, 215, 255), width, 3.f);
            accent->setAnchorPoint({0.f, 0.f});
            accent->setPosition({0.f, height - 3.f});
            background->addChild(accent);

            makeHudLabel(background, "INPUT MONITOR", {12.f, 79.f}, .34f,
                ccc3(127, 215, 226));
            auto live = CCLayerColor::create(ccc4(95, 213, 169, 255), 6.f, 6.f);
            if (live) {
                live->setAnchorPoint({0.f, 0.f});
                live->setPosition({207.f, 76.f});
                background->addChild(live);
            }

            m_jumpTile = CCLayerColor::create(ccc4(34, 50, 69, 255), 88.f, 48.f);
            if (!m_jumpTile) return false;
            m_jumpTile->setAnchorPoint({0.f, 0.f});
            m_jumpTile->setPosition({10.f, 12.f});
            background->addChild(m_jumpTile);

            auto jump = CCLabelBMFont::create("JUMP", "bigFont.fnt");
            if (jump) {
                jump->setPosition({44.f, 30.f});
                jump->setScale(.43f);
                jump->setColor(ccc3(242, 247, 250));
                m_jumpTile->addChild(jump);
            }
            auto action = CCLabelBMFont::create("PRIMARY INPUT", "chatFont.fnt");
            if (action) {
                action->setPosition({44.f, 11.f});
                action->setScale(.20f);
                action->setColor(ccc3(145, 169, 187));
                m_jumpTile->addChild(action);
            }

            makeHudLabel(background, "CPS", {112.f, 57.f}, .22f,
                ccc3(147, 177, 194), "chatFont.fnt");
            makeHudLabel(background, "TOTAL", {176.f, 57.f}, .22f,
                ccc3(147, 177, 194), "chatFont.fnt");

            m_cpsLabel = makeHudLabel(background, "0", {112.f, 37.f}, .42f,
                ccc3(242, 247, 250));
            m_totalLabel = makeHudLabel(background, "0", {176.f, 37.f}, .42f,
                ccc3(242, 247, 250));
            m_releaseLabel = makeHudLabel(background, "RELEASES  0", {112.f, 17.f}, .20f,
                ccc3(145, 169, 187), "chatFont.fnt");
            m_playersLabel = makeHudLabel(background, "P1 UP   /   P2 UP", {12.f, 5.f}, .18f,
                ccc3(145, 169, 187), "chatFont.fnt");

            scheduleUpdate();
            return true;
        }

        void update(float dt) override {
            CCLayer::update(dt);
            m_elapsed += dt;
            if (m_elapsed < .05f) return;
            m_elapsed = 0.f;

            bool p1 = s_jumpDown[0];
            bool p2 = s_jumpDown[1];
            bool anyDown = p1 || p2;

            if (m_jumpTile) {
                m_jumpTile->setColor(anyDown
                    ? ccc3(43, 112, 127)
                    : ccc3(34, 50, 69));
            }

            if (m_cpsLabel) {
                auto value = fmt::format("{}", cpsNow());
                m_cpsLabel->setString(value.c_str());
            }
            if (m_totalLabel) {
                auto value = fmt::format("{}", s_presses);
                m_totalLabel->setString(value.c_str());
            }
            if (m_releaseLabel) {
                auto value = fmt::format("RELEASES  {}", s_releases);
                m_releaseLabel->setString(value.c_str());
            }
            if (m_playersLabel) {
                auto value = fmt::format("P1 {}   /   P2 {}",
                    p1 ? "DOWN" : "UP", p2 ? "DOWN" : "UP");
                m_playersLabel->setString(value.c_str());
                m_playersLabel->setColor(anyDown
                    ? ccc3(117, 220, 190)
                    : ccc3(145, 169, 187));
            }
        }
    };
}

bool isEnabled() {
    return Mod::get()->getSavedValue<bool>(kEnabledKey, true);
}

void setEnabled(bool value) {
    Mod::get()->setSavedValue<bool>(kEnabledKey, value);
}

int pressCount() {
    return s_presses;
}

int releaseCount() {
    return s_releases;
}

int currentCps() {
    return cpsNow();
}
}

class $modify(HiveInputMonitorPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        hivev3::input::beginAttempt();
        hivev3::input::s_activePlayLayer = this;

        if (!hivev3::input::isEnabled()) return;

        auto hud = hivev3::input::InputMonitorHUD::create();
        if (!hud) {
            log::error("Hive Utilities: could not create Input Monitor HUD.");
            return;
        }

        auto win = CCDirector::sharedDirector()->getWinSize();
        hud->setPosition({12.f, win.height - 28.f});
        hud->setZOrder(1000);
        hud->setVisible(true);

        // The game's own setupHasCompleted path has initialized m_uiLayer.
        // This is the established screen-space parent for gameplay HUD nodes.
        if (m_uiLayer) {
            if (auto existing = m_uiLayer->getChildByID("hive-v4-input-monitor-hud"_spr)) {
                existing->removeFromParentAndCleanup(true);
            }
            m_uiLayer->addChild(hud, 10000);
            log::info("Hive Utilities: Input Monitor attached to PlayLayer::m_uiLayer.");
        } else {
            addChild(hud, 10000);
            log::warn("Hive Utilities: m_uiLayer was null; Input Monitor attached to PlayLayer as fallback.");
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        hivev3::input::beginAttempt();
    }

    void onQuit() {
        if (hivev3::input::s_activePlayLayer == this)
            hivev3::input::s_activePlayLayer = nullptr;
        PlayLayer::onQuit();
    }
};

class $modify(HiveInputMonitorBaseGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        auto active = hivev3::input::s_activePlayLayer;
        if (!active || static_cast<GJBaseGameLayer*>(active) != this) return;
        hivev3::input::registerGameInput(down, button, isPlayer1);
    }
};
