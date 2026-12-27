#pragma once

#include <Geode/Geode.hpp>

#include <algorithm>

namespace hive::ui {

inline void fitPopupToScreen(cocos2d::CCNode* popup, float width, float height) {
    auto winSize = cocos2d::CCDirector::sharedDirector()->getWinSize();
    if (winSize.width <= 0.f || winSize.height <= 0.f || width <= 0.f || height <= 0.f) {
        return;
    }

    constexpr float margin = 24.f;
    auto availableWidth = std::max(1.f, winSize.width - margin * 2.f);
    auto availableHeight = std::max(1.f, winSize.height - margin * 2.f);
    auto scale = std::min({1.f, availableWidth / width, availableHeight / height});
    popup->setScale(scale);
}

}