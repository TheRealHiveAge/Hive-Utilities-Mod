#pragma once

#include "NotificationState.hpp"

#include <Geode/cocos/base_nodes/CCNode.h>

#include <string>

namespace hive::notifications {

struct NotificationToastMessage {
    std::string title;
    std::string detail;
};

class NotificationToast final : public cocos2d::CCNode {
public:
    static void handleUpdate(NotificationUpdate const& update);
    static void showTestNotification();
    static void pump();

private:
    static NotificationToast* create(NotificationToastMessage message);
    bool init(NotificationToastMessage message);
    void dismiss(float);
    void onExit() override;

    static NotificationToast* s_active;
};

}