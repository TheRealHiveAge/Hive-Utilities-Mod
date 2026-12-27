#include "HotkeyController.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/cocos/touch_dispatcher/CCTouch.h>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace geode::prelude;

namespace {
    constexpr char kSavedPositionKey[] = "mobile-menu-button-position-saved";
    constexpr char kPositionXKey[] = "mobile-menu-button-x";
    constexpr char kPositionYKey[] = "mobile-menu-button-y";
    constexpr float kDragThreshold = 8.f;

    class HiveDraggableButton : public Button {
    public:
        static HiveDraggableButton* create(CCNode* node, ButtonCallback callback) {
            auto button = new HiveDraggableButton();
            if (button->initWithNode(node, std::move(callback))) {
                button->autorelease();
                return button;
            }
            delete button;
            return nullptr;
        }

        bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
            if (!Button::ccTouchBegan(touch, event)) {
                return false;
            }

            m_touchActive = true;
            m_touchId = touch->getID();
            m_startPosition = getPosition();
            m_startTouchPosition = getParent()->convertToNodeSpace(touch->getLocation());
            m_dragging = false;
            return true;
        }

        void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
            if (m_touchActive && touch->getID() == m_touchId) {
                auto currentTouchPosition = getParent()->convertToNodeSpace(touch->getLocation());
                auto delta = currentTouchPosition - m_startTouchPosition;
                if (!m_dragging && delta.x * delta.x + delta.y * delta.y >= kDragThreshold * kDragThreshold) {
                    m_dragging = true;
                }

                if (m_dragging) {
                    setPosition(clampedPosition(m_startPosition + delta));
                }
            }
            Button::ccTouchMoved(touch, event);
        }

        void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
            if (!m_touchActive || touch->getID() != m_touchId) {
                return;
            }

            auto wasDragging = m_dragging;
            m_touchActive = false;
            m_dragging = false;
            if (wasDragging) {
                savePosition();
                Button::ccTouchCancelled(touch, event);
                return;
            }
            Button::ccTouchEnded(touch, event);
        }

        void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
            if (m_touchActive && touch->getID() == m_touchId && m_dragging) {
                savePosition();
            }
            m_touchActive = false;
            m_dragging = false;
            Button::ccTouchCancelled(touch, event);
        }

        CCPoint clampedPosition(CCPoint position) {
            auto parent = getParent();
            auto bounds = parent->getContentSize();
            if (bounds.width <= 0.f || bounds.height <= 0.f) {
                bounds = CCDirector::sharedDirector()->getWinSize();
            }

            auto size = getContentSize();
            auto halfWidth = size.width * getScaleX() * .5f;
            auto halfHeight = size.height * getScaleY() * .5f;
            auto maxX = std::max(halfWidth, bounds.width - halfWidth);
            auto maxY = std::max(halfHeight, bounds.height - halfHeight);
            position.x = std::clamp(position.x, halfWidth, maxX);
            position.y = std::clamp(position.y, halfHeight, maxY);
            return position;
        }

    private:
        void savePosition() {
            auto mod = Mod::get();
            mod->setSavedValue(kSavedPositionKey, true);
            mod->setSavedValue(kPositionXKey, getPositionX());
            mod->setSavedValue(kPositionYKey, getPositionY());
        }

        bool m_touchActive = false;
        bool m_dragging = false;
        int m_touchId = -1;
        CCPoint m_startPosition;
        CCPoint m_startTouchPosition;
    };
}

class $modify(HiveMobileMenuButton, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto sprite = ButtonSprite::create("HIVE", "goldFont.fnt", "GJ_button_01.png", .65f);
        if (!sprite) {
            return true;
        }

        auto button = HiveDraggableButton::create(sprite, [](Button*) {
            hive::menu::HotkeyController::get().toggleMenu();
        });
        if (!button) {
            return true;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        button->setID("local.geode-mods-workspace/mobile-menu-button");
        auto defaultPosition = CCPoint{std::min(48.f, winSize.width / 2.f), std::min(42.f, winSize.height / 2.f)};
        auto mod = Mod::get();
        auto position = defaultPosition;
        if (mod->getSavedValue<bool>(kSavedPositionKey, false)) {
            position = CCPoint{
                mod->getSavedValue<float>(kPositionXKey, defaultPosition.x),
                mod->getSavedValue<float>(kPositionYKey, defaultPosition.y),
            };
        }
        button->setDragCancelDistance(0.f);
        this->addChild(button, 1000);
        button->setPosition(button->clampedPosition(position));
        return true;
    }
};