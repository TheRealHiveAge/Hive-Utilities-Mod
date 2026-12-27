#include "NotificationMonitor.hpp"

#include <Geode/cocos/draw_nodes/CCDrawNode.h>
#include <Geode/cocos/label_nodes/CCLabelBMFont.h>
#include <Geode/modify/MenuLayer.hpp>

#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace {

constexpr char kBadgeID[] = "local.geode-mods-workspace/profile-notification-badge";
constexpr float kBadgeHeight = 22.f;
constexpr float kBadgeLabelScale = .48f;

void updateBadge(MenuLayer* layer, std::size_t count) {
    auto button = layer->m_profileButton;
    if (!button) {
        return;
    }

    auto badge = button->getChildByID(kBadgeID);
    if (!badge) {
        badge = CCNode::create();
        if (!badge) {
            return;
        }
        badge->setID(kBadgeID);
        badge->setAnchorPoint({.5f, .5f});
        button->addChild(badge, 1000);
    }

    badge->removeAllChildrenWithCleanup(true);
    badge->setVisible(count > 0);
    if (count == 0) {
        return;
    }

    auto countText = count > 99 ? std::string("99+") : std::to_string(count);
    auto label = CCLabelBMFont::create(countText.c_str(), "bigFont.fnt");
    auto labelWidth = label ? label->getContentSize().width * kBadgeLabelScale : 0.f;
    auto width = std::max(kBadgeHeight, labelWidth + 10.f);
    badge->setContentSize({width, kBadgeHeight});

    auto background = CCDrawNode::create();
    if (background) {
        auto radius = kBadgeHeight * .5f;
        auto color = ccColor4F{.9f, .06f, .1f, 1.f};
        background->drawSegment(
            {radius, radius},
            {width - radius, radius},
            radius,
            color
        );
        badge->addChild(background);
    }

    if (label) {
        label->setScale(kBadgeLabelScale);
        label->setAnchorPoint({.5f, .5f});
        label->setPosition({width * .5f, kBadgeHeight * .5f});
        badge->addChild(label, 1);
    }

    auto buttonSize = button->getContentSize();
    badge->setPosition({buttonSize.width * .82f, buttonSize.height * .82f});
}

}

class $modify(HiveProfileNotificationBadge, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        if (auto monitor = hive::notifications::NotificationMonitor::get()) {
            monitor->addListener(this, [this](hive::notifications::NotificationUpdate const& update) {
                updateBadge(this, update.pendingCount);
            });
            updateBadge(this, monitor->pendingCount());
        }
        return true;
    }

    void onExit() {
        if (auto monitor = hive::notifications::NotificationMonitor::get()) {
            monitor->removeListener(this);
        }
        MenuLayer::onExit();
    }
};