#include "InputMonitor.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "ModernUI.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <deque>
#include <functional>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace hive::input {
namespace {
    constexpr char const* enabledKey = "hive-v4.input-monitor.enabled";
    constexpr char const* cornerKey = "hive-v4.input-monitor.corner";
    constexpr char const* scaleKey = "hive-v4.input-monitor.scale";
    constexpr char const* positionXKey = "hive-v4.input-monitor.position-x";
    constexpr char const* positionYKey = "hive-v4.input-monitor.position-y";
    constexpr char const* lifetimePressKey = "hive-v4.stats.lifetime-presses";
    constexpr char const* bestCpsKey = "hive-v4.stats.best-cps";
    constexpr char const* bestCpsP1Key = "hive-v4.stats.best-cps-p1";
    constexpr char const* bestCpsP2Key = "hive-v4.stats.best-cps-p2";
    constexpr char const* historyKey = "hive-v4.input-monitor.history";
    constexpr char const* hudStyleKey = "hive-v4.input-monitor.style";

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
    std::array<std::array<int, InputCount>, 2> actionPressCounts{};
    std::array<std::array<int, InputCount>, 2> actionReleaseCounts{};
    std::deque<std::chrono::steady_clock::time_point> recentPresses;
    std::array<std::deque<std::chrono::steady_clock::time_point>, 2> recentPlayerPresses;
    std::deque<std::string> recentInputHistory;
    bool inputHistoryLoaded = false;
    std::chrono::steady_clock::time_point lastAnyPress{};
    float lastInputGap = 0.f;
    std::deque<float> recentInputGaps;
    std::array<std::array<std::chrono::steady_clock::time_point, InputCount>, 2> inputDownAt{};
    std::deque<float> recentHoldDurations;
    PlayLayer* activePlayLayer = nullptr;
    class InputMonitorHUD;
    InputMonitorHUD* activeHud = nullptr;
    CCNode* activeHudParent = nullptr;

    void beginAttempt(bool platformer) {
        totalPresses = 0;
        totalReleases = 0;
        platformerMode = platformer;
        pressedInputs = {};
        actionPressCounts = {};
        actionReleaseCounts = {};
        recentPresses.clear();
        recentPlayerPresses = {};
        lastAnyPress = {};
        lastInputGap = 0.f;
        recentInputGaps.clear();
        inputDownAt = {};
        recentHoldDurations.clear();
    }

    int cpsNow() {
        auto now = std::chrono::steady_clock::now();
        while (!recentPresses.empty() &&
               now - recentPresses.front() > std::chrono::seconds(1)) {
            recentPresses.pop_front();
        }
        return static_cast<int>(recentPresses.size());
    }

    int playerCpsNow(size_t player) {
        if (player >= recentPlayerPresses.size()) return 0;
        auto now = std::chrono::steady_clock::now();
        auto& samples = recentPlayerPresses[player];
        while (!samples.empty() && now - samples.front() > std::chrono::seconds(1)) {
            samples.pop_front();
        }
        return static_cast<int>(samples.size());
    }

    int configuredHudStyle() {
        auto mod = Mod::get();
        return mod ? std::clamp(mod->getSavedValue<int>(hudStyleKey, 0), 0, 2) : 0;
    }

    char const* hudStyleName(int style) {
        switch (style) {
            case 1: return "NEON";
            case 2: return "MINIMAL";
            default: return "CLASSIC";
        }
    }

    std::vector<std::string> loadHistoryVector() {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<std::vector<std::string>>(historyKey, std::vector<std::string>{})
                   : std::vector<std::string>{};
    }

    void rememberInputEvent(size_t player, size_t input, bool down) {
        auto mod = Mod::get();
        if (!mod) return;
        if (!inputHistoryLoaded) {
            for (auto const& item : loadHistoryVector()) recentInputHistory.push_back(item);
            inputHistoryLoaded = true;
        }

        static constexpr char const* actions[] = {"JUMP", "LEFT", "RIGHT"};
        const char* action = input < InputCount ? actions[input] : "UNKNOWN";
        recentInputHistory.push_back(fmt::format("{} {} {}",
            player == 0 ? "P1" : "P2", action, down ? "PRESS" : "RELEASE"));
        while (recentInputHistory.size() > 30) recentInputHistory.pop_front();

        std::vector<std::string> stored(recentInputHistory.begin(), recentInputHistory.end());
        mod->setSavedValue<std::vector<std::string>>(historyKey, stored);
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
            ++actionPressCounts[player][input];
            ++totalPresses;
            const auto now = std::chrono::steady_clock::now();
            inputDownAt[player][input] = now;
            recentPresses.push_back(now);
            recentPlayerPresses[player].push_back(now);
            if (lastAnyPress.time_since_epoch().count() != 0) {
                lastInputGap = std::chrono::duration<float, std::milli>(now - lastAnyPress).count();
                if (std::isfinite(lastInputGap) && lastInputGap >= 1.f
                    && lastInputGap <= 10000.f) {
                    recentInputGaps.push_back(lastInputGap);
                    if (recentInputGaps.size() > 60) recentInputGaps.pop_front();
                }
            }
            lastAnyPress = now;

            auto mod = Mod::get();
            if (mod) {
                int lifetime = mod->getSavedValue<int>(lifetimePressKey, 0) + 1;
                mod->setSavedValue<int>(lifetimePressKey, lifetime);
                int best = mod->getSavedValue<int>(bestCpsKey, 0);
                int current = cpsNow();
                if (current > best) mod->setSavedValue<int>(bestCpsKey, current);

                const char* playerBestKey = player == 0 ? bestCpsP1Key : bestCpsP2Key;
                const int playerBest = mod->getSavedValue<int>(playerBestKey, 0);
                const int playerCurrent = playerCpsNow(player);
                if (playerCurrent > playerBest) {
                    mod->setSavedValue<int>(playerBestKey, playerCurrent);
                }

                if (input == Jump) {
                    int progress = mod->getSavedValue<int>("hive-v4.session-goal.progress", 0) + 1;
                    mod->setSavedValue<int>("hive-v4.session-goal.progress", progress);
                }
            }
        } else {
            ++actionReleaseCounts[player][input];
            ++totalReleases;
            const auto started = inputDownAt[player][input];
            if (started.time_since_epoch().count() != 0) {
                const float heldMs = std::chrono::duration<float, std::milli>(
                    std::chrono::steady_clock::now() - started
                ).count();
                if (std::isfinite(heldMs) && heldMs >= 1.f && heldMs <= 30000.f) {
                    recentHoldDurations.push_back(heldMs);
                    if (recentHoldDurations.size() > 80) recentHoldDurations.pop_front();
                }
                inputDownAt[player][input] = {};
            }
        }
        rememberInputEvent(player, input, down);
    }

    CCLabelTTF* makeLabel(
        CCNode* parent,
        std::string const& text,
        CCPoint position,
        float scale,
        ccColor3B color,
        char const* font = "Arial",
        float maxWidth = 0.f
    ) {
        if (!parent) return nullptr;
        auto label = CCLabelTTF::create(text.c_str(), "Arial", 24.f);
        if (!label) return nullptr;
        if (maxWidth > 0.f && label->getContentSize().width > 0.f) {
            scale = std::min(scale, maxWidth / label->getContentSize().width);
        }
        label->setAnchorPoint({0.f, .5f});
        label->setPosition(position);
        label->setScale(maxWidth > 0.f && label->getContentSize().width > 0.f ? std::min(scale * 1.25f, maxWidth / label->getContentSize().width) : scale * 1.25f);
        label->setColor(color);
        parent->addChild(label);
        return label;
    }

    CCLayerColor* makeKeycap(
        CCNode* parent,
        std::string const& caption,
        CCPoint center,
        CCSize size
    ) {
        if (!parent) return nullptr;

        auto key = CCLayerColor::create(ccc4(47, 58, 78, 230), size.width, size.height);
        if (!key) return nullptr;
        key->setPosition(center);
        key->setColor(ccc3(105, 112, 125));
        key->setOpacity(215);
        parent->addChild(key, 2);

        auto label = CCLabelTTF::create(caption.c_str(), "Arial", 24.f);
        if (label) {
            label->setPosition({size.width * .5f, size.height * .5f});
            label->setScale(.76f);
            label->setColor(ccc3(255, 255, 255));
            key->addChild(label, 3);
        }
        return key;
    }

    class InputMonitorHUD final : public CCLayer {
        std::array<std::array<CCLayerColor*, InputCount>, 2> keycaps{};
        CCLabelTTF* cpsLabel = nullptr;
        CCLabelTTF* totalLabel = nullptr;
        CCLayerColor* background = nullptr;
        bool platformer = false;
        float elapsed = 0.f;

        void setKeyState(CCLayerColor* key, bool down) {
            if (!key) return;
            const int style = configuredHudStyle();
            const auto neutral = style == 1 ? ccc3(88, 65, 145)
                : style == 2 ? ccc3(85, 88, 94) : ccc3(105, 112, 125);
            const auto active = style == 1 ? ccc3(55, 205, 245)
                : style == 2 ? ccc3(255, 198, 70) : ccc3(66, 185, 102);
            key->setColor(down ? active : neutral);
            key->setOpacity(down ? 255 : (style == 2 ? 145 : 215));
        }

        void applyStyle() {
            if (background) {
                const int style = configuredHudStyle();
                background->setColor(style == 1 ? ccc3(22, 18, 42)
                    : style == 2 ? ccc3(12, 14, 18) : ccc3(30, 34, 42));
                background->setOpacity(style == 2 ? 170 : 225);
            }
            for (size_t player = 0; player < 2; ++player) {
                for (size_t input = 0; input < InputCount; ++input) {
                    setKeyState(keycaps[player][input], pressedInputs[player][input]);
                }
            }
        }

        void addStatsRow(CCNode* parent, float y) {
            makeLabel(parent, "CPS", {10.f, y}, .40f,
                ccc3(255, 220, 105), "Arial");
            cpsLabel = makeLabel(parent, "0/0", {42.f, y}, .53f,
                ccc3(255, 255, 255), "Arial", 64.f);
            makeLabel(parent, "TOTAL", {112.f, y}, .40f,
                ccc3(255, 220, 105), "Arial");
            totalLabel = makeLabel(parent, "0", {162.f, y}, .53f,
                ccc3(255, 255, 255), "Arial", 30.f);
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

            background = CCLayerColor::create(ccc4(19, 25, 38, 242), width, height);
            if (!background) return false;
            background->ignoreAnchorPointForPosition(false);
            background->setAnchorPoint({0.f, 0.f});
            background->setPosition({0.f, 0.f});
            background->setColor(ccc3(30, 34, 42));
            background->setOpacity(225);
            addChild(background);

            if (platformer) {
                constexpr float firstRowY = 76.f;
                constexpr float secondRowY = 49.f;

                makeLabel(background, "P1", {10.f, firstRowY}, .40f,
                    ccc3(255, 225, 120), "Arial");
                makeLabel(background, "P2", {10.f, secondRowY}, .40f,
                    ccc3(255, 225, 120), "Arial");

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
                    ccc3(255, 225, 120), "Arial");
                makeLabel(background, "P2", {108.f, 49.f}, .40f,
                    ccc3(255, 225, 120), "Arial");

                keycaps[0][Jump] = makeKeycap(
                    background, "JUMP", {62.f, 49.f}, {52.f, 24.f}
                );
                keycaps[1][Jump] = makeKeycap(
                    background, "JUMP", {160.f, 49.f}, {52.f, 24.f}
                );
                addStatsRow(background, 17.f);
            }

            applyStyle();
            scheduleUpdate();
            return true;
        }

        void refreshStyle() {
            applyStyle();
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
                const int current = cpsNow();
                const int best = Mod::get()->getSavedValue<int>(bestCpsKey, 0);
                auto value = fmt::format("{}/{}", current, best);
                cpsLabel->setString(value.c_str());
            }
            if (totalLabel) {
                auto value = fmt::format("{}", totalPresses);
                totalLabel->setString(value.c_str());
            }
        }
    };

    float normalizedHudX() {
        auto mod = Mod::get();
        float value = mod ? mod->getSavedValue<float>(positionXKey, -1.f) : -1.f;
        if (value >= 0.f) return std::clamp(value, 0.f, 1.f);
        const int corner = mod
            ? std::clamp(mod->getSavedValue<int>(cornerKey, 0), 0, 3)
            : 0;
        return corner == 1 || corner == 3 ? 1.f : 0.f;
    }

    float normalizedHudY() {
        auto mod = Mod::get();
        float value = mod ? mod->getSavedValue<float>(positionYKey, -1.f) : -1.f;
        if (value >= 0.f) return std::clamp(value, 0.f, 1.f);
        const int corner = mod
            ? std::clamp(mod->getSavedValue<int>(cornerKey, 0), 0, 3)
            : 0;
        return corner == 2 || corner == 3 ? 0.f : 1.f;
    }

    float configuredHudScale() {
        auto mod = Mod::get();
        return mod
            ? std::clamp(mod->getSavedValue<float>(scaleKey, 1.f), .5f, 2.f)
            : 1.f;
    }

    float fittedHudScale(CCSize bounds, CCSize hudSize, float requestedScale) {
        const float marginX = std::min(14.f, bounds.width * .05f);
        const float marginY = std::min(14.f, bounds.height * .05f);
        const float availableWidth = std::max(0.f, bounds.width - marginX * 2.f);
        const float availableHeight = std::max(0.f, bounds.height - marginY * 2.f);
        return std::min({
            std::clamp(requestedScale, .5f, 2.f),
            availableWidth / std::max(1.f, hudSize.width),
            availableHeight / std::max(1.f, hudSize.height)
        });
    }

    void applyHudTransform(InputMonitorHUD* hud, CCNode* parent) {
        if (!hud || !parent) return;
        CCSize bounds = parent->getContentSize();
        if (bounds.width <= 0.f || bounds.height <= 0.f) {
            bounds = CCDirector::sharedDirector()->getWinSize();
        }

        const CCSize hudSize = hud->getContentSize();
        const float scale = fittedHudScale(bounds, hudSize, configuredHudScale());
        hud->setScale(scale);

        const float renderedWidth = hudSize.width * scale;
        const float renderedHeight = hudSize.height * scale;
        const float maxX = std::max(0.f, bounds.width - renderedWidth);
        const float maxY = std::max(0.f, bounds.height - renderedHeight);
        const float defaultX = normalizedHudX() * maxX;
        const float defaultY = normalizedHudY() * maxY;
        const float x = std::clamp(defaultX, 0.f, maxX);
        const float y = std::clamp(defaultY, 0.f, maxY);
        hud->setPosition({x, y});
    }

    void saveHudPosition(float x, float y) {
        auto mod = Mod::get();
        if (!mod) return;
        mod->setSavedValue<float>(positionXKey, std::clamp(x, 0.f, 1.f));
        mod->setSavedValue<float>(positionYKey, std::clamp(y, 0.f, 1.f));
        if (activeHud && activeHudParent) {
            applyHudTransform(activeHud, activeHudParent);
        }
    }

    void saveHudScale(float scale) {
        auto mod = Mod::get();
        if (!mod) return;
        mod->setSavedValue<float>(scaleKey, std::clamp(scale, .5f, 2.f));
        if (activeHud && activeHudParent) {
            applyHudTransform(activeHud, activeHudParent);
        }
    }

    void resetHudLayout() {
        auto mod = Mod::get();
        if (!mod) return;
        mod->setSavedValue<float>(positionXKey, -1.f);
        mod->setSavedValue<float>(positionYKey, -1.f);
        mod->setSavedValue<float>(scaleKey, 1.f);
        mod->setSavedValue<int>(cornerKey, 0);
        if (activeHud && activeHudParent) {
            applyHudTransform(activeHud, activeHudParent);
        }
    }

    class HudPreviewArea final : public CCLayerColor {
        InputMonitorHUD* m_previewHud = nullptr;
        CCPoint m_dragOffset = CCPointZero;
        std::function<void(float, float)> m_onMove;
        bool m_dragging = false;

    public:
        static HudPreviewArea* create(
            CCSize size,
            InputMonitorHUD* previewHud,
            std::function<void(float, float)> onMove
        ) {
            auto node = new HudPreviewArea();
            if (!node) return nullptr;
            if (node->init(size, previewHud, std::move(onMove))) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init(
            CCSize size,
            InputMonitorHUD* previewHud,
            std::function<void(float, float)> onMove
        ) {
            if (!initWithColor(ccc4(37, 43, 54, 255), size.width, size.height)) return false;
            m_previewHud = previewHud;
            m_onMove = std::move(onMove);
            setTouchEnabled(true);
            if (m_previewHud) addChild(m_previewHud, 2);
            return true;
        }

        void registerWithTouchDispatcher() override {
            CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
        }

        void setPreviewState(float scale, float x, float y) {
            if (!m_previewHud) return;
            m_previewHud->setScale(scale);
            const CCSize size = m_previewHud->getContentSize();
            const float maxX = std::max(0.f, getContentSize().width - size.width * scale);
            const float maxY = std::max(0.f, getContentSize().height - size.height * scale);
            m_previewHud->setPosition({
                std::clamp(x, 0.f, 1.f) * maxX,
                std::clamp(y, 0.f, 1.f) * maxY
            });
        }

        bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
            if (!m_previewHud || !touch) return false;
            const CCPoint point = convertToNodeSpace(touch->getLocation());
            const CCPoint origin = m_previewHud->getPosition();
            const CCSize size = m_previewHud->getContentSize();
            const float scale = m_previewHud->getScale();
            const float right = origin.x + size.width * scale;
            const float top = origin.y + size.height * scale;
            if (point.x < origin.x - 8.f || point.x > right + 8.f
                || point.y < origin.y - 8.f || point.y > top + 8.f) {
                return false;
            }
            m_dragOffset = CCPoint(point.x - origin.x, point.y - origin.y);
            m_dragging = true;
            return true;
        }

        void ccTouchMoved(CCTouch* touch, CCEvent*) override {
            if (!m_dragging || !m_previewHud || !touch) return;
            const CCPoint point = convertToNodeSpace(touch->getLocation());
            const CCSize size = m_previewHud->getContentSize();
            const float scale = m_previewHud->getScale();
            const float maxX = std::max(0.f, getContentSize().width - size.width * scale);
            const float maxY = std::max(0.f, getContentSize().height - size.height * scale);
            const float x = std::clamp(point.x - m_dragOffset.x, 0.f, maxX);
            const float y = std::clamp(point.y - m_dragOffset.y, 0.f, maxY);
            m_previewHud->setPosition({x, y});
            if (m_onMove) {
                m_onMove(maxX > 0.f ? x / maxX : 0.f, maxY > 0.f ? y / maxY : 0.f);
            }
        }

        void ccTouchEnded(CCTouch*, CCEvent*) override {
            m_dragging = false;
        }

        void ccTouchCancelled(CCTouch*, CCEvent*) override {
            m_dragging = false;
        }
    };

    class InputMonitorEditorPopup final : public hive::ui::Window {
        HudPreviewArea* m_previewArea = nullptr;
        InputMonitorHUD* m_previewHud = nullptr;
        CCLabelTTF* m_sizeLabel = nullptr;
        CCSize m_gameBounds = CCSizeZero;
        float m_previewScale = 1.f;

        void addEditorButton(
            CCMenu* menu,
            char const* text,
            SEL_MenuHandler selector,
            CCPoint position
        ) {
            hive::ui::menuButton(menu, text, {116.f, 34.f}, position, this, selector);
        }

        void updatePreview() {
            if (!m_previewArea || !m_previewHud) return;
            const float requestedScale = configuredHudScale();
            const float actualScale = fittedHudScale(
                m_gameBounds, m_previewHud->getContentSize(), requestedScale
            );
            m_previewArea->setPreviewState(
                m_previewScale * actualScale, normalizedHudX(), normalizedHudY()
            );
            if (m_sizeLabel) {
                const auto value = fmt::format(
                    "SIZE: {}% | STYLE: {}",
                    static_cast<int>(std::lround(requestedScale * 100.f)),
                    hudStyleName(configuredHudStyle())
                );
                m_sizeLabel->setString(value.c_str());
            }
        }

    public:
        static InputMonitorEditorPopup* create() {
            auto node = new InputMonitorEditorPopup();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            const auto win = CCDirector::sharedDirector()->getWinSize();
            float popupWidth = std::min(560.f, std::max(360.f, win.width * .82f));
            float popupHeight = std::min(420.f, std::max(300.f, win.height * .82f));
            if (!Window::init(popupWidth, popupHeight)) return false;

            setTitle("INPUT MONITOR", "Arial", .78f, 18.f);
            setKeypadEnabled(true);

            m_gameBounds = win;
            const float aspect = win.width / std::max(1.f, win.height);
            float previewWidth = popupWidth - 48.f;
            float previewHeight = popupHeight - 168.f;
            if (previewWidth / std::max(1.f, previewHeight) > aspect) {
                previewWidth = previewHeight * aspect;
            } else {
                previewHeight = previewWidth / aspect;
            }
            previewWidth = std::max(120.f, previewWidth);
            previewHeight = std::max(68.f, previewHeight);
            m_previewScale = previewWidth / std::max(1.f, win.width);

            const float previewY = 112.f;
            const float previewX = (popupWidth - previewWidth) * .5f;
            m_previewHud = InputMonitorHUD::create(platformerMode);
            if (!m_previewHud) return false;

            m_previewArea = HudPreviewArea::create(
                {previewWidth, previewHeight},
                m_previewHud,
                [](float x, float y) { saveHudPosition(x, y); }
            );
            if (!m_previewArea) return false;
            m_previewArea->setAnchorPoint({0.f, 0.f});
            m_previewArea->setPosition({previewX, previewY});
            m_mainLayer->addChild(m_previewArea, 2);

            const float instructionY = previewY + previewHeight + 17.f;
            auto instruction = CCLabelTTF::create(
                "DRAG THE HUD TO MOVE", "Arial", 18.f
            );
            if (instruction) {
                instruction->setPosition({popupWidth * .5f, instructionY});
                instruction->setScale(.72f);
                instruction->setColor(ccc3(225, 225, 225));
                m_mainLayer->addChild(instruction, 3);
            }

            m_sizeLabel = CCLabelTTF::create("SIZE: 100%", "Arial", 24.f);
            if (m_sizeLabel) {
                m_sizeLabel->setPosition({popupWidth * .5f, 98.f});
                m_sizeLabel->setScale(.72f);
                m_sizeLabel->setColor(ccc3(255, 225, 120));
                m_mainLayer->addChild(m_sizeLabel, 3);
            }

            auto menu = CCMenu::create();
            if (menu) {
                menu->setPosition({0.f, 0.f});
                addEditorButton(menu, "SMALLER", menu_selector(InputMonitorEditorPopup::smaller),
                    {popupWidth * .24f, 42.f});
                addEditorButton(menu, "RESET", menu_selector(InputMonitorEditorPopup::resetLayout),
                    {popupWidth * .5f, 42.f});
                addEditorButton(menu, "LARGER", menu_selector(InputMonitorEditorPopup::larger),
                    {popupWidth * .76f, 42.f});
                addEditorButton(menu, "STYLE", menu_selector(InputMonitorEditorPopup::cycleStyle),
                    {popupWidth * .5f, 78.f});
                m_mainLayer->addChild(menu, 4);
            }

            updatePreview();
            return true;
        }

        void smaller(CCObject*) {
            saveHudScale(configuredHudScale() - .1f);
            updatePreview();
        }

        void larger(CCObject*) {
            saveHudScale(configuredHudScale() + .1f);
            updatePreview();
        }

        void resetLayout(CCObject*) {
            resetHudLayout();
            updatePreview();
        }

        void cycleStyle(CCObject*) {
            auto mod = Mod::get();
            if (!mod) return;
            mod->setSavedValue<int>(hudStyleKey, (configuredHudStyle() + 1) % 3);
            if (activeHud) activeHud->refreshStyle();
            if (m_previewHud) m_previewHud->refreshStyle();
            updatePreview();
        }
    };
    class InputHistoryPopup final : public hive::ui::Window {
    public:
        static InputHistoryPopup* create() {
            auto node = new InputHistoryPopup();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            const auto win = CCDirector::sharedDirector()->getWinSize();
            const float width = std::min(500.f, std::max(350.f, win.width * .82f));
            const float height = std::min(390.f, std::max(300.f, win.height * .82f));
            if (!Window::init(width, height)) return false;

            setTitle("INPUT MONITOR PRO", "Arial", .76f, 16.f);
            setKeypadEnabled(true);

            const int p1 = playerCpsNow(0);
            const int p2 = playerCpsNow(1);
            auto mod = Mod::get();
            const int p1Best = mod ? mod->getSavedValue<int>(bestCpsP1Key, 0) : 0;
            const int p2Best = mod ? mod->getSavedValue<int>(bestCpsP2Key, 0) : 0;
            const auto gapText = lastInputGap > 0.f
                ? fmt::format("LAST INPUT GAP: {:.1f} ms", lastInputGap)
                : "LAST INPUT GAP: --";

            makeLabel(m_mainLayer, fmt::format("P1 CPS: {}  |  BEST: {}", p1, p1Best),
                {24.f, height - 62.f}, .46f, ccc3(255, 255, 255), "Arial");
            makeLabel(m_mainLayer, fmt::format("P2 CPS: {}  |  BEST: {}", p2, p2Best),
                {24.f, height - 88.f}, .46f, ccc3(255, 255, 255), "Arial");
            makeLabel(m_mainLayer, fmt::format("GLOBAL: {}/{}  |  TOTAL: {}",
                cpsNow(), mod ? mod->getSavedValue<int>(bestCpsKey, 0) : 0, totalPresses),
                {24.f, height - 114.f}, .46f, ccc3(255, 225, 120), "Arial");
            makeLabel(m_mainLayer, gapText,
                {24.f, height - 140.f}, .44f, ccc3(180, 220, 255), "Arial");

            makeLabel(m_mainLayer, "RECENT INPUT EVENTS",
                {24.f, height - 180.f}, .48f, ccc3(255, 225, 120), "Arial");
            auto history = loadHistoryVector();
            if (history.empty()) {
                makeLabel(m_mainLayer, "No registered inputs yet.",
                    {24.f, height - 210.f}, .43f, ccc3(200, 200, 200), "Arial");
            } else {
                const size_t count = std::min<size_t>(8, history.size());
                for (size_t row = 0; row < count; ++row) {
                    const auto& item = history[history.size() - 1 - row];
                    makeLabel(m_mainLayer, item,
                        {24.f, height - 210.f - static_cast<float>(row) * 21.f},
                        .42f, ccc3(235, 235, 235), "Arial",
                        width - 48.f);
                }
            }
            return true;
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

int playerCps(int player) {
    return player >= 0 && player < 2 ? playerCpsNow(static_cast<size_t>(player)) : 0;
}

int playerBestCps(int player) {
    auto mod = Mod::get();
    if (!mod || player < 0 || player > 1) return 0;
    return mod->getSavedValue<int>(player == 0 ? bestCpsP1Key : bestCpsP2Key, 0);
}

float lastInputGapMs() {
    return lastInputGap;
}

RhythmStats rhythmStats() {
    RhythmStats result;
    result.recentGaps.assign(recentInputGaps.begin(), recentInputGaps.end());
    result.samples = static_cast<int>(result.recentGaps.size());
    if (result.recentGaps.empty()) return result;

    auto sorted = result.recentGaps;
    std::sort(sorted.begin(), sorted.end());
    const float total = std::accumulate(sorted.begin(), sorted.end(), 0.f);
    result.averageGapMs = total / static_cast<float>(sorted.size());
    result.fastestGapMs = sorted.front();
    result.slowestGapMs = sorted.back();
    const size_t middle = sorted.size() / 2;
    result.medianGapMs = sorted.size() % 2
        ? sorted[middle]
        : (sorted[middle - 1] + sorted[middle]) * .5f;

    float squared = 0.f;
    for (float value : sorted) {
        const float delta = value - result.averageGapMs;
        squared += delta * delta;
    }
    result.deviationMs = std::sqrt(squared / static_cast<float>(sorted.size()));
    result.consistencyPercent = result.averageGapMs > 0.f
        ? std::clamp(100.f - (result.deviationMs / result.averageGapMs) * 100.f, 0.f, 100.f)
        : 0.f;
    return result;
}

HoldStats holdStats() {
    HoldStats result;
    result.recentDurations.assign(recentHoldDurations.begin(), recentHoldDurations.end());
    result.samples = static_cast<int>(result.recentDurations.size());
    if (result.recentDurations.empty()) return result;

    auto sorted = result.recentDurations;
    std::sort(sorted.begin(), sorted.end());
    result.averageMs = std::accumulate(sorted.begin(), sorted.end(), 0.f)
        / static_cast<float>(sorted.size());
    result.shortestMs = sorted.front();
    result.longestMs = sorted.back();
    const size_t middle = sorted.size() / 2;
    result.medianMs = sorted.size() % 2
        ? sorted[middle]
        : (sorted[middle - 1] + sorted[middle]) * .5f;

    float squared = 0.f;
    for (float value : sorted) {
        const float delta = value - result.averageMs;
        squared += delta * delta;
    }
    result.deviationMs = std::sqrt(squared / static_cast<float>(sorted.size()));
    return result;
}

InputBreakdownStats breakdownStats() {
    InputBreakdownStats result;
    result.pressCounts = actionPressCounts;
    result.releaseCounts = actionReleaseCounts;
    for (size_t player = 0; player < 2; ++player) {
        for (size_t input = 0; input < InputCount; ++input) {
            result.totalPresses += actionPressCounts[player][input];
            result.totalReleases += actionReleaseCounts[player][input];
        }
    }
    return result;
}

std::vector<std::string> inputHistory() {
    return loadHistoryVector();
}

int hudStyle() {
    return configuredHudStyle();
}

void resetLifetimeStats() {
    auto mod = Mod::get();
    if (mod) {
        mod->setSavedValue<int>(lifetimePressKey, 0);
        mod->setSavedValue<int>(bestCpsKey, 0);
        mod->setSavedValue<int>(bestCpsP1Key, 0);
        mod->setSavedValue<int>(bestCpsP2Key, 0);
    }
    totalPresses = 0;
    totalReleases = 0;
    recentPresses.clear();
    recentPlayerPresses = {};
    lastAnyPress = {};
    lastInputGap = 0.f;
    recentInputGaps.clear();
    inputDownAt = {};
    recentHoldDurations.clear();
    pressedInputs = {};
    actionPressCounts = {};
    actionReleaseCounts = {};
}

int hudCorner() {
    return std::clamp(Mod::get()->getSavedValue<int>(cornerKey, 0), 0, 3);
}

void setHudCorner(int corner) {
    auto mod = Mod::get();
    if (!mod) return;
    mod->setSavedValue<int>(cornerKey, std::clamp(corner, 0, 3));
    mod->setSavedValue<float>(positionXKey, -1.f);
    mod->setSavedValue<float>(positionYKey, -1.f);
    if (activeHud && activeHudParent) applyHudTransform(activeHud, activeHudParent);
}

void openEditor() {
    if (auto popup = InputMonitorEditorPopup::create()) {
        popup->show();
    }
}

void openHistory() {
    if (auto popup = InputHistoryPopup::create()) {
        popup->show();
    }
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
        if (auto existing = hudParent->getChildByID("hive-v4-input-monitor-hud"_spr)) {
            existing->removeFromParentAndCleanup(true);
        }
        hive::input::activeHud = hud;
        hive::input::activeHudParent = hudParent;
        hive::input::applyHudTransform(hud, hudParent);
        hud->setZOrder(1000);
        hud->setVisible(true);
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
        if (hive::input::activePlayLayer == this) {
            hive::input::activePlayLayer = nullptr;
            hive::input::activeHud = nullptr;
            hive::input::activeHudParent = nullptr;
        }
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

class $modify(HiveInputMonitorPauseLayer, PauseLayer) {
    static void onModify(auto& self) {
        (void)self.setHookPriorityAfterPost("PauseLayer::customSetup", "geode.node-ids");
    }

    void customSetup() {
        PauseLayer::customSetup();

        auto menu = typeinfo_cast<CCMenu*>(getChildByIDRecursive("right-button-menu"));
        if (!menu) {
            menu = typeinfo_cast<CCMenu*>(getChildByIDRecursive("left-button-menu"));
        }
        if (!menu) {
            log::warn("Hive Utilities: pause menu button container was not found.");
            return;
        }
        if (menu->getChildByID("hive-input-monitor-editor-button"_spr)) return;

        auto item = hive::ui::button(menu, "HIVE HUD", {88.f, 32.f},
            {menu->getContentSize().width * .5f, 20.f},
            [this](geode::Button*) { openInputMonitorEditor(nullptr); }, false, true);
        if (item) item->setID("hive-input-monitor-editor-button"_spr);
    }

    void openInputMonitorEditor(CCObject*) {
        hive::input::openEditor();
    }
};
