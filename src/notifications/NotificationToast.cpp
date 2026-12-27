#include "NotificationToast.hpp"
#include "../Localization.hpp"

#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/cocos/layers_scenes_transitions_nodes/CCLayer.h>
#include <Geode/ui/Label.hpp>
#include <Geode/Geode.hpp>

#include <algorithm>
#include <deque>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

using namespace geode::prelude;

namespace hive::notifications {

namespace {

constexpr char kNotificationPositionKey[] = "notification-position";
constexpr char kNotificationSoundKey[] = "notification-sound";
constexpr char kNotificationVolumeKey[] = "notification-volume";
constexpr float kToastDuration = 4.5f;
constexpr float kToastWidth = 330.f;
constexpr float kToastMargin = 18.f;
constexpr float kToastHeight = 82.f;

std::deque<NotificationToastMessage> g_queue;

std::string sourceName(SocialSource source) {
    switch (source) {
        case SocialSource::Notifications:
            return std::string(hive::i18n::text(hive::i18n::Text::NotificationType));
        case SocialSource::PrivateMessages:
            return std::string(hive::i18n::text(hive::i18n::Text::NotificationPrivateMessage));
        case SocialSource::FriendRequests:
            return std::string(hive::i18n::text(hive::i18n::Text::NotificationFriendRequest));
        case SocialSource::ThreadMessages:
            return std::string(hive::i18n::text(hive::i18n::Text::NotificationGroupMessage));
        case SocialSource::ThreadInvites:
            return std::string(hive::i18n::text(hive::i18n::Text::NotificationGroupInvitation));
        case SocialSource::Count: break;
    }
    return std::string(hive::i18n::text(hive::i18n::Text::NotificationType));
}

std::string truncateUtf8(std::string value, std::size_t maxBytes) {
    if (value.size() <= maxBytes) {
        return value;
    }
    auto end = maxBytes;
    while (end > 0 && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) {
        --end;
    }
    value.resize(end);
    value += "...";
    return value;
}

NotificationToastMessage makeEventMessage(SocialEvent const& event) {
    auto title = sourceName(event.source);
    if (!event.title.empty() && event.title != title) {
        title += " - " + event.title;
    }

    auto detail = event.sender;
    if (!event.message.empty()) {
        if (!detail.empty()) {
            detail += ": ";
        }
        detail += event.message;
    }
    if (detail.empty()) {
        detail = hive::i18n::text(hive::i18n::Text::NotificationGenericDetail);
    }
    return {std::move(title), truncateUtf8(std::move(detail), 110)};
}

std::string initialSummaryDetail(std::size_t count) {
    auto detail = std::string(hive::i18n::text(hive::i18n::Text::NotificationSummaryDetail));
    auto placeholder = detail.find("{}");
    if (placeholder != std::string::npos) {
        detail.replace(placeholder, 2, std::to_string(count));
    }
    return detail;
}

void playNotificationSound() {
    auto mod = Mod::get();
    if (!mod) {
        return;
    }

    auto volume = mod->hasSetting(kNotificationVolumeKey)
        ? mod->getSettingValue<float>(kNotificationVolumeKey)
        : .8f;
    volume = std::clamp(volume, 0.f, 1.f);
    if (volume <= 0.f) {
        return;
    }

    auto defaultPath = (mod->getResourcesDir() / "tin.wav").string();
    auto selectedPath = mod->hasSetting(kNotificationSoundKey)
        ? mod->getSettingValue<std::string>(kNotificationSoundKey)
        : std::string{};
    if (selectedPath.empty()) {
        selectedPath = defaultPath;
    }

    std::error_code error;
    if (!std::filesystem::exists(selectedPath, error)) {
        selectedPath = defaultPath;
    }
    error.clear();
    if (!std::filesystem::exists(selectedPath, error)) {
        return;
    }

    auto engine = FMODAudioEngine::sharedEngine();
    if (!engine) {
        return;
    }
    auto channel = engine->playEffect(selectedPath, 1.f, 1.f, volume);
    if (channel < 0 && selectedPath != defaultPath) {
        engine->playEffect(defaultPath, 1.f, 1.f, volume);
    }
}

}

NotificationToast* NotificationToast::s_active = nullptr;

void NotificationToast::handleUpdate(NotificationUpdate const& update) {
    if (update.initialSummary) {
        if (update.pendingCount > 0) {
            g_queue.push_back({
                std::string(hive::i18n::text(hive::i18n::Text::NotificationSummaryTitle)),
                initialSummaryDetail(update.pendingCount),
            });
        }
        NotificationToast::pump();
        return;
    }

    for (auto const& event : update.newEvents) {
        g_queue.push_back(makeEventMessage(event));
    }
    NotificationToast::pump();
}

void NotificationToast::showTestNotification() {
    g_queue.push_back({
        std::string(hive::i18n::text(hive::i18n::Text::NotificationTestTitle)),
        std::string(hive::i18n::text(hive::i18n::Text::NotificationTestDetail)),
    });
    NotificationToast::pump();
}

void NotificationToast::pump() {
    if (s_active || g_queue.empty()) {
        return;
    }

    auto scene = cocos2d::CCDirector::sharedDirector()->getRunningScene();
    if (!scene) {
        return;
    }

    auto message = std::move(g_queue.front());
    g_queue.pop_front();
    auto toast = NotificationToast::create(std::move(message));
    if (!toast) {
        return;
    }

    s_active = toast;
    scene->addChild(toast, 100000);
    playNotificationSound();
}

NotificationToast* NotificationToast::create(NotificationToastMessage message) {
    auto toast = new NotificationToast();
    if (toast->init(std::move(message))) {
        toast->autorelease();
        return toast;
    }
    delete toast;
    return nullptr;
}

bool NotificationToast::init(NotificationToastMessage message) {
    auto winSize = cocos2d::CCDirector::sharedDirector()->getWinSize();
    auto width = std::min(kToastWidth, winSize.width - 2.f * kToastMargin);
    if (width <= 0.f || !CCNode::init()) {
        return false;
    }

    this->setContentSize({width, kToastHeight});
    this->setAnchorPoint({.5f, .5f});
    this->setID("local.geode-mods-workspace/social-notification-toast");

    auto panel = CCLayerColor::create(ccc4(22, 27, 38, 242), width, kToastHeight);
    if (panel) {
        this->addChild(panel);
    }
    auto accent = CCLayerColor::create(ccc4(224, 36, 48, 255), 4.f, kToastHeight);
    if (accent) {
        this->addChild(accent, 1);
    }

    auto title = Label::create(message.title, "bigFont.fnt");
    if (title) {
        title->setScale(.48f);
        title->setMaxWidth(width - 28.f);
        title->setBreakWords(true);
        title->validate();
        title->setAnchorPoint({0.f, .5f});
        title->setPosition({14.f, kToastHeight - 23.f});
        this->addChild(title, 2);
    }

    auto detail = Label::create(message.detail, "chatFont.fnt");
    if (detail) {
        detail->setScale(.5f);
        detail->setMaxWidth(width - 28.f);
        detail->setBreakWords(true);
        detail->validate();
        detail->setAnchorPoint({0.f, .5f});
        detail->setPosition({14.f, 25.f});
        this->addChild(detail, 2);
    }

    auto leftSide = Mod::get()->hasSetting(kNotificationPositionKey)
        && Mod::get()->getSettingValue<std::string>(kNotificationPositionKey) == "Left";
    auto x = leftSide ? kToastMargin + width * .5f : winSize.width - kToastMargin - width * .5f;
    auto y = winSize.height - kToastMargin - kToastHeight * .5f;
    this->setPosition({x, y});
    this->scheduleOnce(schedule_selector(NotificationToast::dismiss), kToastDuration);
    return true;
}

void NotificationToast::dismiss(float) {
    if (s_active == this) {
        s_active = nullptr;
    }
    this->removeFromParentAndCleanup(true);
    NotificationToast::pump();
}

void NotificationToast::onExit() {
    cocos2d::CCNode::onExit();
    if (s_active == this) {
        s_active = nullptr;
    }
}

}