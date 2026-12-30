#include "InputMonitor.hpp"

#include "ModernUI.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <array>
#include <string>

using namespace geode::prelude;

namespace {
    class InputBreakdownPopup final : public hive::ui::Window {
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
                m_mainLayer, {width, 66.f}, {x, y}, hive::ui::colors::card
            );
            if (!card) return;
            addText(card, title, {10.f, 49.f}, 8.f, ccc3(145, 162, 187));
            const auto accent = hive::ui::accent();
            addText(card, value, {10.f, 27.f}, 18.f,
                highlight ? ccc3(accent.r, accent.g, accent.b)
                          : ccc3(239, 244, 252));
            addText(card, detail, {10.f, 10.f}, 8.f,
                ccc3(135, 151, 176), {0.f, .5f}, width - 18.f);
        }

        void playerSection(
            int player, float x, float width, float top,
            hive::input::InputBreakdownStats const& stats,
            int maxCount
        ) {
            const char* playerName = player == 0 ? "PLAYER 1" : "PLAYER 2";
            const int total = stats.pressCounts[player][0]
                + stats.pressCounts[player][1] + stats.pressCounts[player][2];
            addText(m_mainLayer, fmt::format("{}  /  {} PRESSES", playerName, total),
                {x, top}, 10.f, ccc3(215, 225, 241));

            static constexpr const char* actions[] = {"JUMP", "LEFT", "RIGHT"};
            const float barWidth = width - 96.f;
            for (int i = 0; i < 3; ++i) {
                const float y = top - 48.f - static_cast<float>(i) * 58.f;
                const int presses = stats.pressCounts[player][i];
                const int releases = stats.releaseCounts[player][i];
                const float ratio = maxCount > 0
                    ? static_cast<float>(presses) / static_cast<float>(maxCount)
                    : 0.f;

                addText(m_mainLayer, actions[i], {x, y + 13.f},
                    9.f, ccc3(163, 180, 204));
                addText(m_mainLayer, fmt::format("{}", presses),
                    {x + 72.f, y + 13.f}, 10.f, ccc3(240, 244, 251));

                auto rail = CCLayerColor::create(
                    ccc4(49, 61, 80, 255), barWidth, 7.f
                );
                if (rail) {
                    rail->ignoreAnchorPointForPosition(false);
                    rail->setAnchorPoint({0.f, .5f});
                    rail->setPosition({x, y - 2.f});
                    m_mainLayer->addChild(rail);
                }

                if (presses > 0) {
                    const auto accent = hive::ui::accent();
                    auto fill = CCLayerColor::create(
                        ccc4(accent.r, accent.g, accent.b, 255),
                        std::max(2.f, barWidth * ratio), 7.f
                    );
                    if (fill) {
                        fill->ignoreAnchorPointForPosition(false);
                        fill->setAnchorPoint({0.f, .5f});
                        fill->setPosition({x, y - 2.f});
                        m_mainLayer->addChild(fill, 1);
                    }
                }

                addText(m_mainLayer, fmt::format("RELEASES {}", releases),
                    {x, y - 18.f}, 8.f, ccc3(126, 145, 172));
            }
        }

    public:
        static InputBreakdownPopup* create() {
            auto node = new InputBreakdownPopup();
            if (node && node->init()) {
                node->autorelease();
                return node;
            }
            CC_SAFE_DELETE(node);
            return nullptr;
        }

        bool init() override {
            const auto screen = CCDirector::sharedDirector()->getWinSize();
            const float width = std::clamp(screen.width * .88f, 540.f, 720.f);
            const float height = std::clamp(screen.height * .86f, 440.f, 560.f);
            if (!Window::init(width, height)) return false;

            setTitle("INPUT BREAKDOWN");
            const auto stats = hive::input::breakdownStats();
            const float player1 = static_cast<float>(
                stats.pressCounts[0][0] + stats.pressCounts[0][1] + stats.pressCounts[0][2]
            );
            const float player2 = static_cast<float>(
                stats.pressCounts[1][0] + stats.pressCounts[1][1] + stats.pressCounts[1][2]
            );
            const float total = player1 + player2;
            const float cardWidth = (width - 66.f) / 4.f;
            const float topY = height - 112.f;

            const struct Metric {
                const char* title;
                std::string value;
                const char* detail;
                bool highlight;
            } metrics[] = {
                {"TOTAL PRESSES", fmt::format("{}", stats.totalPresses),
                    "all registered inputs", false},
                {"TOTAL RELEASES", fmt::format("{}", stats.totalReleases),
                    "completed release events", false},
                {"PLAYER 1 SHARE", fmt::format("{:.1f}%",
                    total > 0.f ? player1 * 100.f / total : 0.f),
                    "of all presses", true},
                {"PLAYER 2 SHARE", fmt::format("{:.1f}%",
                    total > 0.f ? player2 * 100.f / total : 0.f),
                    "of all presses", false}
            };
            for (int i = 0; i < 4; ++i) {
                const float x = 29.f + cardWidth * (static_cast<float>(i) + .5f);
                metricCard(x, topY, cardWidth - 7.f, metrics[i].title,
                    metrics[i].value, metrics[i].detail, metrics[i].highlight);
            }

            addText(m_mainLayer, "ACTION DISTRIBUTION  /  PRESS COUNTS AND RELEASES",
                {26.f, height - 166.f}, 9.f, ccc3(151, 168, 191));

            int maxCount = 0;
            for (int player = 0; player < 2; ++player) {
                for (int action = 0; action < 3; ++action) {
                    maxCount = std::max(maxCount, stats.pressCounts[player][action]);
                }
            }
            const float sectionWidth = (width - 78.f) * .5f;
            const float leftX = 29.f;
            const float rightX = width * .52f;
            const float sectionTop = height - 198.f;
            playerSection(0, leftX, sectionWidth, sectionTop, stats, maxCount);
            playerSection(1, rightX, sectionWidth, sectionTop, stats, maxCount);

            addText(m_mainLayer,
                hive::input::isPlatformerMode()
                    ? "Platformer inputs: Jump, Left and Right."
                    : "Classic mode: only Jump inputs are counted.",
                {width * .5f, 39.f}, 9.f, ccc3(136, 154, 179),
                {.5f, .5f}, width - 50.f);
            return true;
        }
    };
}

namespace hive::input {
    void openBreakdownAnalyzer() {
        if (auto popup = InputBreakdownPopup::create()) popup->show();
    }
}
