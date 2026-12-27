#include "HotkeyController.hpp"

#include "ModMenuLayer.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/cocos.hpp>

using namespace geode::prelude;

namespace hive::menu {

namespace {

bool hasBlockingPopup(cocos2d::CCNode* node) {
    if (!node) {
        return false;
    }

    for (auto child : node->getChildrenExt<cocos2d::CCNode*>()) {
        if (geode::cast::typeinfo_cast<FLAlertLayer*>(child) || hasBlockingPopup(child)) {
            return true;
        }
    }

    return false;
}

}

HotkeyController& HotkeyController::get() {
    static HotkeyController controller;
    return controller;
}

void HotkeyController::initialize() {
    m_keybindListener = KeybindSettingPressedEventV3(Mod::get(), "menu-toggle").listen(
        [this](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) {
                this->toggleMenu();
            }
        }
    );
}

void HotkeyController::toggleMenu() {
    auto scene = cocos2d::CCDirector::sharedDirector()->getRunningScene();
    if (!scene) {
        return;
    }

    if (auto node = scene->getChildByID("local.geode-mods-workspace/hive-menu")) {
        static_cast<ModMenuLayer*>(node)->close();
        return;
    }

    if (hasBlockingPopup(scene)) {
        return;
    }

    if (auto menu = ModMenuLayer::create()) {
        scene->addChild(menu, 100000);
    }
}

}