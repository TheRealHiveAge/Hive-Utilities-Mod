#include "GameplayTools.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr char const* lastLevelIdKey = "hive-v4.attempts.last-level-id";
    constexpr char const* lastLevelNameKey = "hive-v4.attempts.last-level-name";
    constexpr char const* performanceEnabledKey = "hive-v4.performance.enabled";
    std::deque<float> recentFrameTimesMs;

    std::string attemptKey(int levelId, char const* field) {
        return fmt::format("hive-v4.attempts.{}.{}", levelId, field);
    }

    int savedInt(std::string const& key, int fallback = 0) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<int>(key, fallback) : fallback;
    }

    void saveInt(std::string const& key, int value) {
        if (auto mod = Mod::get()) mod->setSavedValue<int>(key, value);
    }

    void appendProgress(int levelId, int progress, bool death) {
        auto mod = Mod::get();
        if (!mod) return;

        progress = std::clamp(progress, 0, 100);
        const auto outcomesKey = attemptKey(levelId, "outcomes");
        const auto totalKey = attemptKey(levelId, "progress-total");
        const auto bestKey = attemptKey(levelId, "best-progress");
        const auto deathsKey = attemptKey(levelId, "deaths");
        const auto completionsKey = attemptKey(levelId, "completions");
        const auto historyKey = attemptKey(levelId, "progress-history");

        const int outcomes = mod->getSavedValue<int>(outcomesKey, 0) + 1;
        const int total = mod->getSavedValue<int>(totalKey, 0) + progress;
        const int best = std::max(mod->getSavedValue<int>(bestKey, 0), progress);
        mod->setSavedValue<int>(outcomesKey, outcomes);
        mod->setSavedValue<int>(totalKey, total);
        mod->setSavedValue<int>(bestKey, best);

        if (death) {
            mod->setSavedValue<int>(deathsKey,
                mod->getSavedValue<int>(deathsKey, 0) + 1);
        } else if (progress >= 100) {
            mod->setSavedValue<int>(completionsKey,
                mod->getSavedValue<int>(completionsKey, 0) + 1);
        }

        auto history = mod->getSavedValue<std::vector<int>>(historyKey, {});
        history.push_back(progress);
        if (history.size() > 20) {
            history.erase(history.begin(), history.begin() + (history.size() - 20));
        }
        mod->setSavedValue<std::vector<int>>(historyKey, history);
    }

    int stableLevelId(GJGameLevel* level) {
        if (!level) return 0;
        const int actualId = level->m_levelID;
        if (actualId > 0) return actualId;

        const std::string name = level->m_levelName.c_str();
        uint32_t hash = 2166136261u;
        for (unsigned char ch : name) {
            hash = (hash ^ ch) * 16777619u;
        }
        return static_cast<int>((hash & 0x7fffffffu) + 1u);
    }

    void beginAttempt(int levelId) {
        if (levelId == 0) return;
        recentFrameTimesMs.clear();
        const auto key = attemptKey(levelId, "attempts");
        saveInt(key, savedInt(key) + 1);
    }

    class PerformanceMonitorHUD final : public CCLayer {
        CCLayerColor* m_background = nullptr;
        CCLabelTTF* m_label = nullptr;
        std::deque<float> m_frameSamples;
        float m_minFps = 10000.f;
        float m_updateAccumulator = 0.f;

    public:
        static PerformanceMonitorHUD* create() {
            auto node = new PerformanceMonitorHUD();
            if (!node) return nullptr;
            if (node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;

            setID("hive-v4-performance-monitor-hud"_spr);
            setContentSize(CCDirector::sharedDirector()->getWinSize());

            m_background = CCLayerColor::create(ccc4(20, 27, 41, 235), 352.f, 30.f);
            if (m_background) {
                m_background->setColor(ccc3(25, 29, 38));
                m_background->setOpacity(205);
                m_background->ignoreAnchorPointForPosition(false);
                m_background->setAnchorPoint({.5f, .5f});
                m_background->setPosition({
                    getContentSize().width * .5f,
                    getContentSize().height - 18.f
                });
                addChild(m_background, 0);
            }

            m_label = CCLabelTTF::create(
                "FPS -- | AVG -- | MIN -- | FRAME -- ms", "Arial", 16.f
            );
            if (m_label) {
                m_label->setAnchorPoint({.5f, .5f});
                m_label->setPosition({
                    getContentSize().width * .5f,
                    getContentSize().height - 18.f
                });
                const float maxWidth = std::max(100.f, getContentSize().width - 30.f);
                const float textWidth = std::max(1.f, m_label->getContentSize().width);
                m_label->setScale(std::min(1.f, maxWidth / textWidth));
                m_label->setColor(ccc3(235, 242, 255));
                addChild(m_label, 1);
            }

            scheduleUpdate();
            return true;
        }

        void update(float dt) override {
            CCLayer::update(dt);
            if (dt <= 0.f || dt > 1.f) return;

            const float fps = 1.f / dt;
            const float frameMs = dt * 1000.f;
            recentFrameTimesMs.push_back(frameMs);
            if (recentFrameTimesMs.size() > 240) recentFrameTimesMs.pop_front();
            m_minFps = std::min(m_minFps, fps);
            m_frameSamples.push_back(dt);
            if (m_frameSamples.size() > 180) m_frameSamples.pop_front();

            m_updateAccumulator += dt;
            if (m_updateAccumulator < .10f) return;
            m_updateAccumulator = 0.f;

            float totalTime = 0.f;
            for (float sample : m_frameSamples) totalTime += sample;
            const float averageFps = totalTime > 0.f
                ? static_cast<float>(m_frameSamples.size()) / totalTime
                : fps;

            const bool frameSpike = frameMs >= 33.3f;
            const bool unstable = averageFps < 50.f;
            const auto warning = frameSpike ? " | FRAME SPIKE"
                : unstable ? " | UNSTABLE" : "";
            const auto value = fmt::format(
                "FPS {:.0f} | AVG {:.0f} | MIN {:.0f} | FRAME {:.1f} ms{}",
                fps, averageFps, m_minFps, frameMs, warning
            );
            if (m_label) {
                m_label->setString(value.c_str());
                m_label->setColor((frameSpike || unstable)
                    ? ccc3(255, 120, 105) : ccc3(235, 242, 255));
            }
            if (m_background) {
                m_background->setOpacity((frameSpike || unstable) ? 235 : 205);
            }
        }
    };

    PlayLayer* activePlayLayer = nullptr;
    PerformanceMonitorHUD* activePerformanceHud = nullptr;
    bool deathRecordedThisAttempt = false;
    bool completionRecordedThisAttempt = false;

    bool performanceEnabledInternal() {
        auto mod = Mod::get();
        return mod
            && mod->getSavedValue<bool>("hive-v4.modules.enabled", true)
            && mod->getSavedValue<bool>(performanceEnabledKey, false);
    }

    void detachPerformanceHud() {
        if (activePerformanceHud) {
            activePerformanceHud->removeFromParentAndCleanup(true);
            activePerformanceHud = nullptr;
        }
    }

    void attachPerformanceHud(PlayLayer* layer) {
        if (!layer || !performanceEnabledInternal()) return;
        CCNode* parent = layer->m_uiLayer
            ? static_cast<CCNode*>(layer->m_uiLayer)
            : static_cast<CCNode*>(layer);
        if (!parent) return;

        if (auto existing = parent->getChildByID("hive-v4-performance-monitor-hud"_spr)) {
            existing->removeFromParentAndCleanup(true);
        }
        auto hud = PerformanceMonitorHUD::create();
        if (!hud) return;
        hud->setZOrder(1001);
        parent->addChild(hud, 10001);
        activePerformanceHud = hud;
    }
}

namespace hive::attempts {
    int currentLevelId() {
        return savedInt(lastLevelIdKey, 0);
    }

    std::string currentLevelName() {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<std::string>(lastLevelNameKey, "No level selected")
                   : "No level selected";
    }

    Stats currentStats() {
        Stats stats;
        stats.levelId = currentLevelId();
        if (stats.levelId == 0) return stats;

        stats.attempts = savedInt(attemptKey(stats.levelId, "attempts"));
        stats.deaths = savedInt(attemptKey(stats.levelId, "deaths"));
        stats.completions = savedInt(attemptKey(stats.levelId, "completions"));
        stats.bestProgress = savedInt(attemptKey(stats.levelId, "best-progress"));
        const int outcomes = savedInt(attemptKey(stats.levelId, "outcomes"));
        const int total = savedInt(attemptKey(stats.levelId, "progress-total"));
        stats.averageProgress = outcomes > 0 ? total / outcomes : 0;

        if (auto mod = Mod::get()) {
            stats.recentProgress = mod->getSavedValue<std::vector<int>>(
                attemptKey(stats.levelId, "progress-history"), {}
            );
        }
        return stats;
    }
}

namespace hive::performance {
    FrameStats frameStats() {
        FrameStats result;
        result.recentFrameTimesMs.assign(
            recentFrameTimesMs.begin(), recentFrameTimesMs.end()
        );
        result.samples = static_cast<int>(result.recentFrameTimesMs.size());
        if (result.recentFrameTimesMs.empty()) return result;

        auto sorted = result.recentFrameTimesMs;
        std::sort(sorted.begin(), sorted.end());
        float total = 0.f;
        for (float value : sorted) total += value;
        result.averageMs = total / static_cast<float>(sorted.size());
        result.minimumMs = sorted.front();
        result.maximumMs = sorted.back();

        const auto percentile = [&sorted](float percent) {
            const size_t index = std::min(
                sorted.size() - 1,
                static_cast<size_t>(std::ceil(percent * static_cast<float>(sorted.size())) - 1.f)
            );
            return sorted[index];
        };
        const size_t middle = sorted.size() / 2;
        result.medianMs = sorted.size() % 2
            ? sorted[middle]
            : (sorted[middle - 1] + sorted[middle]) * .5f;
        result.p95Ms = percentile(.95f);
        result.p99Ms = percentile(.99f);
        result.averageFps = result.averageMs > 0.f ? 1000.f / result.averageMs : 0.f;

        for (float value : result.recentFrameTimesMs) {
            if (value >= 33.3f) ++result.spikes;
            if (value >= 50.f) ++result.severeSpikes;
        }
        return result;
    }

    bool isEnabled() {
        return performanceEnabledInternal();
    }

    void setEnabled(bool enabled) {
        auto mod = Mod::get();
        if (!mod) return;
        mod->setSavedValue<bool>(performanceEnabledKey, enabled);

        if (!enabled) {
            detachPerformanceHud();
        } else if (activePlayLayer) {
            attachPerformanceHud(activePlayLayer);
        }
    }
}

class $modify(HiveGameplayToolsPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        if (m_level) {
            const int levelId = stableLevelId(m_level);
            const std::string levelName = m_level->m_levelName.c_str();
            if (auto mod = Mod::get()) {
                mod->setSavedValue<int>(lastLevelIdKey, levelId);
                mod->setSavedValue<std::string>(lastLevelNameKey, levelName);
            }
            beginAttempt(levelId);
        }

        deathRecordedThisAttempt = false;
        completionRecordedThisAttempt = false;
        activePlayLayer = this;
        attachPerformanceHud(this);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (m_playerDied && !deathRecordedThisAttempt && m_level) {
            deathRecordedThisAttempt = true;
            appendProgress(
                stableLevelId(m_level),
                static_cast<int>(std::lround(getCurrentPercent())),
                true
            );
        }
    }

    void levelComplete() {
        if (!completionRecordedThisAttempt && m_level) {
            completionRecordedThisAttempt = true;
            appendProgress(static_cast<int>(m_level->m_levelID), 100, false);
        }
        PlayLayer::levelComplete();
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        deathRecordedThisAttempt = false;
        completionRecordedThisAttempt = false;
        if (m_level) beginAttempt(stableLevelId(m_level));
    }

    void fullReset() {
        PlayLayer::fullReset();
        deathRecordedThisAttempt = false;
        completionRecordedThisAttempt = false;
        if (m_level) beginAttempt(static_cast<int>(m_level->m_levelID));
    }

    void onQuit() {
        if (activePlayLayer == this) {
            activePlayLayer = nullptr;
            detachPerformanceHud();
        }
        PlayLayer::onQuit();
    }
};
