#pragma once

#include <Geode/Geode.hpp>

namespace hive::session {
    bool milestoneAlertsEnabled();
    void setMilestoneAlertsEnabled(bool enabled);
    void showMilestone(int progress, cocos2d::CCNode* parent);
    void openGoalManager();
    void openAttemptAnalyzer();
}
