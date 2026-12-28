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

    // Geometry Dash input IDs: 1 = Jump, 2 = Left, 3 = Right.
    // Left and Right are only gameplay actions when m_isPlatformer is true.
    enum InputIndex : size_t {
        Jump = 0,
        Left = 1,
        Right = 2,
        InputCount = 3
    };

    int s_presses = 0;
    int s_releases = 0;
    bool s_platformerMode = false;
    std::array<std::array<bool, InputCount>, 2> s_pressed{};
    std::deque<std::chrono::steady_clock::time_point> s_recentPresses;
    PlayLayer* s_activePlayLayer = nullptr;

    void beginAttempt(bool platformer) {
        s_presses = 0;
        s_releases = 0;
        s_platformerMode = platformer;
        s_pressed = {};
        s_recentPresses.clear();
    }

    void registerGameInput(bool down, int button, bool isPlayer1, bool platformer) {
        if (button < 1 || button > 3) return;

        // In classic mode, only Jump is a gameplay input. 2 and 3 are the
        // platformer Left/Right actions and are ignored by the game otherwise.
        if (!platformer && button != 1) return;

        auto input = static_cast<size_t>(button - 1);
        auto player = isPlayer1 ? 0u : 1u;

        // Ignore duplicate state notifications; CPS should count actual
        // press transitions, not key-repeat or repeated state callbacks.
        if (s_pressed[player][input] == down) return;
        s_pressed[player][input] = down;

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

    ButtonSprite* makeKeySprite(std::string const& text, float scale) {
        return ButtonSprite::create(text.c_str(), "goldFont.fnt", "GJ_button_01.png", scale);
    }

    class InputMonitorHUD final : public CCLayer {
        ButtonSprite* m_jumpButton = nullptr;
        ButtonSprite* m_leftButton = nullptr;
        ButtonSprite* m_rightButton = nullptr;
        CCLabelBMFont* m_cpsLabel = nullptr;
        CCLabelBMFont* m_totalLabel = nullptr;
        CCLabelBMFont* m_releaseLabel = nullptr;
        CCLabelBMFont* m_playersLabel = nullptr;
        bool m_platformer = false;
        float m_elapsed = 0.f;

        void setKeyState(ButtonSprite* key, bool down) {
            if (key) key->setColor(down ? ccc3(145, 255, 155) : ccc3(255, 255, 255));
        }

    public:
        static InputMonitorHUD* create(bool platformer) {
            auto node = new InputMonitorHUD();
            node->m_platformer = platformer;
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;

            float width = m_platformer ? 302.f : 238.f;
            constexpr float height = 112.f;

            setID("hive-v4-input-monitor-hud"_spr);
            setContentSize({width, height});
            setAnchorPoint({0.f, 1.f});

            // Geometry Dash's own nine-slice panel and button sprites keep the HUD
            // visually consistent with the game's native menus.
            auto background = CCScale9Sprite::create("GJ_square01.png");
            if (!background) return false;
            background->setContentSize({width, height});
            background->setAnchorPoint({0.f, 0.f});
            background->setPosition({0.f, 0.f});
            background->setOpacity(238);
            addChild(background);

            makeLabel(background,
                m_platformer ? "INPUT MONITOR  /  PLATFORMER" : "INPUT MONITOR",
                {12.f, 94.f}, m_platformer ? .36f : .42f,
                ccc3(255, 255, 255), "goldFont.fnt");

            if (m_platformer) {
                m_leftButton = makeKeySprite("LEFT", .48f);
                m_jumpButton = makeKeySprite("JUMP", .48f);
                m_rightButton = makeKeySprite("RIGHT", .48f);

                if (m_leftButton) {
                    m_leftButton->setPosition({53.f, 61.f});
                    background->addChild(m_leftButton);
                }
                if (m_jumpButton) {
                    m_jumpButton->setPosition({151.f, 61.f});
                    background->addChild(m_jumpButton);
                }
                if (m_rightButton) {
                    m_rightButton->setPosition({249.f, 61.f});
                    background->addChild(m_rightButton);
                }

                makeLabel(background, "CPS", {14.f, 27.f}, .28f,
                    ccc3(255, 225, 110), "goldFont.fnt");
                m_cpsLabel = makeLabel(background, "0", {56.f, 27.f}, .36f,
                    ccc3(255, 255, 255), "bigFont.fnt");

                makeLabel(background, "TOTAL", {105.f, 27.f}, .28f,
                    ccc3(255, 225, 110), "goldFont.fnt");
                m_totalLabel = makeLabel(background, "0", {157.f, 27.f}, .36f,
                    ccc3(255, 255, 255), "bigFont.fnt");

                m_releaseLabel = makeLabel(background, "UP 0", {205.f, 27.f}, .28f,
                    ccc3(230, 230, 230), "chatFont.fnt");
                m_playersLabel = makeLabel(background, "P1 L-J-R: 000   P2: 000",
                    {14.f, 10.f}, .22f, ccc3(230, 230, 230), "chatFont.fnt");
            } else {
                m_jumpButton = makeKeySprite("JUMP", .62f);
                if (m_jumpButton) {
                    m_jumpButton->setPosition({58.f, 54.f});
                    background->addChild(m_jumpButton);
                }

                makeLabel(background, "CPS", {117.f, 67.f}, .30f,
                    ccc3(255, 225, 110), "goldFont.fnt");
                makeLabel(background, "TOTAL", {180.f, 67.f}, .30f,
                    ccc3(255, 225, 110), "goldFont.fnt");

                m_cpsLabel = makeLabel(background, "0", {117.f, 43.f}, .48f,
                    ccc3(255, 255, 255), "bigFont.fnt");
                m_totalLabel = makeLabel(background, "0", {180.f, 43.f}, .48f,
                    ccc3(255, 255, 255), "bigFont.fnt");
                m_releaseLabel = makeLabel(background, "RELEASES  0", {117.f, 20.f}, .27f,
                    ccc3(230, 230, 230), "chatFont.fnt");
                m_playersLabel = makeLabel(background, "P1 UP  /  P2 UP", {12.f, 13.f}, .26f,
                    ccc3(230, 230, 230), "chatFont.fnt");
            }

            scheduleUpdate();
            return true;
        }

        void update(float dt) override {
            CCLayer::update(dt);
            m_elapsed += dt;
            if (m_elapsed < .05f) return;
            m_elapsed = 0.f;

            const bool p1Jump = s_pressed[0][Jump];
            const bool p2Jump = s_pressed[1][Jump];
            const bool p1Left = s_pressed[0][Left];
            const bool p2Left = s_pressed[1][Left];
            const bool p1Right = s_pressed[0][Right];
            const bool p2Right = s_pressed[1][Right];

            setKeyState(m_jumpButton, p1Jump || p2Jump);
            if (m_platformer) {
                setKeyState(m_leftButton, p1Left || p2Left);
                setKeyState(m_rightButton, p1Right || p2Right);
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
                auto value = m_platformer
                    ? fmt::format("UP {}", s_releases)
                    : fmt::format("RELEASES  {}", s_releases);
                m_releaseLabel->setString(value.c_str());
            }
            if (m_playersLabel) {
                auto value = m_platformer
                    ? fmt::format("P1 L-J-R: {}{}{}   P2: {}{}{}",
                        p1Left ? "1" : "0", p1Jump ? "1" : "0", p1Right ? "1" : "0",
                        p2Left ? "1" : "0", p2Jump ? "1" : "0", p2Right ? "1" : "0")
                    : fmt::format("P1 {}  /  P2 {}",
                        p1Jump ? "DOWN" : "UP", p2Jump ? "DOWN" : "UP");
                m_playersLabel->setString(value.c_str());
                const bool anyDown = p1Jump || p2Jump || p1Left || p2Left || p1Right || p2Right;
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

bool isPlatformerMode() {
    return s_platformerMode;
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

        hivev4::input::beginAttempt(m_isPlatformer);
        hivev4::input::s_activePlayLayer = this;

        if (!hivev4::input::isEnabled()) return;

        auto hud = hivev4::input::InputMonitorHUD::create(m_isPlatformer);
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
            log::info("Hive Utilities: {} Input Monitor attached to m_uiLayer.",
                m_isPlatformer ? "Platformer" : "Classic");
        } else {
            addChild(hud, 10000);
            log::warn("Hive Utilities: m_uiLayer was null; HUD attached to PlayLayer as fallback.");
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        hivev4::input::beginAttempt(m_isPlatformer);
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

        hivev4::input::registerGameInput(
            down, button, isPlayer1, m_isPlatformer
        );
    }
};
