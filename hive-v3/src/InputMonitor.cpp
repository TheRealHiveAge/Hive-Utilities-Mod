#include "InputMonitor.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <array>
#include <chrono>
#include <deque>
#include <string>

using namespace geode::prelude;

namespace hive::input {
namespace {
    constexpr char const* enabledKey = "hive-v4.input-monitor.enabled";

    enum InputIndex : size_t {
        Jump = 0,
        Left = 1,
        Right = 2,
        InputCount = 3
    };

    int totalPresses = 0;
    int totalReleases = 0;
    bool platformerMode = false;
    std::array<std::array<bool, InputCount>, 2> pressedInputs{};
    std::deque<std::chrono::steady_clock::time_point> recentPresses;
    PlayLayer* activePlayLayer = nullptr;

    void beginAttempt(bool platformer) {
        totalPresses = 0;
        totalReleases = 0;
        platformerMode = platformer;
        pressedInputs = {};
        recentPresses.clear();
    }

    void registerGameInput(bool down, int button, bool isPlayer1, bool platformer) {
        if (button < 1 || button > 3) return;

        if (!platformer && button != 1) return;

        auto input = static_cast<size_t>(button - 1);
        auto player = isPlayer1 ? 0u : 1u;

        if (pressedInputs[player][input] == down) return;
        pressedInputs[player][input] = down;

        if (down) {
            ++totalPresses;
            recentPresses.push_back(std::chrono::steady_clock::now());
            Mod::get()->setSavedValue<int>(
                "hive-v4.session-goal.progress",
                Mod::get()->getSavedValue<int>("hive-v4.session-goal.progress", 0) + 1
            );
        } else {
            ++totalReleases;
        }
    }

    int cpsNow() {
        auto now = std::chrono::steady_clock::now();
        while (!recentPresses.empty() &&
               now - recentPresses.front() > std::chrono::seconds(1)) {
            recentPresses.pop_front();
        }
        return static_cast<int>(recentPresses.size());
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
        ButtonSprite* jumpButton = nullptr;
        ButtonSprite* leftButton = nullptr;
        ButtonSprite* rightButton = nullptr;
        CCLabelBMFont* cpsLabel = nullptr;
        CCLabelBMFont* totalLabel = nullptr;
        CCLabelBMFont* releaseLabel = nullptr;
        CCLabelBMFont* playersLabel = nullptr;
        bool platformer = false;
        float elapsed = 0.f;

        void setKeyState(ButtonSprite* key, bool down) {
            if (key) key->setColor(down ? ccc3(145, 255, 155) : ccc3(255, 255, 255));
        }

    public:
        static InputMonitorHUD* create(bool platformer) {
            auto node = new InputMonitorHUD();
            node->platformer = platformer;
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;

            float width = platformer ? 302.f : 238.f;
            constexpr float height = 112.f;

            setID("hive-v4-input-monitor-hud"_spr);
            setContentSize({width, height});
            setAnchorPoint({0.f, 1.f});

            auto background = CCScale9Sprite::create("GJ_square01.png");
            if (!background) return false;
            background->setContentSize({width, height});
            background->setAnchorPoint({0.f, 0.f});
            background->setPosition({0.f, 0.f});
            background->setOpacity(238);
            addChild(background);

            makeLabel(background,
                platformer ? "INPUT MONITOR  /  PLATFORMER" : "INPUT MONITOR",
                {12.f, 94.f}, platformer ? .36f : .42f,
                ccc3(255, 255, 255), "goldFont.fnt");

            if (platformer) {
                leftButton = makeKeySprite("LEFT", .48f);
                jumpButton = makeKeySprite("JUMP", .48f);
                rightButton = makeKeySprite("RIGHT", .48f);

                if (leftButton) {
                    leftButton->setPosition({53.f, 61.f});
                    background->addChild(leftButton);
                }
                if (jumpButton) {
                    jumpButton->setPosition({151.f, 61.f});
                    background->addChild(jumpButton);
                }
                if (rightButton) {
                    rightButton->setPosition({249.f, 61.f});
                    background->addChild(rightButton);
                }

                makeLabel(background, "CPS", {14.f, 27.f}, .28f,
                    ccc3(255, 225, 110), "goldFont.fnt");
                cpsLabel = makeLabel(background, "0", {56.f, 27.f}, .36f,
                    ccc3(255, 255, 255), "bigFont.fnt");

                makeLabel(background, "TOTAL", {105.f, 27.f}, .28f,
                    ccc3(255, 225, 110), "goldFont.fnt");
                totalLabel = makeLabel(background, "0", {157.f, 27.f}, .36f,
                    ccc3(255, 255, 255), "bigFont.fnt");

                releaseLabel = makeLabel(background, "UP 0", {205.f, 27.f}, .28f,
                    ccc3(230, 230, 230), "chatFont.fnt");
                playersLabel = makeLabel(background, "P1 L-J-R: 000   P2: 000",
                    {14.f, 10.f}, .22f, ccc3(230, 230, 230), "chatFont.fnt");
            } else {
                jumpButton = makeKeySprite("JUMP", .62f);
                if (jumpButton) {
                    jumpButton->setPosition({58.f, 54.f});
                    background->addChild(jumpButton);
                }

                makeLabel(background, "CPS", {117.f, 67.f}, .30f,
                    ccc3(255, 225, 110), "goldFont.fnt");
                makeLabel(background, "TOTAL", {180.f, 67.f}, .30f,
                    ccc3(255, 225, 110), "goldFont.fnt");

                cpsLabel = makeLabel(background, "0", {117.f, 43.f}, .48f,
                    ccc3(255, 255, 255), "bigFont.fnt");
                totalLabel = makeLabel(background, "0", {180.f, 43.f}, .48f,
                    ccc3(255, 255, 255), "bigFont.fnt");
                releaseLabel = makeLabel(background, "RELEASES  0", {117.f, 20.f}, .27f,
                    ccc3(230, 230, 230), "chatFont.fnt");
                playersLabel = makeLabel(background, "P1 UP  /  P2 UP", {12.f, 13.f}, .26f,
                    ccc3(230, 230, 230), "chatFont.fnt");
            }

            scheduleUpdate();
            return true;
        }

        void update(float dt) override {
            CCLayer::update(dt);
            elapsed += dt;
            if (elapsed < .05f) return;
            elapsed = 0.f;

            const bool p1Jump = pressedInputs[0][Jump];
            const bool p2Jump = pressedInputs[1][Jump];
            const bool p1Left = pressedInputs[0][Left];
            const bool p2Left = pressedInputs[1][Left];
            const bool p1Right = pressedInputs[0][Right];
            const bool p2Right = pressedInputs[1][Right];

            setKeyState(jumpButton, p1Jump || p2Jump);
            if (platformer) {
                setKeyState(leftButton, p1Left || p2Left);
                setKeyState(rightButton, p1Right || p2Right);
            }

            if (cpsLabel) {
                auto value = fmt::format("{}", cpsNow());
                cpsLabel->setString(value.c_str());
            }
            if (totalLabel) {
                auto value = fmt::format("{}", totalPresses);
                totalLabel->setString(value.c_str());
            }
            if (releaseLabel) {
                auto value = platformer
                    ? fmt::format("UP {}", totalReleases)
                    : fmt::format("RELEASES  {}", totalReleases);
                releaseLabel->setString(value.c_str());
            }
            if (playersLabel) {
                auto value = platformer
                    ? fmt::format("P1 L-J-R: {}{}{}   P2: {}{}{}",
                        p1Left ? "1" : "0", p1Jump ? "1" : "0", p1Right ? "1" : "0",
                        p2Left ? "1" : "0", p2Jump ? "1" : "0", p2Right ? "1" : "0")
                    : fmt::format("P1 {}  /  P2 {}",
                        p1Jump ? "DOWN" : "UP", p2Jump ? "DOWN" : "UP");
                playersLabel->setString(value.c_str());
                const bool anyDown = p1Jump || p2Jump || p1Left || p2Left || p1Right || p2Right;
                playersLabel->setColor(anyDown
                    ? ccc3(145, 255, 155)
                    : ccc3(230, 230, 230));
            }
        }
    };
}

bool isEnabled() {
    return Mod::get()->getSavedValue<bool>(enabledKey, true);
}

void setEnabled(bool value) {
    Mod::get()->setSavedValue<bool>(enabledKey, value);
}

bool isPlatformerMode() {
    return platformerMode;
}

int pressCount() {
    return totalPresses;
}

int releaseCount() {
    return totalReleases;
}

int currentCps() {
    return cpsNow();
}
}

class $modify(HiveInputMonitorPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        hive::input::beginAttempt(m_isPlatformer);
        hive::input::activePlayLayer = this;

        if (!hive::input::isEnabled()) return;

        auto hud = hive::input::InputMonitorHUD::create(m_isPlatformer);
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
        hive::input::beginAttempt(m_isPlatformer);
    }

    void onQuit() {
        if (hive::input::activePlayLayer == this)
            hive::input::activePlayLayer = nullptr;
        PlayLayer::onQuit();
    }
};

class $modify(HiveInputMonitorBaseGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        auto active = hive::input::activePlayLayer;
        if (!active || static_cast<GJBaseGameLayer*>(active) != this) return;

        hive::input::registerGameInput(
            down, button, isPlayer1, m_isPlatformer
        );
    }
};
