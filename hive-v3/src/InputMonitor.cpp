#include "InputMonitor.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <array>
#include <chrono>
#include <deque>
#include <string>

using namespace geode::prelude;

namespace hivev4::input {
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

    CCLabelBMFont* makeLabel(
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
        ButtonSprite* m_jumpButton = nullptr;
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

            constexpr float width = 238.f;
            constexpr float height = 100.f;
            setID("hive-v4-input-monitor-hud"_spr);
            setContentSize({width, height});
            setAnchorPoint({0.f, 1.f});

            // Use the same nine-slice popup texture as Geometry Dash windows.
            auto background = CCScale9Sprite::create("GJ_square01.png");
            if (!background) return false;
            background->setContentSize({width, height});
            background->setAnchorPoint({0.f, 0.f});
            background->setPosition({0.f, 0.f});
            background->setOpacity(238);
            addChild(background);

            makeLabel(background, "INPUT MONITOR", {12.f, 82.f}, .42f,
                ccc3(255, 255, 255), "goldFont.fnt");

            m_jumpButton = ButtonSprite::create(
                "JUMP", "goldFont.fnt", "GJ_button_01.png", .62f
            );
            if (m_jumpButton) {
                m_jumpButton->setPosition({53.f, 45.f});
                background->addChild(m_jumpButton);
            }

            makeLabel(background, "CPS", {111.f, 62.f}, .30f,
                ccc3(255, 225, 110), "goldFont.fnt");
            makeLabel(background, "TOTAL", {178.f, 62.f}, .30f,
                ccc3(255, 225, 110), "goldFont.fnt");

            m_cpsLabel = makeLabel(background, "0", {111.f, 40.f}, .48f,
                ccc3(255, 255, 255), "bigFont.fnt");
            m_totalLabel = makeLabel(background, "0", {178.f, 40.f}, .48f,
                ccc3(255, 255, 255), "bigFont.fnt");
            m_releaseLabel = makeLabel(background, "RELEASES  0", {111.f, 20.f}, .27f,
                ccc3(230, 230, 230), "chatFont.fnt");
            m_playersLabel = makeLabel(background, "P1 UP  /  P2 UP", {12.f, 13.f}, .26f,
                ccc3(230, 230, 230), "chatFont.fnt");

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

            if (m_jumpButton) {
                m_jumpButton->setColor(anyDown
                    ? ccc3(145, 255, 155)
                    : ccc3(255, 255, 255));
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
                auto value = fmt::format("P1 {}  /  P2 {}",
                    p1 ? "DOWN" : "UP", p2 ? "DOWN" : "UP");
                m_playersLabel->setString(value.c_str());
                m_playersLabel->setColor(anyDown
                    ? ccc3(145, 255, 155)
                    : ccc3(230, 230, 230));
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

        hivev4::input::beginAttempt();
        hivev4::input::s_activePlayLayer = this;

        if (!hivev4::input::isEnabled()) return;

        auto hud = hivev4::input::InputMonitorHUD::create();
        if (!hud) {
            log::error("Hive Utilities: could not create Input Monitor HUD.");
            return;
        }

        auto win = CCDirector::sharedDirector()->getWinSize();
        hud->setPosition({12.f, win.height - 28.f});
        hud->setZOrder(1000);
        hud->setVisible(true);

        if (m_uiLayer) {
            if (auto existing = m_uiLayer->getChildByID("hive-v4-input-monitor-hud"_spr)) {
                existing->removeFromParentAndCleanup(true);
            }
            m_uiLayer->addChild(hud, 10000);
            log::info("Hive Utilities: GD-styled Input Monitor attached to m_uiLayer.");
        } else {
            addChild(hud, 10000);
            log::warn("Hive Utilities: m_uiLayer was null; HUD attached to PlayLayer as fallback.");
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        hivev4::input::beginAttempt();
    }

    void onQuit() {
        if (hivev4::input::s_activePlayLayer == this)
            hivev4::input::s_activePlayLayer = nullptr;
        PlayLayer::onQuit();
    }
};

class $modify(HiveInputMonitorBaseGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        auto active = hivev4::input::s_activePlayLayer;
        if (!active || static_cast<GJBaseGameLayer*>(active) != this) return;
        hivev4::input::registerGameInput(down, button, isPlayer1);
    }
};
