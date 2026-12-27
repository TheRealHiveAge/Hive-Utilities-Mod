#pragma once

#include <Geode/cocos/layers_scenes_transitions_nodes/CCLayer.h>
#include <Geode/binding/FLAlertLayerProtocol.hpp>

#include <vector>

namespace hive::menu {

class ModMenuLayer final : public cocos2d::CCLayer, public FLAlertLayerProtocol {
public:
    static ModMenuLayer* create();

    bool canClose() const noexcept;
    void close();
    void keyBackClicked() override;
    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void registerWithTouchDispatcher() override;
    void FLAlert_Clicked(FLAlertLayer* layer, bool btn2) override;

protected:
    bool init() override;

private:
    void showMainMenu();
    void updateOptions();
    void clearPanel();

    cocos2d::CCLayerColor* m_panel = nullptr;
    cocos2d::CCSize m_panelSize{};
    bool m_showContributions = false;
    bool m_restoreBackupPending = false;
    cocos2d::CCNode* m_optionsContainer = nullptr;
};

}
