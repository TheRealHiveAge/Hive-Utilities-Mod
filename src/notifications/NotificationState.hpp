#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>
#include <utility>

namespace hive::notifications {

enum class SocialSource : std::size_t {
    Notifications,
    PrivateMessages,
    FriendRequests,
    ThreadMessages,
    ThreadInvites,
    Count,
};

inline constexpr std::size_t socialSourceCount = static_cast<std::size_t>(SocialSource::Count);

struct SocialEvent {
    SocialSource source = SocialSource::Notifications;
    std::string id;
    std::string title;
    std::string sender;
    std::string message;
    std::string deduplicationKey;
    std::size_t pendingCount = 1;
};

struct NotificationUpdate {
    std::size_t pendingCount = 0;
    bool initialSummary = false;
    std::vector<SocialEvent> newEvents;
};

class NotificationState {
public:
    NotificationUpdate replaceSnapshot(SocialSource source, std::vector<SocialEvent> events) {
        auto previous = collectEvents();
        m_snapshots[static_cast<std::size_t>(source)] = std::move(events);
        auto current = collectEvents();
        return makeUpdate(previous, current);
    }

    NotificationUpdate finishInitialScan() {
        if (m_initialized) {
            return {this->pendingCount(), false, {}};
        }
        m_initialized = true;
        return {this->pendingCount(), true, {}};
    }

    std::size_t pendingCount() const {
        std::size_t count = 0;
        for (auto const& [key, event] : collectEvents()) {
            count += event.pendingCount;
        }
        return count;
    }

    bool isInitialized() const noexcept {
        return m_initialized;
    }

private:
    using EventMap = std::unordered_map<std::string, SocialEvent>;

    static std::string eventKey(SocialEvent const& event) {
        if (!event.deduplicationKey.empty()) {
            return "shared:" + event.deduplicationKey;
        }
        return std::to_string(static_cast<std::size_t>(event.source)) + ":" + event.id;
    }

    EventMap collectEvents() const {
        EventMap events;
        for (auto const& snapshot : m_snapshots) {
            for (auto const& event : snapshot) {
                auto key = eventKey(event);
                auto [it, inserted] = events.emplace(std::move(key), event);
                if (!inserted && it->second.pendingCount < event.pendingCount) {
                    it->second = event;
                } else if (!inserted) {
                    if (it->second.title.empty()) it->second.title = event.title;
                    if (it->second.sender.empty()) it->second.sender = event.sender;
                    if (it->second.message.empty()) it->second.message = event.message;
                }
            }
        }
        return events;
    }

    NotificationUpdate makeUpdate(EventMap const& previous, EventMap const& current) const {
        NotificationUpdate update;
        for (auto const& [key, event] : current) {
            update.pendingCount += event.pendingCount;
            if (m_initialized && !previous.contains(key)) {
                update.newEvents.push_back(event);
            }
        }
        std::sort(update.newEvents.begin(), update.newEvents.end(), [](auto const& left, auto const& right) {
            if (left.source != right.source) {
                return left.source < right.source;
            }
            return left.id < right.id;
        });
        return update;
    }

    std::array<std::vector<SocialEvent>, socialSourceCount> m_snapshots;
    bool m_initialized = false;
};

}