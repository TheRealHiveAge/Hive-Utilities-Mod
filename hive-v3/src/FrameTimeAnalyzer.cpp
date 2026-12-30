#include "GameplayTools.hpp"

#include "ModernUI.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    class FrameTimeAnalyzerPopup final : public hive::ui::Window {
        static CCLabelTTF* addText(
            CCNode* parent, std::string const& text, CCPoint position,
            float size, ccColor3B color, CCPoint anchor = {0.f, .5f},
            float maxWidth = 0.f
        ) {
            return hive::ui::label(parent, text, position, size, color, anchor, maxWidth);
        }

        void metricCard(
            float x, float y, float width, char const* title,
            std::string const& value, char const* detail, bool warning = false
        ) {
            auto card = hive::ui::panel(
                m_mainLayer, {width, 72.f}, {x, y}, hive::ui::colors::card
            );
            if (!card) return;
            addText(card, title, {12.f, 54.f}, 9.f, ccc3(145, 162, 187));
            const auto accent = hive::ui::accent();
            addText(card, value, {12.f, 30.f}, 19.f,
                warning ? ccc3(255, 132, 113) : ccc3(accent.r, accent.g, accent.b));
            addText(card, detail, {12.f, 12.f}, 8.f,
                ccc3(135, 151, 176), {0.f, .5f}, width - 20.f);
        }

    public:
        static FrameTimeAnalyzerPopup* create() {
            auto node = new FrameTimeAnalyzerPopup();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            const auto screen = CCDirector::sharedDirector()->getWinSize();
            const float width = std::clamp(screen.width * .86f, 520.f, 700.f);
            const float height = std::clamp(screen.height * .82f, 420.f, 540.f);
            if (!Window::init(width, height)) return false;

            setTitle("FRAME TIME ANALYZER");
            const auto stats = hive::performance::frameStats();
            addText(m_mainLayer,
                "Rolling frame samples  /  collected while Performance HUD is active",
                {24.f, height - 78.f}, 10.f, ccc3(145, 163, 190),
                {0.f, .5f}, width - 48.f);

            const float gap = 10.f;
            const float cardWidth = (width - 58.f - gap * 3.f) / 4.f;
            const float cardY = height - 137.f;
            const struct Metric {
                const char* title;
                std::string value;
                const char* detail;
                bool warning;
            } metrics[] = {
                {"AVG FPS", fmt::format("{:.1f}", stats.averageFps),
                    "from mean frame time", false},
                {"AVG FRAME", fmt::format("{:.2f} ms", stats.averageMs),
                    "lower is faster", false},
                {"P95 FRAME", fmt::format("{:.2f} ms", stats.p95Ms),
                    "95% at or below", stats.p95Ms >= 33.3f},
                {"WORST FRAME", fmt::format("{:.2f} ms", stats.maximumMs),
                    "largest recent sample", stats.maximumMs >= 50.f}
            };
            for (int i = 0; i < 4; ++i) {
                const float x = 29.f + cardWidth * (static_cast<float>(i) + .5f)
                    + gap * static_cast<float>(i);
                metricCard(x, cardY, cardWidth, metrics[i].title,
                    metrics[i].value, metrics[i].detail, metrics[i].warning);
            }

            addText(m_mainLayer, "RECENT FRAME TIMES  /  OLDEST TO NEWEST",
                {25.f, height - 202.f}, 10.f, ccc3(160, 176, 199));

            const float chartLeft = 28.f;
            const float chartBottom = 114.f;
            const float chartWidth = width - 56.f;
            const float chartHeight = 116.f;
            auto baseline = CCLayerColor::create(
                ccc4(57, 69, 90, 255), chartWidth, 1.f
            );
            if (baseline) {
                baseline->ignoreAnchorPointForPosition(false);
                baseline->setAnchorPoint({0.f, .5f});
                baseline->setPosition({chartLeft, chartBottom});
                m_mainLayer->addChild(baseline);
            }

            const size_t visible = std::min<size_t>(60, stats.recentFrameTimesMs.size());
            if (visible > 0) {
                const size_t start = stats.recentFrameTimesMs.size() - visible;
                const float maxFrame = std::max(
                    16.7f, *std::max_element(
                        stats.recentFrameTimesMs.begin() + static_cast<std::ptrdiff_t>(start),
                        stats.recentFrameTimesMs.end()
                    )
                );
                const float chartMax = std::min(maxFrame, 100.f);
                const float barGap = 2.f;
                const float barWidth = std::max(2.f,
                    (chartWidth - barGap * static_cast<float>(visible - 1))
                        / static_cast<float>(visible)
                );

                for (size_t i = 0; i < visible; ++i) {
                    const float value = stats.recentFrameTimesMs[start + i];
                    const float barHeight = std::clamp(
                        (std::min(value, chartMax) / chartMax) * chartHeight,
                        2.f, chartHeight
                    );
                    const float x = chartLeft
                        + static_cast<float>(i) * (barWidth + barGap);
                    const auto fill = value >= 50.f ? ccc4(245, 125, 105, 255)
                        : value >= 33.3f ? ccc4(238, 180, 93, 255)
                        : ccc4(hive::ui::accent().r, hive::ui::accent().g,
                            hive::ui::accent().b, 255);
                    auto bar = CCLayerColor::create(fill, barWidth, barHeight);
                    if (!bar) continue;
                    bar->ignoreAnchorPointForPosition(false);
                    bar->setAnchorPoint({0.f, 0.f});
                    bar->setPosition({x, chartBottom + 1.f});
                    m_mainLayer->addChild(bar, 1);
                }

                addText(m_mainLayer,
                    fmt::format("{} samples  |  P99 {:.2f} ms  |  >33.3 ms: {}  |  >50 ms: {}",
                        stats.samples, stats.p99Ms, stats.spikes, stats.severeSpikes),
                    {width * .5f, 78.f}, 9.f, ccc3(177, 192, 215),
                    {.5f, .5f}, width - 48.f);
            } else {
                addText(m_mainLayer,
                    "No frame samples yet. Enable the Performance HUD during a level.",
                    {width * .5f, chartBottom + 42.f}, 11.f,
                    ccc3(156, 173, 197), {.5f, .5f}, width - 70.f);
                addText(m_mainLayer,
                    "The analyzer stores only the latest 240 frame times in memory.",
                    {width * .5f, 78.f}, 9.f, ccc3(125, 144, 171),
                    {.5f, .5f}, width - 50.f);
            }

            addText(m_mainLayer,
                fmt::format("MEDIAN {:.2f} ms   |   MIN {:.2f} ms   |   SAMPLES {}",
                    stats.medianMs, stats.minimumMs, stats.samples),
                {24.f, 46.f}, 9.f, ccc3(129, 147, 174));
            return true;
        }
    };
}

namespace hive::performance {
    void openFrameAnalyzer() {
        if (auto popup = FrameTimeAnalyzerPopup::create()) popup->show();
    }
}
