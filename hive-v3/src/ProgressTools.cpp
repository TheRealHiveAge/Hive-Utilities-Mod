#include "ProgressTools.hpp"

#include "GameplayTools.hpp"
#include "InputMonitor.hpp"
#include "ModernUI.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    PlayLayer* activeProgressLayer = nullptr;
    constexpr size_t maxBookmarks = 30;

    int stableLevelId(GJGameLevel* level) {
        if (!level) return 0;
        if (level->m_levelID > 0) return static_cast<int>(level->m_levelID);

        const std::string name = level->m_levelName.c_str();
        uint32_t hash = 2166136261u;
        for (unsigned char ch : name) hash = (hash ^ ch) * 16777619u;
        return static_cast<int>((hash & 0x7fffffffu) + 1u);
    }

    int currentLevelId() {
        if (activeProgressLayer && activeProgressLayer->m_level) {
            return stableLevelId(activeProgressLayer->m_level);
        }
        return hive::attempts::currentLevelId();
    }

    std::string currentLevelName() {
        if (activeProgressLayer && activeProgressLayer->m_level) {
            return activeProgressLayer->m_level->m_levelName.c_str();
        }
        return hive::attempts::currentLevelName();
    }

    std::string bookmarkKey(int levelId) {
        return fmt::format("hive-v4.attempts.{}.bookmarks", levelId);
    }

    std::string csvEscape(std::string value) {
        if (value.find_first_of(",\"\r\n") == std::string::npos) return value;
        std::string result;
        result.reserve(value.size() + 2);
        result.push_back('"');
        for (char ch : value) {
            if (ch == '"') result.push_back('"');
            result.push_back(ch);
        }
        result.push_back('"');
        return result;
    }

    class CsvReportPopup final : public hive::ui::Window {
    public:
        static CsvReportPopup* create(std::string path) {
            auto node = new CsvReportPopup();
            if (node && node->init(std::move(path))) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init(std::string path) {
            const auto screen = CCDirector::sharedDirector()->getWinSize();
            const float width = std::clamp(screen.width * .72f, 440.f, 600.f);
            const float height = std::clamp(screen.height * .48f, 250.f, 330.f);
            if (!Window::init(width, height)) return false;

            setTitle("SESSION ANALYTICS REPORT");
            const bool success = !path.empty();
            hive::ui::label(m_mainLayer,
                success ? "Session analytics exported successfully." : "Could not export the session report.",
                {width * .5f, height - 96.f}, 14.f,
                success ? ccc3(140, 225, 190) : ccc3(255, 145, 145),
                {.5f, .5f}, width - 50.f);
            hive::ui::label(m_mainLayer,
                success ? path : "Check the Geode log for details.",
                {width * .5f, height - 140.f}, 9.f,
                ccc3(160, 177, 202), {.5f, .5f}, width - 50.f);

            if (success) {
                hive::ui::button(m_mainLayer, "OPEN EXPORT FOLDER", {210.f, 36.f},
                    {width * .5f, 62.f},
                    [path = std::move(path)](geode::Button*) {
                        geode::utils::file::openFolder(asp::fs::Path(path));
                    }, true);
            }
            return true;
        }
    };

    class ProgressBookmarksPopup final : public hive::ui::Window {
        CCNode* m_rows = nullptr;

        void refreshRows() {
            if (m_rows) {
                m_rows->removeFromParentAndCleanup(true);
                m_rows = nullptr;
            }

            const auto values = hive::progress::bookmarks();
            const float width = m_mainLayer->getContentSize().width;
            const float height = m_mainLayer->getContentSize().height;
            m_rows = CCNode::create();
            if (!m_rows) return;
            m_rows->setContentSize({width - 40.f, height - 145.f});
            m_rows->setAnchorPoint({0.f, 0.f});
            m_rows->setPosition({20.f, 88.f});
            m_mainLayer->addChild(m_rows, 2);

            const size_t visible = std::min<size_t>(12, values.size());
            const size_t start = values.size() - visible;
            const float railWidth = width - 136.f;

            for (size_t i = 0; i < visible; ++i) {
                const int progress = std::clamp(values[start + i], 0, 100);
                const float y = m_rows->getContentSize().height - 18.f
                    - static_cast<float>(i) * 22.f;

                hive::ui::label(m_rows, fmt::format("{:02}", start + i + 1),
                    {3.f, y}, 9.f, ccc3(125, 143, 169));

                auto rail = CCLayerColor::create(
                    ccc4(48, 60, 80, 255), railWidth, 8.f
                );
                if (rail) {
                    rail->ignoreAnchorPointForPosition(false);
                    rail->setAnchorPoint({0.f, .5f});
                    rail->setPosition({32.f, y});
                    m_rows->addChild(rail);
                }

                auto fill = CCLayerColor::create(
                    hive::ui::accent(),
                    std::max(2.f, railWidth * static_cast<float>(progress) / 100.f),
                    8.f
                );
                if (fill) {
                    fill->ignoreAnchorPointForPosition(false);
                    fill->setAnchorPoint({0.f, .5f});
                    fill->setPosition({32.f, y});
                    m_rows->addChild(fill, 1);
                }

                hive::ui::label(m_rows, fmt::format("{}%", progress),
                    {width - 88.f, y}, 10.f, ccc3(231, 237, 248));
            }

            if (values.empty()) {
                hive::ui::label(m_rows, "No progress bookmarks saved for this level.",
                    {width * .5f, m_rows->getContentSize().height * .5f},
                    11.f, ccc3(164, 179, 200), {.5f, .5f}, width - 60.f);
            }

            hive::ui::label(m_mainLayer,
                fmt::format("{} saved points  |  newest 12 shown", values.size()),
                {20.f, 68.f}, 9.f, ccc3(139, 155, 179));
        }

    public:
        static ProgressBookmarksPopup* create() {
            auto node = new ProgressBookmarksPopup();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            const auto screen = CCDirector::sharedDirector()->getWinSize();
            const float width = std::clamp(screen.width * .72f, 420.f, 560.f);
            const float height = std::clamp(screen.height * .78f, 360.f, 470.f);
            if (!Window::init(width, height)) return false;

            setTitle("PROGRESS BOOKMARKS");
            hive::ui::label(m_mainLayer, currentLevelName(),
                {20.f, height - 76.f}, 11.f,
                ccc3(222, 230, 244), {0.f, .5f}, width - 40.f);

            hive::ui::button(m_mainLayer, "CLEAR BOOKMARKS", {150.f, 34.f},
                {width * .27f, 42.f},
                [](geode::Button*) { hive::progress::clearBookmarks(); }, false);
            hive::ui::button(m_mainLayer, "EXPORT CSV", {150.f, 34.f},
                {width * .73f, 42.f},
                [](geode::Button*) {
                    const auto path = hive::progress::exportReport();
                    if (auto popup = CsvReportPopup::create(path)) popup->show();
                }, true);

            refreshRows();
            return true;
        }
    };
}

namespace hive::progress {
    bool saveBookmark() {
        auto mod = Mod::get();
        if (!mod || !activeProgressLayer || !activeProgressLayer->m_level) return false;

        const int levelId = stableLevelId(activeProgressLayer->m_level);
        if (levelId == 0) return false;

        const int value = std::clamp(
            static_cast<int>(std::lround(activeProgressLayer->getCurrentPercent())),
            0, 100
        );
        const auto key = bookmarkKey(levelId);
        auto values = mod->getSavedValue<std::vector<int>>(key, {});
        if (!values.empty() && values.back() == value) return false;

        values.push_back(value);
        if (values.size() > maxBookmarks) {
            values.erase(values.begin(),
                values.begin() + static_cast<std::ptrdiff_t>(values.size() - maxBookmarks));
        }
        mod->setSavedValue<std::vector<int>>(key, values);
        log::info("Saved progress bookmark: level {} at {}%", levelId, value);
        return true;
    }

    std::vector<int> bookmarks() {
        auto mod = Mod::get();
        const int levelId = currentLevelId();
        if (!mod || levelId == 0) return {};
        return mod->getSavedValue<std::vector<int>>(bookmarkKey(levelId), {});
    }

    void clearBookmarks() {
        auto mod = Mod::get();
        const int levelId = currentLevelId();
        if (!mod || levelId == 0) return;
        mod->setSavedValue<std::vector<int>>(bookmarkKey(levelId), {});
    }

    void openBookmarks() {
        if (auto popup = ProgressBookmarksPopup::create()) popup->show();
    }

    std::string exportReport() {
        auto mod = Mod::get();
        if (!mod) return {};

        const auto stats = hive::attempts::currentStats();
        const auto values = bookmarks();
        const auto outcomes = stats.recentProgress;
        const auto frame = hive::performance::frameStats();
        const auto rhythm = hive::input::rhythmStats();
        const auto holds = hive::input::holdStats();
        const auto input = hive::input::breakdownStats();
        const int levelId = currentLevelId();
        const auto name = currentLevelName();

        std::string csv =
            "record_type,level_id,level_name,metric_1,metric_2,metric_3,metric_4,metric_5,sequence,value\r\n";
        auto addRow = [&csv](std::vector<std::string> const& fields) {
            for (size_t i = 0; i < fields.size(); ++i) {
                if (i) csv.push_back(',');
                csv += csvEscape(fields[i]);
            }
            csv += "\r\n";
        };

        addRow({"summary", std::to_string(levelId), name,
            std::to_string(stats.attempts), std::to_string(stats.deaths),
            std::to_string(stats.completions), std::to_string(stats.bestProgress),
            std::to_string(stats.averageProgress), "", ""});

        addRow({"frame_summary", std::to_string(levelId), name,
            std::to_string(frame.samples), fmt::format("{:.2f}", frame.averageFps),
            fmt::format("{:.3f}", frame.averageMs), fmt::format("{:.3f}", frame.p95Ms),
            fmt::format("{:.3f}", frame.p99Ms), "spikes_33ms",
            std::to_string(frame.spikes)});
        addRow({"frame_spikes", std::to_string(levelId), name,
            std::to_string(frame.spikes), std::to_string(frame.severeSpikes),
            fmt::format("{:.3f}", frame.maximumMs), fmt::format("{:.3f}", frame.minimumMs),
            fmt::format("{:.3f}", frame.medianMs), "", ""});

        addRow({"rhythm_summary", std::to_string(levelId), name,
            std::to_string(rhythm.samples), fmt::format("{:.3f}", rhythm.averageGapMs),
            fmt::format("{:.3f}", rhythm.medianGapMs), fmt::format("{:.3f}", rhythm.deviationMs),
            fmt::format("{:.2f}", rhythm.consistencyPercent), "", ""});
        for (size_t i = 0; i < rhythm.recentGaps.size(); ++i) {
            addRow({"rhythm_sample", std::to_string(levelId), name, "", "", "", "", "",
                std::to_string(i + 1), fmt::format("{:.3f}", rhythm.recentGaps[i])});
        }

        addRow({"hold_summary", std::to_string(levelId), name,
            std::to_string(holds.samples), fmt::format("{:.3f}", holds.averageMs),
            fmt::format("{:.3f}", holds.medianMs), fmt::format("{:.3f}", holds.shortestMs),
            fmt::format("{:.3f}", holds.longestMs), "stddev_ms",
            fmt::format("{:.3f}", holds.deviationMs)});
        for (size_t i = 0; i < holds.recentDurations.size(); ++i) {
            addRow({"hold_sample", std::to_string(levelId), name, "", "", "", "", "",
                std::to_string(i + 1), fmt::format("{:.3f}", holds.recentDurations[i])});
        }

        const int p1 = input.pressCounts[0][0] + input.pressCounts[0][1] + input.pressCounts[0][2];
        const int p2 = input.pressCounts[1][0] + input.pressCounts[1][1] + input.pressCounts[1][2];
        addRow({"input_summary", std::to_string(levelId), name,
            std::to_string(input.totalPresses), std::to_string(input.totalReleases),
            std::to_string(p1), std::to_string(p2), "", "", ""});
        static constexpr const char* playerNames[] = {"P1", "P2"};
        static constexpr const char* actionNames[] = {"Jump", "Left", "Right"};
        for (int player = 0; player < 2; ++player) {
            for (int action = 0; action < 3; ++action) {
                addRow({"input_action", std::to_string(levelId), name,
                    playerNames[player], actionNames[action],
                    std::to_string(input.pressCounts[player][action]),
                    std::to_string(input.releaseCounts[player][action]), "", "", ""});
            }
        }

        for (size_t i = 0; i < frame.recentFrameTimesMs.size(); ++i) {
            addRow({"frame_sample", std::to_string(levelId), name, "", "", "", "", "",
                std::to_string(i + 1), fmt::format("{:.3f}", frame.recentFrameTimesMs[i])});
        }
        for (size_t i = 0; i < outcomes.size(); ++i) {
            addRow({"outcome", std::to_string(levelId), name, "", "", "", "", "",
                std::to_string(i + 1), std::to_string(outcomes[i])});
        }
        for (size_t i = 0; i < values.size(); ++i) {
            addRow({"bookmark", std::to_string(levelId), name, "", "", "", "", "",
                std::to_string(i + 1), std::to_string(values[i])});
        }

        const auto directory = mod->getSaveDir();
        if (auto result = geode::utils::file::createDirectoryAll(directory); !result) {
            log::error("Could not create export directory: {}", result.unwrapErr());
            return {};
        }

        const auto path = directory / fmt::format("hive-session-report-{}.csv", levelId);
        if (auto result = geode::utils::file::writeStringSafe(path, csv); !result) {
            log::error("Could not write attempt report: {}", result.unwrapErr());
            return {};
        }
        log::info("Session report exported to {}", path.string());
        return path.string();
    }
}

class $modify(HiveProgressToolsPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        activeProgressLayer = this;
    }

    void onQuit() {
        if (activeProgressLayer == this) activeProgressLayer = nullptr;
        PlayLayer::onQuit();
    }
};

$on_game(Loaded) {
    listenForKeybindSettingPresses("bookmark-progress",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::progress::saveBookmark();
        });

    listenForKeybindSettingPresses("open-progress-bookmarks",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) hive::progress::openBookmarks();
        });
}
