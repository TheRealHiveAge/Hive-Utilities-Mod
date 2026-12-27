#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(HiveUtilitiesMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto sprite = ButtonSprite::create("HIVE");
        if (!sprite) {
            log::error("Hive Utilities: failed to create menu button sprite");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(HiveUtilitiesMenuLayer::onHiveUtilitiesPressed)
        );
        if (!button) {
            log::error("Hive Utilities: failed to create menu button");
            return true;
        }

        auto menu = CCMenu::create();
        if (!menu) {
            log::error("Hive Utilities: failed to create menu container");
            return true;
        }

        menu->addChild(button);
        menu->setPosition({58.f, 36.f});
        this->addChild(menu, 100);

        return true;
    }

    void onHiveUtilitiesPressed(CCObject*) {
        auto alert = FLAlertLayer::create(
            "Hive Utilities",
            "The clean interface foundation is running. Feature modules will be added after this baseline is verified in-game.",
            "Close"
        );

        if (alert) {
            alert->show();
        }
    }
};
