#pragma once

#include "NotificationState.hpp"

#include <Geode/binding/FriendRequestDelegate.hpp>
#include <Geode/binding/MessageListDelegate.hpp>
#include <Geode/binding/NotificationListDelegate.hpp>
#include <Geode/binding/ThreadMessageDelegate.hpp>
#include <Geode/cocos/base_nodes/CCNode.h>

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

class GameLevelManager;

namespace hive::notifications {

class NotificationMonitor final : public cocos2d::CCNode,
                                  public NotificationListDelegate,
                                  public MessageListDelegate,
                                  public FriendRequestDelegate,
                                  public ThreadMessageDelegate {
public:
    using ListenerID = std::uint64_t;
    using UpdateListener = std::function<void(NotificationUpdate const&)>;

    static void initialize();
    static NotificationMonitor* get();

    ListenerID addListener(cocos2d::CCNode* owner, UpdateListener listener);
    void removeListener(cocos2d::CCNode* owner);
    std::size_t pendingCount() const;
    bool isInitialized() const;

    void update(float dt) override;

    void loadNotificationsFinished(cocos2d::CCArray* notifications, int, int, int) override;
    void loadNotificationsFailed(int, GJErrorCode) override;
    void loadMessagesFinished(cocos2d::CCArray* messages, char const* key) override;
    void loadMessagesFailed(char const* key, GJErrorCode errorType) override;
    void loadFRequestsFinished(cocos2d::CCArray* requests, char const* key) override;
    void loadFRequestsFailed(char const* key, GJErrorCode errorType) override;
    void threadListFinished(cocos2d::CCArray* threads, int, int, int) override;
    void threadListFailed() override;
    void threadInvitesFinished(cocos2d::CCArray* invites) override;
    void threadInvitesFailed() override;

private:
    struct ListenerEntry {
        cocos2d::CCNode* owner = nullptr;
        ListenerID id = 0;
        UpdateListener callback;
    };

    bool init() override;
    void initialPoll(float);
    void pollSources();
    void pollNotifications(::GameLevelManager* manager);
    void pollMessages(::GameLevelManager* manager);
    void pollFriendRequests(::GameLevelManager* manager);
    void pollThreads(::GameLevelManager* manager);
    void completeSource(SocialSource source, std::vector<SocialEvent> events);
    void failSource(SocialSource source);
    void markSourceUnavailable(SocialSource source);
    void maybeFinishInitialScan();
    void notifyListeners(NotificationUpdate const& update);
    void clearDelegateIfIdle(SocialSource source, ::GameLevelManager* manager);
    bool threadRequestPending() const;

    static NotificationMonitor* s_instance;

    NotificationState m_state;
    std::array<bool, socialSourceCount> m_pending{};
    std::array<bool, socialSourceCount> m_initialCompleted{};
    std::array<float, socialSourceCount> m_pendingSeconds{};
    std::vector<ListenerEntry> m_listeners;
    ListenerID m_nextListenerID = 1;
    float m_pollSeconds = 0.f;
};

}