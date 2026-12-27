#include "../src/notifications/NotificationState.hpp"

#include <cassert>
#include <string>
#include <vector>

using namespace hive::notifications;

int main() {
    NotificationState state;

    SocialEvent nativeEvent{
        SocialSource::Notifications,
        "native-1",
        "Comment",
        "Player A",
        "Nice level",
        "comment-17",
    };
    SocialEvent duplicatedMessage{
        SocialSource::PrivateMessages,
        "message-17",
        "Message",
        "Player A",
        "Nice level",
        "comment-17",
    };
    state.replaceSnapshot(SocialSource::Notifications, {nativeEvent});
    auto pending = state.replaceSnapshot(SocialSource::PrivateMessages, {duplicatedMessage});
    assert(pending.pendingCount == 1);
    assert(pending.newEvents.empty());

    state.replaceSnapshot(SocialSource::FriendRequests, {
        {SocialSource::FriendRequests, "request-1", "Friend request", "Player B", "", "", 1},
    });
    auto initial = state.finishInitialScan();
    assert(initial.initialSummary);
    assert(initial.pendingCount == 2);
    assert(initial.newEvents.empty());
    assert(!state.finishInitialScan().initialSummary);

    auto added = state.replaceSnapshot(SocialSource::PrivateMessages, {
        duplicatedMessage,
        {SocialSource::PrivateMessages, "message-2", "Private message", "Player C", "Hi", "", 1},
    });
    assert(!added.initialSummary);
    assert(added.pendingCount == 3);
    assert(added.newEvents.size() == 1);
    assert(added.newEvents.front().id == "message-2");

    auto removed = state.replaceSnapshot(SocialSource::FriendRequests, {});
    assert(removed.pendingCount == 2);
    assert(removed.newEvents.empty());
}