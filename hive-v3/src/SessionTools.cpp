#include "SessionTools.hpp"

#include "ModernUI.hpp"
#include "GameplayTools.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr char const* goalTargetKey = "hive-v4.session-goal.target";
    constexpr char const* goalProgressKey = "hive-v4.session-goal.progress";
    constexpr char const* milestoneAlertsKey = "hive-v4.session.milestone-alerts";
    constexpr char const* modulesEnabledKey = "hive-v4.modules.enabled";

    int savedInt(char const* key, int fallback = 0) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<int>(key, fallback) : fallback;
    }

    void saveInt(char const* key, int value) {
        if (auto mod = Mod::get()) mod->setSavedValue<int>(key, value);
    }

    bool savedBool(char const* key, bool fallback) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<bool>(key, fallback) : fallback;
    }

    void saveBool(char const* key, bool value) {
        if (auto mod = Mod::get()) mod->setSavedValue<bool>(key, value);
    }

    int normalizedTarget(int value) {
        return std::clamp(value, 25, 10000);
    }

    void setGoalTarget(int target) {
        saveInt(goalTargetKey, normalizedTarget(target));
        saveInt(goalProgressKey, 0);
    }

    class MilestoneBanner final : public CCLayer {
    public:
        bool init(int progress) {
            if (!CCLayer::init()) return false;

            setContentSize({310.f, 56.f});
            setID("hive-v4-milestone-banner"_spr);

            auto background = CCLayerColor::create(
                ccc4(18, 25, 39, 245), 310.f, 56.f
            );
            if (!background) return false;
            background->ignoreAnchorPointForPosition(false);
            background->setAnchorPoint({0.f, 0.f});
            background->setPosition({0.f, 0.f});
            addChild(background);

            auto accent = CCLayerColor::create(hive::ui::accent(), 4.f, 56.f);
            if (accent) {
                accent->ignoreAnchorPointForPosition(false);
                accent->setAnchorPoint({0.f, 0.f});
                accent->setPosition({0.f, 0.f});
                addChild(accent, 1);
            }

            hive::ui::label(this, "PROGRESS MILESTONE", {17.f, 39.f},
                10.f, ccc3(155, 171, 196));
            hive::ui::label(this, fmt::format("{}% reached", progress),
                {17.f, 17.f}, 17.f, ccc3(244, 247, 255));
            return true;
        }

        void dismiss() {
            removeFromParentAndCleanup(true);
        }
    };

    class GoalManagerPopup final : public hive::ui::Window {
        CCLabelTTF* m_targetLabel = nullptr;
        CCLabelTTF* m_progressLabel = nullptr;
        CCLayerColor* m_progressFill = nullptr;
        CCLayerColor* m_progressRail = nullptr;
        float m_barWidth = 0.f;

        void refresh() {
            const int target = normalizedTarget(savedInt(goalTargetKey, 100));
            const int progress = std::max(0, savedInt(goalProgressKey, 0));
            const float ratio = std::clamp(
                static_cast<float>(progress) / static_cast<float>(target), 0.f, 1.f
            );

            if (m_targetLabel) {
                const auto value = fmt::format("{} JUMP INPUTS", target);
                m_targetLabel->setString(value.c_str());
            }
            if (m_progressLabel) {
                const auto value = fmt::format(
                    "{} / {}  |  {:.1f}%", progress, target,
                    100.f * static_cast<float>(progress) / static_cast<float>(target)
                );
                m_progressLabel->setString(value.c_str());
            }
            if (m_progressFill) {
                m_progressFill->setContentSize({
                    std::max(1.f, m_barWidth * ratio), 10.f
                });
            }
        }

        void adjust(int delta) {
            const int current = normalizedTarget(savedInt(goalTargetKey, 100));
            setGoalTarget(current + delta);
            refresh();
        }

        void choose(int target) {
            setGoalTarget(target);
            refresh();
        }

        void resetProgress() {
            saveInt(goalProgressKey, 0);
            refresh();
        }

        void toggleAlerts() {
            const bool next = !savedBool(milestoneAlertsKey, true);
            saveBool(milestoneAlertsKey, next);
            refresh();
        }

    public:
        static GoalManagerPopup* create() {
            auto node = new GoalManagerPopup();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            const auto screen = CCDirector::sharedDirector()->getWinSize();
            const float width = std::clamp(screen.width * .76f, 420.f, 560.f);
            const float height = std::clamp(screen.height * .72f, 340.f, 430.f);
            if (!Window::init(width, height)) return false;

            setTitle("SESSION GOAL CENTER");
            hive::ui::label(m_mainLayer, "Choose a target for your next input session.",
                {width * .5f, height - 83.f}, 12.f, ccc3(155, 171, 196),
                {.5f, .5f}, width - 60.f);

            m_targetLabel = hive::ui::label(m_mainLayer, "100 JUMP INPUTS",
                {width * .5f, height - 128.f}, 24.f,
                ccc3(242, 245, 255), {.5f, .5f});

            m_progressLabel = hive::ui::label(m_mainLayer, "0 / 100  |  0.0%",
                {width * .5f, height - 157.f}, 11.f,
                ccc3(174, 188, 211), {.5f, .5f});

            m_barWidth = width - 112.f;
            const float barY = height - 188.f;
            m_progressRail = CCLayerColor::create(
                ccc4(51, 64, 84, 255), m_barWidth, 10.f
            );
            if (m_progressRail) {
                m_progressRail->ignoreAnchorPointForPosition(false);
                m_progressRail->setAnchorPoint({0.f, .5f});
                m_progressRail->setPosition({56.f, barY});
                m_mainLayer->addChild(m_progressRail);
            }

            m_progressFill = CCLayerColor::create(
                hive::ui::accent(), m_barWidth, 10.f
            );
            if (m_progressFill) {
                m_progressFill->ignoreAnchorPointForPosition(false);
                m_progressFill->setAnchorPoint({0.f, .5f});
                m_progressFill->setPosition({56.f, barY});
                m_mainLayer->addChild(m_progressFill, 1);
            }

            const float buttonY = height - 245.f;
            hive::ui::button(m_mainLayer, "MINUS 25", {112.f, 36.f},
                {width * .29f, buttonY},
                [this](geode::Button*) { adjust(-25); });
            hive::ui::button(m_mainLayer, "PLUS 25", {112.f, 36.f},
                {width * .71f, buttonY},
                [this](geode::Button*) { adjust(25); });

            const int presets[] = {100, 250, 500, 1000};
            const char* names[] = {"100", "250", "500", "1000"};
            for (int i = 0; i < 4; ++i) {
                const float x = width * (static_cast<float>(i) + .5f) / 4.f;
                hive::ui::button(m_mainLayer, names[i], {92.f, 34.f}, {x, height - 292.f},
                    [this, value = presets[i]](geode::Button*) { choose(value); },
                    i == 0, true);
            }

            hive::ui::button(m_mainLayer, "RESET PROGRESS", {150.f, 36.f},
                {width * .30f, 54.f},
                [this](geode::Button*) { resetProgress(); });
            hive::ui::button(m_mainLayer,
                savedBool(milestoneAlertsKey, true) ? "ALERTS: ON" : "ALERTS: OFF",
                {150.f, 36.f}, {width * .70f, 54.f},
                [this](geode::Button*) { toggleAlerts(); });
            refresh();
            return true;
        }
    };

    class AttemptAnalyzerPopup final : public hive::ui::Window {
        static CCLabelTTF* addValue(
            CCNode* parent, std::string const& value, CCPoint position,
            float size, ccColor3B color, CCPoint anchor = {0.f, .5f},
            float maxWidth = 0.f
        ) {
            return hive::ui::label(parent, value, position, size, color, anchor, maxWidth);
        }

    public:
        static AttemptAnalyzerPopup* create() {
            auto node = new AttemptAnalyzerPopup();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            const auto screen = CCDirector::sharedDirector()->getWinSize();
            const float width = std::clamp(screen.width * .90f, 560.f, 760.f);
            const float height = std::clamp(screen.height * .88f, 440.f, 560.f);
            if (!Window::init(width, height)) return false;

            setTitle("ATTEMPT ANALYZER");
            const auto stats = hive::attempts::currentStats();
            const auto& outcomes = stats.recentProgress;
            const std::string levelName = hive::attempts::currentLevelName();

            addValue(m_mainLayer,
                levelName.empty() ? "No level selected" : levelName,
                {24.f, height - 75.f}, 14.f, ccc3(238, 243, 253),
                {0.f, .5f}, width - 48.f);

            const float cardWidth = (width - 66.f) / 4.f;
            const float cardY = height - 133.f;
            const struct Metric { const char* title; int value; } metrics[] = {
                {"ATTEMPTS", stats.attempts},
                {"BEST", stats.bestProgress},
                {"AVERAGE", stats.averageProgress},
                {"DEATHS", stats.deaths}
            };
            for (int i = 0; i < 4; ++i) {
                const float x = 25.f + cardWidth * (static_cast<float>(i) + .5f);
                auto panel = hive::ui::panel(m_mainLayer,
                    {cardWidth - 8.f, 70.f}, {x, cardY}, hive::ui::colors::card);
                if (!panel) continue;
                addValue(panel, metrics[i].title, {11.f, 51.f}, 9.f,
                    ccc3(150, 166, 190));
                const auto value = i == 1 || i == 2
                    ? fmt::format("{}%", metrics[i].value)
                    : std::to_string(metrics[i].value);
                addValue(panel, value, {11.f, 25.f}, 20.f,
                    i == 1 ? ccc3(hive::ui::accent().r, hive::ui::accent().g, hive::ui::accent().b) : ccc3(243, 246, 255));
            }

            addValue(m_mainLayer, "RECENT OUTCOMES  |  OLDEST TO NEWEST",
                {24.f, height - 190.f}, 10.f, ccc3(159, 176, 201));

            const size_t visible = std::min<size_t>(10, outcomes.size());
            const size_t start = outcomes.size() - visible;
            const float chartTop = height - 223.f;
            const float chartWidth = width - 160.f;
            for (size_t i = 0; i < visible; ++i) {
                const int progress = std::clamp(outcomes[start + i], 0, 100);
                const float y = chartTop - static_cast<float>(i) * 18.f;
                addValue(m_mainLayer,
                    fmt::format("{:02}", start + i + 1),
                    {25.f, y}, 9.f, ccc3(119, 137, 164));
                auto rail = CCLayerColor::create(
                    ccc4(48, 60, 80, 255), chartWidth, 8.f
                );
                if (rail) {
                    rail->ignoreAnchorPointForPosition(false);
                    rail->setAnchorPoint({0.f, .5f});
                    rail->setPosition({63.f, y});
                    m_mainLayer->addChild(rail);
                }
                auto fill = CCLayerColor::create(
                    hive::ui::accent(), std::max(2.f, chartWidth * progress / 100.f), 8.f
                );
                if (fill) {
                    fill->ignoreAnchorPointForPosition(false);
                    fill->setAnchorPoint({0.f, .5f});
                    fill->setPosition({63.f, y});
                    m_mainLayer->addChild(fill, 1);
                }
                addValue(m_mainLayer, fmt::format("{}%", progress),
                    {width - 72.f, y}, 9.f, ccc3(222, 230, 245));
            }

            if (visible == 0) {
                addValue(m_mainLayer, "No finished attempts recorded for this level yet.",
                    {width * .5f, height - 253.f}, 11.f,
                    ccc3(163, 179, 202), {.5f, .5f}, width - 70.f);
            }

            int median = 0;
            int recentAverage = 0;
            int recentLow = 0;
            int recentHigh = 0;
            if (!outcomes.empty()) {
                auto sorted = outcomes;
                std::sort(sorted.begin(), sorted.end());
                const size_t middle = sorted.size() / 2;
                median = sorted.size() % 2
                    ? sorted[middle]
                    : (sorted[middle - 1] + sorted[middle]) / 2;
                recentLow = *std::min_element(outcomes.begin(), outcomes.end());
                recentHigh = *std::max_element(outcomes.begin(), outcomes.end());
                const size_t count = std::min<size_t>(5, outcomes.size());
                const int total = std::accumulate(
                    outcomes.end() - static_cast<std::ptrdiff_t>(count),
                    outcomes.end(), 0
                );
                recentAverage = total / static_cast<int>(count);
            }

            const float summaryY = 48.f;
            addValue(m_mainLayer,
                fmt::format("MEDIAN {}%     RECENT-5 AVG {}%     RANGE {}-{}%     SAMPLES {}",
                    median, recentAverage, recentLow, recentHigh, outcomes.size()),
                {width * .5f, summaryY}, 10.f, ccc3(177, 192, 214),
                {.5f, .5f}, width - 48.f);
            return true;
        }
    };
}

namespace hive::session {
    bool milestoneAlertsEnabled() {
        return savedBool(milestoneAlertsKey, true);
    }

    void setMilestoneAlertsEnabled(bool enabled) {
        saveBool(milestoneAlertsKey, enabled);
    }

    void showMilestone(int progress, CCNode* parent) {
        if (!parent || !milestoneAlertsEnabled()
            || !savedBool(modulesEnabledKey, true)) return;

        if (auto existing = parent->getChildByID("hive-v4-milestone-banner"_spr)) {
            existing->removeFromParentAndCleanup(true);
        }

        auto banner = new MilestoneBanner();
        if (!banner || !banner->init(progress)) {
            CC_SAFE_DELETE(banner);
            return;
        }
        banner->autorelease();
        const auto screen = CCDirector::sharedDirector()->getWinSize();
        banner->setAnchorPoint({.5f, .5f});
        banner->setPosition({screen.width * .5f, screen.height - 72.f});
        banner->setScale(.94f);
        parent->addChild(banner, 10020);
        banner->runAction(CCEaseBackOut::create(CCScaleTo::create(.20f, 1.f)));
        banner->runAction(CCSequence::create(
            CCDelayTime::create(2.0f),
            CCEaseSineIn::create(CCMoveBy::create(.20f, {0.f, 12.f})),
            CCCallFunc::create(banner, callfunc_selector(MilestoneBanner::dismiss)),
            nullptr
        ));
    }

    void openGoalManager() {
        if (auto popup = GoalManagerPopup::create()) popup->show();
    }

    void openAttemptAnalyzer() {
        if (auto popup = AttemptAnalyzerPopup::create()) popup->show();
    }
}
