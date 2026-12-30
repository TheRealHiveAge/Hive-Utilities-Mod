#include "FeatureSuite.hpp"

#include "GameplayTools.hpp"
#include "InputMonitor.hpp"
#include "CreatorNotes.hpp"
#include "SessionTools.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "ModernUI.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <functional>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace {
    using Clock = std::chrono::steady_clock;

    constexpr char const* sessionHudKey = "hive-v4.features.session-hud";
    constexpr char const* modulesEnabledKey = "hive-v4.modules.enabled";

    Clock::time_point sessionStartedAt = Clock::now();
    Clock::time_point attemptStartedAt{};
    Clock::time_point lastOutcomeAt{};
    Clock::time_point lastResetAt{};
    Clock::time_point lastDeathAt{};
    bool attemptRunning = false;
    int lastMilestoneThisAttempt = 0;

    int sessionAttempts = 0;
    int sessionDeaths = 0;
    int sessionCompletions = 0;
    int sessionBestProgress = 0;
    int sessionPersonalBestImprovements = 0;

    float currentFrameDelta = 0.f;
    float minFrameDelta = 0.f;
    float maxFrameDelta = 0.f;
    float maxFrameTime = 0.f;
    std::deque<float> frameSamples;
    std::deque<float> recentRunDurations;
    std::deque<int> recentSessionProgress;
    std::uint64_t trackedFrames = 0;
    std::uint64_t frameSpikes = 0;
    std::uint64_t severeFrameSpikes = 0;

    float currentAttemptSeconds() {
        if (!attemptRunning || attemptStartedAt.time_since_epoch().count() == 0) return 0.f;
        return std::chrono::duration<float>(Clock::now() - attemptStartedAt).count();
    }

    float sessionSeconds() {
        return std::chrono::duration<float>(Clock::now() - sessionStartedAt).count();
    }

    float timeSince(Clock::time_point point) {
        if (point.time_since_epoch().count() == 0) return 0.f;
        return std::chrono::duration<float>(Clock::now() - point).count();
    }

    std::string formatDuration(float seconds) {
        if (!std::isfinite(seconds) || seconds < 0.f) seconds = 0.f;
        const auto total = static_cast<long long>(seconds);
        const auto hours = total / 3600;
        const auto minutes = (total / 60) % 60;
        const auto remaining = total % 60;
        if (hours > 0) {
            return fmt::format("{:02}:{:02}:{:02}", hours, minutes, remaining);
        }
        return fmt::format("{:02}:{:02}", minutes, remaining);
    }

    int savedInt(char const* key, int fallback = 0) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<int>(key, fallback) : fallback;
    }

    float savedFloat(char const* key, float fallback = 0.f) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<float>(key, fallback) : fallback;
    }

    bool savedBool(char const* key, bool fallback = false) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<bool>(key, fallback) : fallback;
    }

    std::string savedString(char const* key, std::string fallback = {}) {
        auto mod = Mod::get();
        return mod ? mod->getSavedValue<std::string>(key, fallback) : fallback;
    }

    hive::attempts::Stats levelStats() {
        return hive::attempts::currentStats();
    }

    int currentProgress() {
        auto stats = levelStats();
        static_cast<void>(stats);
        return 0;
    }

    class FeatureSuiteHUD final : public CCLayer {
        CCLayerColor* m_background = nullptr;
        CCLabelTTF* m_lines[4]{};
        float m_refreshElapsed = 0.f;

    public:
        static FeatureSuiteHUD* create() {
            auto node = new FeatureSuiteHUD();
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
            setID("hive-v4-feature-suite-hud"_spr);
            setContentSize({270.f, 82.f});

            m_background = CCLayerColor::create(ccc4(19, 25, 38, 242),
                getContentSize().width, getContentSize().height);
            if (m_background) {
                m_background->ignoreAnchorPointForPosition(false);
                m_background->setAnchorPoint({0.f, 0.f});
                m_background->setPosition({0.f, 0.f});
                m_background->setColor(ccc3(18, 23, 31));
                m_background->setOpacity(215);
                addChild(m_background, 0);
            }

            for (int i = 0; i < 4; ++i) {
                m_lines[i] = CCLabelTTF::create("--", "Arial", 24.f);
                if (!m_lines[i]) continue;
                m_lines[i]->setAnchorPoint({0.f, .5f});
                m_lines[i]->setPosition({10.f, 66.f - static_cast<float>(i) * 18.f});
                m_lines[i]->setScale(.68f);
                m_lines[i]->setColor(ccc3(240, 245, 255));
                addChild(m_lines[i], 1);
            }

            scheduleUpdate();
            refresh();
            return true;
        }

        void refresh() {
            const auto stats = levelStats();
            const int percent = stats.levelId != 0 ? stats.bestProgress : 0;
            const int goalTarget = savedInt("hive-v4.session-goal.target", 100);
            const int goalProgress = savedInt("hive-v4.session-goal.progress", 0);

            const std::string values[] = {
                fmt::format("SESSION {}  |  ATTEMPT {}", formatDuration(sessionSeconds()), sessionAttempts),
                fmt::format("RUN {}  |  LEVEL {}", formatDuration(currentAttemptSeconds()),
                    hive::attempts::currentLevelName()),
                fmt::format("BEST {}%  |  RECENT {}", percent,
                    stats.recentProgress.empty() ? "--" : fmt::format("{}%", stats.recentProgress.back())),
                fmt::format("FPS {:.0f}  |  CPS {}  |  GOAL {}/{}",
                    frameSamples.empty() || frameSamples.back() <= 0.f
                        ? 0.f : 1.f / frameSamples.back(),
                    hive::input::currentCps(), goalProgress, goalTarget)
            };

            for (int i = 0; i < 4; ++i) {
                if (m_lines[i]) m_lines[i]->setString(values[i].c_str());
            }
        }

        void update(float dt) override {
            CCLayer::update(dt);
            m_refreshElapsed += dt;
            if (m_refreshElapsed < .20f) return;
            m_refreshElapsed = 0.f;
            refresh();
        }
    };

    PlayLayer* activeLayer = nullptr;
    FeatureSuiteHUD* activeHud = nullptr;

    void detachHud() {
        if (activeHud) {
            activeHud->removeFromParentAndCleanup(true);
            activeHud = nullptr;
        }
    }

    void attachHud(PlayLayer* layer) {
        if (!layer || !savedBool(sessionHudKey, false)
            || !savedBool(modulesEnabledKey, true)) return;

        CCNode* parent = layer->m_uiLayer
            ? static_cast<CCNode*>(layer->m_uiLayer)
            : static_cast<CCNode*>(layer);
        if (!parent) return;

        if (auto existing = parent->getChildByID("hive-v4-feature-suite-hud"_spr)) {
            existing->removeFromParentAndCleanup(true);
        }

        auto hud = FeatureSuiteHUD::create();
        if (!hud) return;
        hud->setPosition({12.f, 12.f});
        hud->setZOrder(1002);
        parent->addChild(hud, 10002);
        activeHud = hud;
    }

    void startAttempt() {
        lastMilestoneThisAttempt = 0;
        ++sessionAttempts;
        attemptStartedAt = Clock::now();
        attemptRunning = true;
    }

    void finishAttempt(int progress, bool death) {
        if (!attemptRunning) return;

        progress = std::clamp(progress, 0, 100);
        const float duration = currentAttemptSeconds();
        recentRunDurations.push_back(duration);
        recentSessionProgress.push_back(progress);
        if (recentRunDurations.size() > 50) recentRunDurations.pop_front();
        if (recentSessionProgress.size() > 50) recentSessionProgress.pop_front();

        if (progress > sessionBestProgress) {
            if (sessionBestProgress > 0) ++sessionPersonalBestImprovements;
            sessionBestProgress = progress;
        }
        if (death) {
            ++sessionDeaths;
            lastDeathAt = Clock::now();
        } else if (progress >= 100) {
            ++sessionCompletions;
        }

        lastOutcomeAt = Clock::now();
        attemptRunning = false;
    }

    float averageRunDuration() {
        if (recentRunDurations.empty()) return 0.f;
        const float total = std::accumulate(
            recentRunDurations.begin(), recentRunDurations.end(), 0.f
        );
        return total / static_cast<float>(recentRunDurations.size());
    }

    float longestRunDuration() {
        if (recentRunDurations.empty()) return 0.f;
        return *std::max_element(recentRunDurations.begin(), recentRunDurations.end());
    }

    float totalRecordedRunDuration() {
        return std::accumulate(
            recentRunDurations.begin(), recentRunDurations.end(), 0.f
        ) + currentAttemptSeconds();
    }

    float averageFps() {
        if (frameSamples.empty()) return 0.f;
        float total = 0.f;
        for (float dt : frameSamples) total += dt;
        return total > 0.f ? static_cast<float>(frameSamples.size()) / total : 0.f;
    }

    float minimumFps() {
        if (frameSamples.empty()) return 0.f;
        const float slowest = *std::max_element(frameSamples.begin(), frameSamples.end());
        return slowest > 0.f ? 1.f / slowest : 0.f;
    }

    float maximumFps() {
        if (frameSamples.empty()) return 0.f;
        const float fastest = *std::min_element(frameSamples.begin(), frameSamples.end());
        return fastest > 0.f ? 1.f / fastest : 0.f;
    }

    float averageFrameMs() {
        if (frameSamples.empty()) return 0.f;
        const float total = std::accumulate(frameSamples.begin(), frameSamples.end(), 0.f);
        return total * 1000.f / static_cast<float>(frameSamples.size());
    }

    float stableFramePercent() {
        if (frameSamples.empty()) return 0.f;
        const auto stable = std::count_if(
            frameSamples.begin(), frameSamples.end(),
            [](float dt) { return dt <= .020f; }
        );
        return 100.f * static_cast<float>(stable)
            / static_cast<float>(frameSamples.size());
    }

    int latestProgress() {
        const auto stats = levelStats();
        return stats.recentProgress.empty() ? 0 : stats.recentProgress.back();
    }

    int medianProgress() {
        auto values = levelStats().recentProgress;
        if (values.empty()) return 0;
        std::sort(values.begin(), values.end());
        const size_t middle = values.size() / 2;
        if (values.size() % 2 != 0) return values[middle];
        return (values[middle - 1] + values[middle]) / 2;
    }

    int recentMinimumProgress() {
        const auto values = levelStats().recentProgress;
        return values.empty() ? 0 : *std::min_element(values.begin(), values.end());
    }

    int recentMaximumProgress() {
        const auto values = levelStats().recentProgress;
        return values.empty() ? 0 : *std::max_element(values.begin(), values.end());
    }

    int recentPersonalBestCount() {
        const auto values = levelStats().recentProgress;
        int best = 0;
        int count = 0;
        for (int value : values) {
            if (value > best) {
                if (best > 0) ++count;
                best = value;
            }
        }
        return count;
    }

    std::string progressTrend() {
        const auto values = levelStats().recentProgress;
        if (values.size() < 2) return "Not enough outcomes";
        if (values.back() > values.front()) return "Improving";
        if (values.back() < values.front()) return "Declining";
        return "Stable";
    }

    int improvementStreak() {
        const auto values = levelStats().recentProgress;
        if (values.size() < 2) return 0;
        int streak = 0;
        for (size_t i = values.size() - 1; i > 0; --i) {
            if (values[i] > values[i - 1]) ++streak;
            else break;
        }
        return streak;
    }

    int dropStreak() {
        const auto values = levelStats().recentProgress;
        if (values.size() < 2) return 0;
        int streak = 0;
        for (size_t i = values.size() - 1; i > 0; --i) {
            if (values[i] < values[i - 1]) ++streak;
            else break;
        }
        return streak;
    }

    struct CreatorTaskStats {
        int total = 0;
        int complete = 0;
        int pending = 0;
    };

    CreatorTaskStats creatorTaskStats() {
        CreatorTaskStats result;
        const int levelId = hive::creator::currentLevelId();
        auto mod = Mod::get();
        if (!mod || levelId == 0) return result;

        const auto key = fmt::format("hive-v4.creator.level-{}.tasks", levelId);
        const auto tasks = mod->getSavedValue<std::vector<std::string>>(
            key, std::vector<std::string>{}
        );
        result.total = static_cast<int>(tasks.size());
        for (auto const& task : tasks) {
            if (task.rfind("1|", 0) == 0) ++result.complete;
            else ++result.pending;
        }
        return result;
    }

    std::string creatorNotes() {
        const int levelId = hive::creator::currentLevelId();
        auto mod = Mod::get();
        if (!mod || levelId == 0) return {};
        return mod->getSavedValue<std::string>(
            fmt::format("hive-v4.creator.level-{}.notes", levelId), std::string{}
        );
    }

    std::vector<std::string> inputHistory() {
        return hive::input::inputHistory();
    }

    int historyPlayerCount(size_t player) {
        const std::string prefix = player == 0 ? "P1 " : "P2 ";
        const auto history = inputHistory();
        return static_cast<int>(std::count_if(
            history.begin(), history.end(),
            [&prefix](std::string const& event) {
                return event.rfind(prefix, 0) == 0;
            }
        ));
    }

    std::string latestInputEvent() {
        const auto history = inputHistory();
        return history.empty() ? "No events" : history.back();
    }

    std::string latestNotification() {
        return savedString("hive-v4.notifications.last", "No notifications");
    }

    std::string latestBuildNote() {
        return savedString("hive-v4.build-notes.last", "No build notes");
    }

    std::string boolLabel(bool value) {
        return value ? "ON" : "OFF";
    }

    struct Insight {
        const char* title;
        const char* description;
        std::function<std::string()> value;
    };

    std::vector<Insight> const& insights() {
        static const std::vector<Insight> list = {
            // SESSION (1-10)
            {"Session uptime", "Time since Geometry Dash was launched", [] { return formatDuration(sessionSeconds()); }},
            {"Current run", "Time spent in the active attempt", [] { return formatDuration(currentAttemptSeconds()); }},
            {"Alive time", "Recorded run time in this session", [] { return formatDuration(totalRecordedRunDuration()); }},
            {"Session attempts", "Attempts started in this session", [] { return std::to_string(sessionAttempts); }},
            {"Session deaths", "Deaths recorded in this session", [] { return std::to_string(sessionDeaths); }},
            {"Session completions", "Levels completed in this session", [] { return std::to_string(sessionCompletions); }},
            {"Last run duration", "Duration of the most recent finished run", [] { return recentRunDurations.empty() ? "N/A" : formatDuration(recentRunDurations.back()); }},
            {"Average run duration", "Mean duration of the last 50 runs", [] { return formatDuration(averageRunDuration()); }},
            {"Longest run", "Longest run in the recent session history", [] { return formatDuration(longestRunDuration()); }},
            {"Time since last result", "Time since the last death or completion", [] { return lastOutcomeAt.time_since_epoch().count() == 0 ? "N/A" : formatDuration(timeSince(lastOutcomeAt)); }},

            // PERFORMANCE (11-20)
            {"Current FPS", "Most recent measured frame rate", [] { return currentFrameDelta > 0.f ? fmt::format("{:.1f}", 1.f / currentFrameDelta) : "N/A"; }},
            {"Average FPS", "Average over the rolling frame window", [] { return fmt::format("{:.1f}", averageFps()); }},
            {"Minimum FPS", "Lowest FPS in the rolling frame window", [] { return fmt::format("{:.1f}", minimumFps()); }},
            {"Maximum FPS", "Highest FPS in the rolling frame window", [] { return fmt::format("{:.1f}", maximumFps()); }},
            {"Current frame time", "Most recent frame duration", [] { return fmt::format("{:.2f} ms", currentFrameDelta * 1000.f); }},
            {"Average frame time", "Mean frame duration", [] { return fmt::format("{:.2f} ms", averageFrameMs()); }},
            {"Maximum frame time", "Largest frame duration measured", [] { return fmt::format("{:.2f} ms", maxFrameTime); }},
            {"Frame spikes", "Frames taking at least 33.3 ms", [] { return std::to_string(frameSpikes); }},
            {"Severe frame spikes", "Frames taking at least 50 ms", [] { return std::to_string(severeFrameSpikes); }},
            {"Stable frame ratio", "Frames at or below 20 ms", [] { return fmt::format("{:.1f}%", stableFramePercent()); }},

            // INPUT (21-30)
            {"Presses this attempt", "Registered press events in the current run", [] { return std::to_string(hive::input::pressCount()); }},
            {"Releases this attempt", "Registered release events in the current run", [] { return std::to_string(hive::input::releaseCount()); }},
            {"Current global CPS", "All player inputs in the last second", [] { return std::to_string(hive::input::currentCps()); }},
            {"Best global CPS", "Highest recorded one-second input rate", [] { return std::to_string(hive::input::bestCps()); }},
            {"Player 1 CPS", "Player 1 inputs in the last second", [] { return std::to_string(hive::input::playerCps(0)); }},
            {"Player 2 CPS", "Player 2 inputs in the last second", [] { return std::to_string(hive::input::playerCps(1)); }},
            {"Player 1 record", "Best recorded one-second CPS for P1", [] { return std::to_string(hive::input::playerBestCps(0)); }},
            {"Player 2 record", "Best recorded one-second CPS for P2", [] { return std::to_string(hive::input::playerBestCps(1)); }},
            {"Last input gap", "Milliseconds between the last two inputs", [] { return fmt::format("{:.1f} ms", hive::input::lastInputGapMs()); }},
            {"Lifetime presses", "Total presses stored on this device", [] { return std::to_string(hive::input::lifetimePressCount()); }},

            // ATTEMPTS (31-40)
            {"Current progress", "Current progress in the active level", [] { return activeLayer ? fmt::format("{}%", static_cast<int>(std::lround(activeLayer->getCurrentPercent()))) : "N/A"; }},
            {"Level attempts", "Attempts tracked for the last selected level", [] { return std::to_string(levelStats().attempts); }},
            {"Level deaths", "Deaths tracked for the last selected level", [] { return std::to_string(levelStats().deaths); }},
            {"Level completions", "Completions tracked for the last selected level", [] { return std::to_string(levelStats().completions); }},
            {"Best progress", "Highest recorded progress for this level", [] { return fmt::format("{}%", levelStats().bestProgress); }},
            {"Average progress", "Mean progress across recorded outcomes", [] { return fmt::format("{}%", levelStats().averageProgress); }},
            {"Median progress", "Median of the latest 20 recorded outcomes", [] { return fmt::format("{}%", medianProgress()); }},
            {"Last outcome", "Progress reached in the most recent outcome", [] { return fmt::format("{}%", latestProgress()); }},
            {"Recent high", "Highest value in the outcome history", [] { return fmt::format("{}%", recentMaximumProgress()); }},
            {"Recent low", "Lowest value in the outcome history", [] { return fmt::format("{}%", recentMinimumProgress()); }},

            // CREATOR (41-50)
            {"Selected level", "Name of the current creator workspace", [] { return hive::creator::currentLevelName(); }},
            {"Creator level ID", "ID used to store creator data", [] { return std::to_string(hive::creator::currentLevelId()); }},
            {"Task count", "All saved creator tasks", [] { return std::to_string(creatorTaskStats().total); }},
            {"Completed tasks", "Tasks marked as done", [] { return std::to_string(creatorTaskStats().complete); }},
            {"Pending tasks", "Tasks still waiting to be done", [] { return std::to_string(creatorTaskStats().pending); }},
            {"Task completion", "Percentage of tasks marked done", [] { const auto t = creatorTaskStats(); return t.total == 0 ? "N/A" : fmt::format("{:.1f}%", 100.f * t.complete / t.total); }},
            {"Saved checkpoints", "Creator checkpoints for this level", [] { return std::to_string(hive::creator::checkpointCount()); }},
            {"Change history", "Stored creator history entries", [] { return std::to_string(hive::creator::historyCount()); }},
            {"Notes length", "Characters in the current level notes", [] { return std::to_string(creatorNotes().size()); }},
            {"Notes status", "Whether this level has saved notes", [] { return creatorNotes().empty() ? "EMPTY" : "SAVED"; }},

            // SESSION GOALS (51-60)
            {"Goal target", "Required jump inputs for the current goal", [] { return std::to_string(savedInt("hive-v4.session-goal.target", 100)); }},
            {"Goal progress", "Jump inputs counted toward the goal", [] { return std::to_string(savedInt("hive-v4.session-goal.progress", 0)); }},
            {"Goal remaining", "Inputs needed to reach the goal", [] { const int t = savedInt("hive-v4.session-goal.target", 100); return std::to_string(std::max(0, t - savedInt("hive-v4.session-goal.progress", 0))); }},
            {"Goal completion", "Progress as a percentage of the target", [] { const int t = std::max(1, savedInt("hive-v4.session-goal.target", 100)); return fmt::format("{:.1f}%", std::min(100.f, 100.f * savedInt("hive-v4.session-goal.progress", 0) / t)); }},
            {"25% milestone", "First quarter of the goal reached", [] { return boolLabel(savedInt("hive-v4.session-goal.progress", 0) >= savedInt("hive-v4.session-goal.target", 100) / 4); }},
            {"50% milestone", "Half of the goal reached", [] { return boolLabel(savedInt("hive-v4.session-goal.progress", 0) >= savedInt("hive-v4.session-goal.target", 100) / 2); }},
            {"75% milestone", "Three quarters of the goal reached", [] { return boolLabel(savedInt("hive-v4.session-goal.progress", 0) >= savedInt("hive-v4.session-goal.target", 100) * 3 / 4); }},
            {"90% milestone", "Almost all of the goal reached", [] { return boolLabel(savedInt("hive-v4.session-goal.progress", 0) >= savedInt("hive-v4.session-goal.target", 100) * 9 / 10); }},
            {"Goal status", "Whether the current input goal is complete", [] { return savedInt("hive-v4.session-goal.progress", 0) >= savedInt("hive-v4.session-goal.target", 100) ? "COMPLETE" : "IN PROGRESS"; }},
            {"Inputs this session", "Presses registered by the input monitor", [] { return std::to_string(hive::input::pressCount()); }},

            // HUD (61-70)
            {"Input HUD", "Whether the input overlay is enabled", [] { return boolLabel(hive::input::isEnabled()); }},
            {"Input HUD style", "Classic, Neon or Minimal", [] { const int s = hive::input::hudStyle(); return s == 1 ? "NEON" : s == 2 ? "MINIMAL" : "CLASSIC"; }},
            {"Input HUD scale", "Configured input overlay size", [] { return fmt::format("{:.0f}%", savedFloat("hive-v4.input-monitor.scale", 1.f) * 100.f); }},
            {"Input HUD corner", "Default screen corner", [] { static constexpr const char* c[] = {"Top left", "Top right", "Bottom left", "Bottom right"}; return std::string(c[hive::input::hudCorner()]); }},
            {"Input HUD X", "Normalized horizontal position", [] { return fmt::format("{:.2f}", savedFloat("hive-v4.input-monitor.position-x", -1.f)); }},
            {"Input HUD Y", "Normalized vertical position", [] { return fmt::format("{:.2f}", savedFloat("hive-v4.input-monitor.position-y", -1.f)); }},
            {"Performance HUD", "Whether the FPS overlay is enabled", [] { return boolLabel(hive::performance::isEnabled()); }},
            {"Session HUD", "Whether the session overlay is enabled", [] { return boolLabel(savedBool(sessionHudKey, false)); }},
            {"Master modules", "Global Hive Utilities feature switch", [] { return boolLabel(savedBool(modulesEnabledKey, true)); }},
            {"Active theme", "Current local workspace theme", [] { return savedString("hive-v4.theme", "Obsidian"); }},

            // WORKSPACE (71-80)
            {"Active profile", "Selected local profile", [] { return savedString("hive-v4.profile", "Default"); }},
            {"Notification count", "Local notifications stored", [] { return std::to_string(savedInt("hive-v4.notifications.count")); }},
            {"Latest notification", "Most recent local notification", [] { return latestNotification(); }},
            {"Build note count", "Saved build checkpoints", [] { return std::to_string(savedInt("hive-v4.build-notes.count")); }},
            {"Latest build note", "Most recent build checkpoint label", [] { return latestBuildNote(); }},
            {"PlayLayer status", "Whether a level is currently active", [] { return activeLayer ? "ACTIVE" : "INACTIVE"; }},
            {"Game mode", "Current level mode", [] { return !activeLayer ? "N/A" : activeLayer->m_isPlatformer ? "PLATFORMER" : "CLASSIC"; }},
            {"Current level", "Whether a level is loaded", [] { return activeLayer && activeLayer->m_level ? "LOADED" : "NONE"; }},
            {"Session duration", "Current process session duration", [] { return formatDuration(sessionSeconds()); }},
            {"Time since reset", "Time since the latest attempt reset", [] { return lastResetAt.time_since_epoch().count() == 0 ? "N/A" : formatDuration(timeSince(lastResetAt)); }},

            // HISTORY (81-90)
            {"Outcome samples", "Level outcomes in the saved recent history", [] { return std::to_string(levelStats().recentProgress.size()); }},
            {"Recent high", "Highest recent outcome", [] { return fmt::format("{}%", recentMaximumProgress()); }},
            {"Recent low", "Lowest recent outcome", [] { return fmt::format("{}%", recentMinimumProgress()); }},
            {"Recent median", "Median recent outcome", [] { return fmt::format("{}%", medianProgress()); }},
            {"Recent trend", "Direction from oldest to newest recent outcome", [] { return progressTrend(); }},
            {"Session PB improvements", "New session bests after the first result", [] { return std::to_string(sessionPersonalBestImprovements); }},
            {"Progress vs last result", "Current progress minus the last outcome", [] { return activeLayer ? fmt::format("{:+d}%", static_cast<int>(std::lround(activeLayer->getCurrentPercent())) - latestProgress()) : "N/A"; }},
            {"Progress to personal best", "Distance from the current level record", [] { return activeLayer ? fmt::format("{}%", std::max(0, levelStats().bestProgress - static_cast<int>(std::lround(activeLayer->getCurrentPercent())))) : "N/A"; }},
            {"Improvement streak", "Consecutive recent outcomes that improved", [] { return std::to_string(improvementStreak()); }},
            {"Decline streak", "Consecutive recent outcomes that decreased", [] { return std::to_string(dropStreak()); }},

            // DIAGNOSTICS (91-100)
            {"Last frame delta", "Most recent update delta", [] { return fmt::format("{:.3f} s", currentFrameDelta); }},
            {"Average frame delta", "Mean update delta in the rolling window", [] { return fmt::format("{:.3f} s", averageFrameMs() / 1000.f); }},
            {"Minimum frame delta", "Fastest frame in the rolling window", [] { return fmt::format("{:.3f} s", minFrameDelta); }},
            {"Maximum frame delta", "Slowest frame in the rolling window", [] { return fmt::format("{:.3f} s", maxFrameDelta); }},
            {"Tracked frames", "Number of valid gameplay update samples", [] { return std::to_string(trackedFrames); }},
            {"Frame history size", "Samples currently kept in memory", [] { return std::to_string(frameSamples.size()); }},
            {"Recent input events", "Events in the rolling input history", [] { return std::to_string(inputHistory().size()); }},
            {"Player 1 history", "Recent events associated with P1", [] { return std::to_string(historyPlayerCount(0)); }},
            {"Player 2 history", "Recent events associated with P2", [] { return std::to_string(historyPlayerCount(1)); }},
            {"Audio engine hooks", "Hive does not install audio hooks", [] { return "NONE"; }}
        };
        return list;
    }

    class FeatureSuitePopup final : public hive::ui::Window {
        int m_category = 0;
        CCNode* m_rows = nullptr;
        CCLabelTTF* m_pageLabel = nullptr;

        void makeLabel(
            CCNode* parent,
            std::string const& value,
            CCPoint position,
            float scale,
            ccColor3B color,
            float maxWidth = 0.f,
            bool rightAligned = false
        ) {
            if (!parent || value.empty()) return;
            auto label = CCLabelTTF::create(value.c_str(), "Arial", 24.f);
            if (!label) return;
            label->setAnchorPoint({rightAligned ? 1.f : 0.f, .5f});
            label->setPosition(position);
            label->setScale(maxWidth > 0.f && label->getContentSize().width > maxWidth ? scale * maxWidth / label->getContentSize().width : scale * 1.2f);
            label->setColor(color);
            if (maxWidth > 0.f && label->getContentSize().width > maxWidth) {
                label->setScale(scale * maxWidth / label->getContentSize().width);
            }
            parent->addChild(label);
        }

        geode::Button* makeButton(
            CCMenu* menu,
            const char* title,
            SEL_MenuHandler callback,
            CCPoint position,
            float scale,
            int tag = 0
        ) {
            if (!menu) return nullptr;
            auto item = hive::ui::menuButton(menu, title, {128.f, 30.f},
                position, this, callback, tag, false);
            return item;
        }

        void drawRows() {
            if (m_rows) {
                m_rows->removeFromParentAndCleanup(true);
                m_rows = nullptr;
            }

            const auto& data = insights();
            const float width = m_mainLayer->getContentSize().width;
            const float height = m_mainLayer->getContentSize().height;
            m_rows = CCNode::create();
            if (!m_rows) return;
            m_rows->setContentSize({width - 34.f, height - 152.f});
            m_rows->setAnchorPoint({0.f, 0.f});
            m_rows->setPosition({17.f, 88.f});
            m_mainLayer->addChild(m_rows, 2);

            const size_t start = static_cast<size_t>(m_category) * 10;
            for (size_t row = 0; row < 10; ++row) {
                const auto& item = data[start + row];
                const float y = m_rows->getContentSize().height - 13.f
                    - static_cast<float>(row) * 25.f;
                auto background = CCLayerColor::create(ccc4(40, 50, 69, 90),
                    width - 38.f, 22.f);
                if (background) {
                    background->setPosition({(width - 34.f) * .5f, y});
                    background->setOpacity(row % 2 == 0 ? 45 : 20);
                    m_rows->addChild(background, 0);
                }

                makeLabel(m_rows,
                    fmt::format("{:02}. {}  |  {}", start + row + 1, item.title, item.description),
                    {7.f, y}, .37f, ccc3(218, 225, 238), width - 190.f);
                std::string value = "N/A";
                try {
                    value = item.value ? item.value() : "N/A";
                } catch (...) {
                    value = "Unavailable";
                }
                makeLabel(m_rows, value,
                    {width - 45.f, y}, .42f, ccc3(255, 220, 120), 145.f, true);
            }

            if (m_pageLabel) {
                const auto text = fmt::format("CATEGORY {}/10  |  100 INSIGHTS",
                    m_category + 1);
                m_pageLabel->setString(text.c_str());
            }
        }

        void selectCategory(CCObject* sender) {
            if (!sender) return;
            m_category = std::clamp(sender->getTag(), 0, 9);
            drawRows();
        }

        void toggleHud(CCObject*) {
            hive::features::setSessionHudEnabled(!hive::features::sessionHudEnabled());
            drawRows();
        }

        void resetSession(CCObject*) {
            sessionStartedAt = Clock::now();
            sessionAttempts = 0;
            sessionDeaths = 0;
            sessionCompletions = 0;
            sessionBestProgress = 0;
            sessionPersonalBestImprovements = 0;
            recentRunDurations.clear();
            recentSessionProgress.clear();
            frameSamples.clear();
            trackedFrames = 0;
            frameSpikes = 0;
            severeFrameSpikes = 0;
            maxFrameTime = 0.f;
            minFrameDelta = 0.f;
            maxFrameDelta = 0.f;
            lastOutcomeAt = {};
            lastResetAt = Clock::now();
            attemptStartedAt = Clock::now();
            attemptRunning = activeLayer != nullptr;
            if (activeLayer) attachHud(activeLayer);
            drawRows();
        }

        void openInputLog(CCObject*) {
            hive::input::openHistory();
        }

        void togglePerformance(CCObject*) {
            hive::performance::setEnabled(!hive::performance::isEnabled());
            drawRows();
        }

    public:
        static FeatureSuitePopup* create() {
            auto node = new FeatureSuitePopup();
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
            const float height = std::clamp(screen.height * .90f, 420.f, 560.f);
            if (!Window::init(width, height)) return false;

            setTitle("HIVE FEATURE SUITE");
            setKeypadEnabled(true);

            auto categories = CCMenu::create();
            if (categories) {
                categories->setPosition({0.f, 0.f});
                static constexpr const char* names[] = {
                    "SESSION", "PERFORMANCE", "INPUT", "ATTEMPTS", "CREATOR",
                    "GOALS", "HUD", "WORKSPACE", "HISTORY", "SYSTEM"
                };
                for (int i = 0; i < 10; ++i) {
                    const int row = i / 5;
                    const int column = i % 5;
                    const float x = width * (static_cast<float>(column) + .5f) / 5.f;
                    const float y = height - 54.f - static_cast<float>(row) * 28.f;
                    makeButton(categories, names[i],
                        menu_selector(FeatureSuitePopup::selectCategory),
                        {x, y}, .36f, i);
                }
                m_mainLayer->addChild(categories, 4);
            }

            m_pageLabel = CCLabelTTF::create("CATEGORY 1/10  |  100 INSIGHTS", "Arial", 24.f);
            if (m_pageLabel) {
                m_pageLabel->setPosition({width * .5f, height - 105.f});
                m_pageLabel->setScale(.42f);
                m_pageLabel->setColor(ccc3(255, 225, 120));
                m_mainLayer->addChild(m_pageLabel, 4);
            }

            auto actions = CCMenu::create();
            if (actions) {
                actions->setPosition({0.f, 0.f});
                makeButton(actions,
                    hive::features::sessionHudEnabled() ? "HUD: ON" : "HUD: OFF",
                    menu_selector(FeatureSuitePopup::toggleHud),
                    {width * .17f, 43.f}, .42f);
                makeButton(actions, "RESET SESSION",
                    menu_selector(FeatureSuitePopup::resetSession),
                    {width * .42f, 43.f}, .42f);
                makeButton(actions, "INPUT LOG",
                    menu_selector(FeatureSuitePopup::openInputLog),
                    {width * .66f, 43.f}, .42f);
                makeButton(actions,
                    hive::performance::isEnabled() ? "FPS: ON" : "FPS: OFF",
                    menu_selector(FeatureSuitePopup::togglePerformance),
                    {width * .87f, 43.f}, .42f);
                m_mainLayer->addChild(actions, 4);
            }

            drawRows();
            return true;
        }
    };
}

namespace hive::features {
    bool sessionHudEnabled() {
        return savedBool(sessionHudKey, false);
    }

    void setSessionHudEnabled(bool enabled) {
        if (auto mod = Mod::get()) {
            mod->setSavedValue<bool>(sessionHudKey, enabled);
        }
        if (!enabled) {
            detachHud();
        } else if (activeLayer) {
            attachHud(activeLayer);
        }
    }

    void open() {
        if (auto popup = FeatureSuitePopup::create()) {
            popup->show();
        }
    }
}

class $modify(HiveFeatureSuitePlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        activeLayer = this;
        startAttempt();
        attachHud(this);
    }

    void update(float dt) {
        PlayLayer::update(dt);
        if (dt <= 0.f || dt > 2.f) return;

        currentFrameDelta = dt;
        ++trackedFrames;
        frameSamples.push_back(dt);
        if (frameSamples.size() > 600) frameSamples.pop_front();

        minFrameDelta = minFrameDelta <= 0.f ? dt : std::min(minFrameDelta, dt);
        maxFrameDelta = std::max(maxFrameDelta, dt);
        maxFrameTime = std::max(maxFrameTime, dt * 1000.f);
        if (attemptRunning && activeLayer == this) {
            const int progress = std::clamp(
                static_cast<int>(std::lround(getCurrentPercent())), 0, 100
            );
            static constexpr int milestones[] = {25, 50, 75, 90, 100};
            int crossed = 0;
            for (int milestone : milestones) {
                if (progress >= milestone && milestone > lastMilestoneThisAttempt) {
                    crossed = milestone;
                }
            }
            if (crossed > 0) {
                lastMilestoneThisAttempt = crossed;
                CCNode* overlayParent = m_uiLayer
                    ? static_cast<CCNode*>(m_uiLayer)
                    : static_cast<CCNode*>(this);
                hive::session::showMilestone(crossed, overlayParent);
            }
        }
        if (dt >= .0333f) ++frameSpikes;
        if (dt >= .050f) ++severeFrameSpikes;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        finishAttempt(static_cast<int>(std::lround(getCurrentPercent())), false);
        lastResetAt = Clock::now();
        startAttempt();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (m_playerDied) {
            finishAttempt(static_cast<int>(std::lround(getCurrentPercent())), true);
        }
    }

    void levelComplete() {
        finishAttempt(100, false);
        PlayLayer::levelComplete();
    }

    void onQuit() {
        if (activeLayer == this) {
            if (attemptRunning) {
                finishAttempt(static_cast<int>(std::lround(getCurrentPercent())), false);
            }
            activeLayer = nullptr;
            detachHud();
        }
        PlayLayer::onQuit();
    }
};
