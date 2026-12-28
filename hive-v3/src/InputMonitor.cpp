#include "InputMonitor.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <deque>
#include <string>

using namespace geode::prelude;

namespace hive::input {
namespace {
    constexpr char const* enabledKey = "hive-v4.input-monitor.enabled";
    constexpr char const* cornerKey = "hive-v4.input-monitor.corner";
    constexpr char const* lifetimePressKey = "hive-v4.stats.lifetime-presses";
    constexpr char const* bestCpsKey = "hive-v4.stats.best-cps";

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

    int cpsNow() {
        auto now = std::chrono::steady_clock::now();
        while (!recentPresses.empty() &&
               now - recentPresses.front() > std::chrono::seconds(1)) {
            recentPresses.pop_front();
        }
        return static_cast<int>(recentPresses.size());
    }

    void registerGameInput(bool down, int button, bool isPlayer1, bool platformer) {
        auto mod = Mod::get();
        if (!mod || !mod->getSavedValue<bool>("hive-v4.modules.enabled", true)) return;
        if (button < 1 || button > 3) return;
        if (!platformer && button != 1) return;

        auto input = static_cast<size_t>(button - 1);
        auto player = isPlayer1 ? 0u : 1u;

        if (pressedInputs[player][input] == down) return;
        pressedInputs[player][input] = down;

        if (down) {
            ++totalPresses;
            recentPresses.push_back(std::chrono::steady_clock::now());

            auto mod = Mod::get();
            if (mod) {
                int lifetime = mod->getSavedValue<int>(lifetimePressKey, 0) + 1;
                mod->setSavedValue<int>(lifetimePressKey, lifetime);
                int best = mod->getSavedValue<int>(bestCpsKey, 0);
                int current = cpsNow();
                if (current > best) mod->setSavedValue<int>(bestCpsKey, current);

                if (input == Jump) {
                    int progress = mod->getSavedValue<int>("hive-v4.session-goal.progress", 0) + 1;
                    mod->setSavedValue<int>("hive-v4.session-goal.progress", progress);
                }
            }
        } else {
            ++totalReleases;
        }
    }

    CCLabelBMFont* makeLabel(
        CCNode* parent,
        std::string const& text,
        CCPoint position,
        float scale,
        ccColor3B color,
        char const* font = "bigFont.fnt",
        float maxWidth = 0.f
    ) {
        if (!parent) return nullptr;
        auto label = CCLabelBMFont::create(text.c_str(), font);
        if (!label) return nullptr;
        if (maxWidth > 0.f && label->getContentSize().width > 0.f) {
            scale = std::min(scale, maxWidth / label->getContentSize().width);
        }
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

    CCScale9Sprite* makeKeycap(
        CCNode* parent,
        std::string const& caption,
        CCPoint center,
        CCSize size
    ) {
        if (!parent) return nullptr;

        auto key = CCScale9Sprite::create("square02b_small.png");
        if (!key) return nullptr;
        key->setContentSize(size);
        key->setPosition(center);
        key->setColor(ccc3(105, 112, 125));
        key->setOpacity(215);
        parent->addChild(key, 2);

        auto label = CCLabelBMFont::create(caption.c_str(), "chatFont.fnt");
        if (label) {
            label->setPosition({size.width * .5f, size.height * .5f});
            label->setScale(.46f);
            label->setColor(ccc3(255, 255, 255));
            key->addChild(label, 3);
        }
        return key;
    }

    class InputMonitorHUD final : public CCLayer {
        std::array<std::array<CCScale9Sprite*, InputCount>, 2> keycaps{};
        CCLabelBMFont* cpsLabel = nullptr;
        CCLabelBMFont* totalLabel = nullptr;
        bool platformer = false;
        float elapsed = 0.f;

        void setKeyState(CCScale9Sprite* key, bool down) {
            if (!key) return;
            key->setColor(down ? ccc3(66, 185, 102) : ccc3(105, 112, 125));
            key->setOpacity(down ? 255 : 215);
        }

        void addStatsRow(CCNode* parent, float y) {
            makeLabel(parent, "CPS", {10.f, y}, .40f,
                ccc3(255, 220, 105), "goldFont.fnt");
            cpsLabel = makeLabel(parent, "0", {45.f, y}, .53f,
                ccc3(255, 255, 255), "bigFont.fnt", 50.f);
            makeLabel(parent, "TOTAL", {104.f, y}, .40f,
                ccc3(255, 220, 105), "goldFont.fnt");
            totalLabel = makeLabel(parent, "0", {158.f, y}, .53f,
                ccc3(255, 255, 255), "bigFont.fnt", 34.f);
        }

    public:
        static InputMonitorHUD* create(bool platformer) {
            auto node = new InputMonitorHUD();
            if (!node) return nullptr;
            node->platformer = platformer;
            if (node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;

            const float width = 202.f;
            const float height = platformer ? 100.f : 72.f;
            setID("hive-v4-input-monitor-hud"_spr);
            setContentSize({width, height});
            setAnchorPoint({0.f, 1.f});

            auto background = CCScale9Sprite::create("GJ_square01.png");
            if (!background) return false;
            background->setContentSize({width, height});
            background->setAnchorPoint({0.f, 0.f});
            background->setPosition({0.f, 0.f});
            background->setColor(ccc3(30, 34, 42));
            background->setOpacity(225);
            addChild(background);

            if (platformer) {
                constexpr float firstRowY = 76.f;
                constexpr float secondRowY = 49.f;

                makeLabel(background, "P1", {10.f, firstRowY}, .40f,
                    ccc3(255, 225, 120), "goldFont.fnt");
                makeLabel(background, "P2", {10.f, secondRowY}, .40f,
                    ccc3(255, 225, 120), "goldFont.fnt");

                const std::array<float, InputCount> xPositions{58.f, 106.f, 156.f};
                const std::array<std::string, InputCount> captions{"LEFT", "JUMP", "RIGHT"};
                const std::array<CCSize, InputCount> sizes{
                    CCSize{43.f, 22.f}, CCSize{45.f, 22.f}, CCSize{45.f, 22.f}
                };

                for (size_t input = 0; input < InputCount; ++input) {
                    keycaps[0][input] = makeKeycap(
                        background, captions[input], {xPositions[input], firstRowY}, sizes[input]
                    );
                    keycaps[1][input] = makeKeycap(
                        background, captions[input], {xPositions[input], secondRowY}, sizes[input]
                    );
                }
                addStatsRow(background, 18.f);
            } else {
                makeLabel(background, "P1", {10.f, 49.f}, .40f,
                    ccc3(255, 225, 120), "goldFont.fnt");
                makeLabel(background, "P2", {108.f, 49.f}, .40f,
                    ccc3(255, 225, 120), "goldFont.fnt");

                keycaps[0][Jump] = makeKeycap(
                    background, "JUMP", {62.f, 49.f}, {52.f, 24.f}
                );
                keycaps[1][Jump] = makeKeycap(
                    background, "JUMP", {160.f, 49.f}, {52.f, 24.f}
                );
                addStatsRow(background, 17.f);
            }

            scheduleUpdate();
            return true;
        }

        void update(float dt) override {
            CCLayer::update(dt);
            elapsed += dt;
            if (elapsed < .05f) return;
            elapsed = 0.f;

            const size_t visibleInputs = platformer ? InputCount : 1;
            for (size_t player = 0; player < 2; ++player) {
                for (size_t input = 0; input < visibleInputs; ++input) {
                    setKeyState(keycaps[player][input], pressedInputs[player][input]);
                }
            }

            if (cpsLabel) {
                auto value = fmt::format("{}", cpsNow());
                cpsLabel->setString(value.c_str());
            }
            if (totalLabel) {
                auto value = fmt::format("{}", totalPresses);
                totalLabel->setString(value.c_str());
            }
        }
    };
}

bool isEnabled() {
    auto mod = Mod::get();
    return mod
        && mod->getSavedValue<bool>("hive-v4.modules.enabled", true)
        && mod->getSavedValue<bool>(enabledKey, true);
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

int lifetimePressCount() {
    return Mod::get()->getSavedValue<int>(lifetimePressKey, 0);
}

int bestCps() {
    return Mod::get()->getSavedValue<int>(bestCpsKey, 0);
}

void resetLifetimeStats() {
    Mod::get()->setSavedValue<int>(lifetimePressKey, 0);
    Mod::get()->setSavedValue<int>(bestCpsKey, 0);
    totalPresses = 0;
    totalReleases = 0;
    recentPresses.clear();
    pressedInputs = {};
}

int hudCorner() {
    return std::clamp(Mod::get()->getSavedValue<int>(cornerKey, 0), 0, 3);
}

void setHudCorner(int corner) {
    Mod::get()->setSavedValue<int>(cornerKey, std::clamp(corner, 0, 3));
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

        CCNode* hudParent = m_uiLayer
            ? static_cast<CCNode*>(m_uiLayer)
            : static_cast<CCNode*>(this);
        CCSize bounds = hudParent->getContentSize();
        if (bounds.width <= 0.f || bounds.height <= 0.f) {
            bounds = CCDirector::sharedDirector()->getWinSize();
        }

        constexpr float preferredMargin = 14.f;
        const float marginX = std::min(preferredMargin, bounds.width * .05f);
        const float marginY = std::min(preferredMargin, bounds.height * .05f);
        const CCSize hudSize = hud->getContentSize();
        const float availableWidth = std::max(0.f, bounds.width - marginX * 2.f);
        const float availableHeight = std::max(0.f, bounds.height - marginY * 2.f);
        const float fitScale = std::min({
            1.f,
            availableWidth / std::max(1.f, hudSize.width),
            availableHeight / std::max(1.f, hudSize.height)
        });
        hud->setScale(fitScale);

        const float renderedWidth = hudSize.width * fitScale;
        const float renderedHeight = hudSize.height * fitScale;
        const float maxX = std::max(0.f, bounds.width - renderedWidth);
        const float maxY = std::max(0.f, bounds.height - renderedHeight);
        const int corner = hive::input::hudCorner();
        const bool right = corner == 1 || corner == 3;
        const bool bottom = corner == 2 || corner == 3;
        const float requestedX = right
            ? bounds.width - renderedWidth - marginX
            : marginX;
        const float requestedY = bottom
            ? marginY
            : bounds.height - renderedHeight - marginY;

        // CCLayer ignores its anchor point for positioning, so place its origin explicitly.
        hud->setPosition({
            std::clamp(requestedX, 0.f, maxX),
            std::clamp(requestedY, 0.f, maxY)
        });
        hud->setZOrder(1000);
        hud->setVisible(true);

        if (auto existing = hudParent->getChildByID("hive-v4-input-monitor-hud"_spr)) {
            existing->removeFromParentAndCleanup(true);
        }
        hudParent->addChild(hud, 10000);
        log::info("Hive Utilities: {} Input Monitor attached to {}.",
            m_isPlatformer ? "Platformer" : "Classic",
            m_uiLayer ? "m_uiLayer" : "PlayLayer fallback");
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
