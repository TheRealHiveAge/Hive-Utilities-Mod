#include "InputMonitor.hpp"

#include "ModernUI.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    class InputHoldAnalyzerPopup final : public hive::ui::Window {
        static CCLabelTTF* addText(
            CCNode* parent, std::string const& text, CCPoint position,
            float size, ccColor3B color, CCPoint anchor = {0.f, .5f},
            float maxWidth = 0.f
        ) {
            return hive::ui::label(parent, text, position, size, color, anchor, maxWidth);
        }

        void metricCard(
            float x, float y, float width, char const* title,
            std::string const& value, char const* detail, bool highlight = false
        ) {
            auto card = hive::ui::panel(
                m_mainLayer, {width, 72.f}, {x, y}, hive::ui::colors::card
            );
            if (!card) return;
            addText(card, title, {12.f, 54.f}, 9.f, ccc3(145, 162, 187));
            const auto accent = hive::ui::accent();
            addText(card, value, {12.f, 30.f}, 19.f,
                highlight ? ccc3(accent.r, accent.g, accent.b)
                          : ccc3(239, 244, 252));
            addText(card, detail, {12.f, 12.f}, 8.f,
                ccc3(135, 151, 176), {0.f, .5f}, width - 20.f);
        }

    public:
        static InputHoldAnalyzerPopup* create() {
            auto node = new InputHoldAnalyzerPopup();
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

            setTitle("INPUT HOLD ANALYZER");
            const auto stats = hive::input::holdStats();
            addText(m_mainLayer,
                "Press-to-release duration  /  current attempt  /  local-only samples",
                {24.f, height - 78.f}, 10.f, ccc3(145, 163, 190),
                {0.f, .5f}, width - 48.f);

            const float gap = 10.f;
            const float cardWidth = (width - 58.f - gap * 3.f) / 4.f;
            const float cardY = height - 137.f;
            const struct Metric {
                const char* title;
                std::string value;
                const char* detail;
                bool highlight;
            } metrics[] = {
                {"AVERAGE HOLD", fmt::format("{:.0f} ms", stats.averageMs),
                    "mean press duration", false},
                {"MEDIAN HOLD", fmt::format("{:.0f} ms", stats.medianMs),
                    "middle duration", false},
                {"SHORTEST", fmt::format("{:.0f} ms", stats.shortestMs),
                    "quickest release", false},
                {"LONGEST", fmt::format("{:.0f} ms", stats.longestMs),
                    "longest registered hold", true}
            };
            for (int i = 0; i < 4; ++i) {
                const float x = 29.f + cardWidth * (static_cast<float>(i) + .5f)
                    + gap * static_cast<float>(i);
                metricCard(x, cardY, cardWidth, metrics[i].title,
                    metrics[i].value, metrics[i].detail, metrics[i].highlight);
            }

            addText(m_mainLayer, "RECENT HOLD DURATIONS  /  OLDEST TO NEWEST",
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

            const size_t visible = std::min<size_t>(32, stats.recentDurations.size());
            if (visible > 0) {
                const size_t start = stats.recentDurations.size() - visible;
                const float maxHold = std::max(
                    1.f, *std::max_element(
                        stats.recentDurations.begin() + static_cast<std::ptrdiff_t>(start),
                        stats.recentDurations.end()
                    )
                );
                const float barGap = 3.f;
                const float barWidth = std::max(3.f,
                    (chartWidth - barGap * static_cast<float>(visible - 1))
                        / static_cast<float>(visible)
                );

                for (size_t i = 0; i < visible; ++i) {
                    const float value = stats.recentDurations[start + i];
                    const float barHeight = std::clamp(
                        8.f + (value / maxHold) * (chartHeight - 8.f),
                        8.f, chartHeight
                    );
                    const float x = chartLeft
                        + static_cast<float>(i) * (barWidth + barGap);
                    auto bar = CCLayerColor::create(
                        hive::ui::accent(), barWidth, barHeight
                    );
                    if (!bar) continue;
                    bar->ignoreAnchorPointForPosition(false);
                    bar->setAnchorPoint({0.f, 0.f});
                    bar->setPosition({x, chartBottom + 1.f});
                    m_mainLayer->addChild(bar, 1);
                }

                addText(m_mainLayer,
                    fmt::format("{} holds  |  latest {:.0f} ms  |  deviation {:.1f} ms",
                        stats.samples, stats.recentDurations.back(), stats.deviationMs),
                    {width * .5f, 78.f}, 9.f, ccc3(177, 192, 215),
                    {.5f, .5f}, width - 48.f);
            } else {
                addText(m_mainLayer,
                    "No completed press/release pairs recorded yet.",
                    {width * .5f, chartBottom + 42.f}, 11.f,
                    ccc3(156, 173, 197), {.5f, .5f}, width - 70.f);
                addText(m_mainLayer,
                    "Samples shorter than 1 ms or longer than 30 seconds are ignored.",
                    {width * .5f, 78.f}, 9.f, ccc3(125, 144, 171),
                    {.5f, .5f}, width - 50.f);
            }

            addText(m_mainLayer,
                fmt::format("STANDARD DEVIATION  {:.1f} ms   |   SAMPLES  {}",
                    stats.deviationMs, stats.samples),
                {24.f, 46.f}, 9.f, ccc3(129, 147, 174));
            return true;
        }
    };
}

namespace hive::input {
    void openHoldAnalyzer() {
        if (auto popup = InputHoldAnalyzerPopup::create()) popup->show();
    }
}
