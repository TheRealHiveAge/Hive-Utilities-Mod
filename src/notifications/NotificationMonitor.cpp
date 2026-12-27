#include "NotificationMonitor.hpp"
#include "NotificationToast.hpp"

#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJFriendRequest.hpp>
#include <Geode/binding/GJMessageThread.hpp>
#include <Geode/binding/GJNotification.hpp>
#include <Geode/binding/GJUserScore.hpp>
#include <Geode/binding/GJUserMessage.hpp>
#include <Geode/Geode.hpp>

#include <algorithm>
#include <ranges>
#include <string>
#include <utility>

using namespace geode::prelude;

namespace hive::notifications {

namespace {

constexpr float kPollInterval = 90.f;
constexpr float kRequestTimeout = 35.f;
constexpr int kPageSize = 100;

std::size_t indexOf(SocialSource source) {
    return static_cast<std::size_t>(source);
}

template <class T>
std::vector<T*> arrayItems(cocos2d::CCArray* array) {
    std::vector<T*> items;
    if (!array) {
        return items;
    }

    items.reserve(array->count());
    for (unsigned int index = 0; index < array->count(); ++index) {
        if (auto item = static_cast<T*>(array->objectAtIndex(index))) {
            items.push_back(item);
        }
    }
    return items;
}

}

NotificationMonitor* NotificationMonitor::s_instance = nullptr;

void NotificationMonitor::initialize() {
    if (s_instance) {
        return;
    }

    auto monitor = new NotificationMonitor();
    if (!monitor->init()) {
        delete monitor;
        return;
    }

    monitor->retain();
    s_instance = monitor;
    monitor->scheduleUpdate();
    monitor->scheduleOnce(schedule_selector(NotificationMonitor::initialPoll), 5.f);
}

NotificationMonitor* NotificationMonitor::get() {
    return s_instance;
}

bool NotificationMonitor::init() {
    return cocos2d::CCNode::init();
}

void NotificationMonitor::initialPoll(float) {
    this->pollSources();
}

void NotificationMonitor::update(float dt) {
    NotificationToast::pump();
    m_pollSeconds += dt;
    for (std::size_t index = 0; index < m_pending.size(); ++index) {
        if (!m_pending[index]) {
            continue;
        }
        m_pendingSeconds[index] += dt;
        if (m_pendingSeconds[index] >= kRequestTimeout) {
            this->failSource(static_cast<SocialSource>(index));
        }
    }

    if (m_pollSeconds >= kPollInterval) {
        m_pollSeconds = 0.f;
        this->pollSources();
    }
}

NotificationMonitor::ListenerID NotificationMonitor::addListener(
    cocos2d::CCNode* owner,
    UpdateListener listener
) {
    if (!owner || !listener) {
        return 0;
    }
    this->removeListener(owner);
    auto id = m_nextListenerID++;
    m_listeners.push_back({owner, id, std::move(listener)});
    return id;
}

void NotificationMonitor::removeListener(cocos2d::CCNode* owner) {
    std::erase_if(m_listeners, [owner](ListenerEntry const& entry) {
        return entry.owner == owner;
    });
}

std::size_t NotificationMonitor::pendingCount() const {
    return m_state.pendingCount();
}

bool NotificationMonitor::isInitialized() const {
    return m_state.isInitialized();
}

void NotificationMonitor::pollSources() {
    auto manager = GameLevelManager::get();
    if (!manager) {
        return;
    }

    this->pollNotifications(manager);
    this->pollMessages(manager);
    this->pollFriendRequests(manager);
    this->pollThreads(manager);
}

void NotificationMonitor::pollNotifications(::GameLevelManager* manager) {
    auto source = SocialSource::Notifications;
    auto index = indexOf(source);
    if (m_pending[index]) {
        return;
    }
    if (manager->m_notificationListDelegate && manager->m_notificationListDelegate != this) {
        this->markSourceUnavailable(source);
        return;
    }

    manager->m_notificationListDelegate = this;
    m_pending[index] = true;
    m_pendingSeconds[index] = 0.f;
    if (!manager->getNotifications(0, kPageSize) && m_pending[index]) {
        this->failSource(source);
    }
}

void NotificationMonitor::pollMessages(::GameLevelManager* manager) {
    auto source = SocialSource::PrivateMessages;
    auto index = indexOf(source);
    if (m_pending[index]) {
        return;
    }
    if (manager->m_messageListDelegate && manager->m_messageListDelegate != this) {
        this->markSourceUnavailable(source);
        return;
    }

    manager->m_messageListDelegate = this;
    m_pending[index] = true;
    m_pendingSeconds[index] = 0.f;
    manager->getUserMessages(false, 0, kPageSize);
}

void NotificationMonitor::pollFriendRequests(::GameLevelManager* manager) {
    auto source = SocialSource::FriendRequests;
    auto index = indexOf(source);
    if (m_pending[index]) {
        return;
    }
    if (manager->m_friendRequestDelegate && manager->m_friendRequestDelegate != this) {
        this->markSourceUnavailable(source);
        return;
    }

    manager->m_friendRequestDelegate = this;
    m_pending[index] = true;
    m_pendingSeconds[index] = 0.f;
    manager->getFriendRequests(false, 0, kPageSize, "", false);
}

void NotificationMonitor::pollThreads(::GameLevelManager* manager) {
    auto threadList = SocialSource::ThreadMessages;
    auto invites = SocialSource::ThreadInvites;
    auto threadIndex = indexOf(threadList);
    auto inviteIndex = indexOf(invites);
    if (m_pending[threadIndex] && m_pending[inviteIndex]) {
        return;
    }
    if (manager->m_threadMessageDelegate && manager->m_threadMessageDelegate != this) {
        this->markSourceUnavailable(threadList);
        this->markSourceUnavailable(invites);
        return;
    }

    manager->m_threadMessageDelegate = this;
    if (!m_pending[threadIndex]) {
        m_pending[threadIndex] = true;
        m_pendingSeconds[threadIndex] = 0.f;
        if (!manager->getThreads(0, "", 0, "") && m_pending[threadIndex]) {
            this->failSource(threadList);
        }
    }
    if (!m_pending[inviteIndex]) {
        m_pending[inviteIndex] = true;
        m_pendingSeconds[inviteIndex] = 0.f;
        if (!manager->getThreadInvites() && m_pending[inviteIndex]) {
            this->failSource(invites);
        }
    }
}

void NotificationMonitor::loadNotificationsFinished(cocos2d::CCArray* notifications, int, int, int) {
    std::vector<SocialEvent> events;
    for (auto notification : arrayItems<GJNotification>(notifications)) {
        if (!notification->m_showBadge || notification->m_notificationID <= 0) {
            continue;
        }
        events.push_back({
            SocialSource::Notifications,
            std::to_string(notification->m_notificationID),
            notification->m_title,
            notification->m_senderName,
            notification->m_body,
        });
    }
    this->completeSource(SocialSource::Notifications, std::move(events));
}

void NotificationMonitor::loadNotificationsFailed(int, GJErrorCode) {
    this->failSource(SocialSource::Notifications);
}

void NotificationMonitor::loadMessagesFinished(cocos2d::CCArray* messages, char const*) {
    std::vector<SocialEvent> events;
    for (auto message : arrayItems<GJUserMessage>(messages)) {
        if (message->m_read || message->m_outgoing || message->m_messageID <= 0) {
            continue;
        }
        events.push_back({
            SocialSource::PrivateMessages,
            std::to_string(message->m_messageID),
            message->m_title,
            message->m_username,
            message->m_content,
        });
    }
    this->completeSource(SocialSource::PrivateMessages, std::move(events));
}

void NotificationMonitor::loadMessagesFailed(char const*, GJErrorCode) {
    this->failSource(SocialSource::PrivateMessages);
}

void NotificationMonitor::loadFRequestsFinished(cocos2d::CCArray* requests, char const*) {
    std::vector<SocialEvent> events;
    for (auto request : arrayItems<GJFriendRequest>(requests)) {
        if (request->m_isRead || request->m_requestID <= 0) {
            continue;
        }
        auto manager = GameLevelManager::get();
        auto user = manager ? manager->storedFriendForAccountID(request->m_accountID) : nullptr;
        auto sender = user && !user->m_userName.empty()
            ? user->m_userName
            : std::to_string(request->m_accountID);
        events.push_back({
            SocialSource::FriendRequests,
            std::to_string(request->m_requestID),
            "",
            std::move(sender),
            request->m_message,
        });
    }
    this->completeSource(SocialSource::FriendRequests, std::move(events));
}

void NotificationMonitor::loadFRequestsFailed(char const*, GJErrorCode) {
    this->failSource(SocialSource::FriendRequests);
}

void NotificationMonitor::threadListFinished(cocos2d::CCArray* threads, int, int, int) {
    std::vector<SocialEvent> events;
    for (auto thread : arrayItems<GJMessageThread>(threads)) {
        if (thread->m_threadID <= 0 || thread->m_unreadCount <= 0) {
            continue;
        }
        auto name = thread->m_groupName.empty() ? thread->m_userName : thread->m_groupName;
        auto activity = thread->m_lastActivity.empty()
            ? std::to_string(thread->m_unreadCount)
            : thread->m_lastActivity;
        events.push_back({
            SocialSource::ThreadMessages,
            std::to_string(thread->m_threadID),
            name,
            thread->m_userName,
            thread->m_requestMessage,
            "thread:" + std::to_string(thread->m_threadID) + ":" + activity,
            static_cast<std::size_t>(thread->m_unreadCount),
        });
    }
    this->completeSource(SocialSource::ThreadMessages, std::move(events));
}

void NotificationMonitor::threadListFailed() {
    this->failSource(SocialSource::ThreadMessages);
}

void NotificationMonitor::threadInvitesFinished(cocos2d::CCArray* invites) {
    std::vector<SocialEvent> events;
    for (auto invite : arrayItems<GJMessageThread>(invites)) {
        if (invite->m_threadID <= 0) {
            continue;
        }
        auto name = invite->m_groupName.empty() ? invite->m_userName : invite->m_groupName;
        events.push_back({
            SocialSource::ThreadInvites,
            std::to_string(invite->m_threadID),
            name,
            invite->m_userName,
            invite->m_requestMessage,
        });
    }
    this->completeSource(SocialSource::ThreadInvites, std::move(events));
}

void NotificationMonitor::threadInvitesFailed() {
    this->failSource(SocialSource::ThreadInvites);
}

void NotificationMonitor::completeSource(SocialSource source, std::vector<SocialEvent> events) {
    auto update = m_state.replaceSnapshot(source, std::move(events));
    auto index = indexOf(source);
    m_pending[index] = false;
    m_pendingSeconds[index] = 0.f;
    m_initialCompleted[index] = true;
    this->clearDelegateIfIdle(source, GameLevelManager::get());
    if (m_state.isInitialized()) {
        this->notifyListeners(update);
    }
    this->maybeFinishInitialScan();
}

void NotificationMonitor::failSource(SocialSource source) {
    auto index = indexOf(source);
    m_pending[index] = false;
    m_pendingSeconds[index] = 0.f;
    m_initialCompleted[index] = true;
    this->clearDelegateIfIdle(source, GameLevelManager::get());
    this->maybeFinishInitialScan();
}

void NotificationMonitor::markSourceUnavailable(SocialSource source) {
    m_initialCompleted[indexOf(source)] = true;
    this->maybeFinishInitialScan();
}

void NotificationMonitor::maybeFinishInitialScan() {
    if (m_state.isInitialized() || !std::ranges::all_of(m_initialCompleted, [](bool done) { return done; })) {
        return;
    }
    auto update = m_state.finishInitialScan();
    this->notifyListeners(update);
}

void NotificationMonitor::notifyListeners(NotificationUpdate const& update) {
    NotificationToast::handleUpdate(update);
    auto listeners = m_listeners;
    for (auto const& entry : listeners) {
        if (entry.callback) {
            entry.callback(update);
        }
    }
}

void NotificationMonitor::clearDelegateIfIdle(SocialSource source, ::GameLevelManager* manager) {
    if (!manager) {
        return;
    }
    switch (source) {
        case SocialSource::Notifications:
            if (manager->m_notificationListDelegate == this) manager->m_notificationListDelegate = nullptr;
            break;
        case SocialSource::PrivateMessages:
            if (manager->m_messageListDelegate == this) manager->m_messageListDelegate = nullptr;
            break;
        case SocialSource::FriendRequests:
            if (manager->m_friendRequestDelegate == this) manager->m_friendRequestDelegate = nullptr;
            break;
        case SocialSource::ThreadMessages:
        case SocialSource::ThreadInvites:
            if (!this->threadRequestPending() && manager->m_threadMessageDelegate == this) {
                manager->m_threadMessageDelegate = nullptr;
            }
            break;
        case SocialSource::Count:
            break;
    }
}

bool NotificationMonitor::threadRequestPending() const {
    return m_pending[indexOf(SocialSource::ThreadMessages)] ||
        m_pending[indexOf(SocialSource::ThreadInvites)];
}

}