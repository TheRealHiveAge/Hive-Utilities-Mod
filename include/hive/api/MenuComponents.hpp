#pragma once

#include <Geode/Geode.hpp>
#include <Geode/cocos/extensions/GUI/CCScrollView/CCScrollView.h>
#include <Geode/cocos/label_nodes/CCLabelBMFont.h>
#include <Geode/cocos/label_nodes/CCLabelTTF.h>
#include <Geode/cocos/menu_nodes/CCMenu.h>
#include <Geode/cocos/menu_nodes/CCMenuItem.h>
#include <Geode/cocos/text_input_node/CCTextFieldTTF.h>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/ui/NineSlice.hpp>

#include <hive/api/ScreenLayout.hpp>

#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <utility>

namespace hive::api {

inline float menuTextScale() {
    auto mod = geode::Mod::get();
    if (!mod || !mod->hasSetting("menu-text-scale")) {
        return 1.f;
    }
    return std::clamp(mod->getSettingValue<float>("menu-text-scale"), .8f, 1.4f);
}

inline float menuControlScale() {
    auto mod = geode::Mod::get();
    if (!mod || !mod->hasSetting("menu-control-scale")) {
        return 1.f;
    }
    return std::clamp(mod->getSettingValue<float>("menu-control-scale"), .8f, 1.2f);
}

inline bool highContrastEnabled() {
    auto mod = geode::Mod::get();
    return mod && mod->hasSetting("menu-contrast")
        && mod->getSettingValue<std::string>("menu-contrast") == "High";
}

struct MenuPalette {
    static constexpr cocos2d::ccColor4B panel{25, 27, 33, 255};
    static constexpr cocos2d::ccColor4B sidebar{29, 31, 37, 255};
    static constexpr cocos2d::ccColor4B row{38, 41, 48, 255};
    static constexpr cocos2d::ccColor4B selected{49, 53, 62, 255};
    static constexpr cocos2d::ccColor4B accent{255, 215, 0, 255};
    static constexpr cocos2d::ccColor3B accentText{255, 215, 0};
    static constexpr cocos2d::ccColor3B text{255, 255, 255};
    static constexpr cocos2d::ccColor3B muted{190, 190, 190};
    static constexpr cocos2d::ccColor3B error{242, 92, 92};
};

inline cocos2d::CCPoint centeredPosition(cocos2d::CCNode* parent, cocos2d::CCPoint position) {
    auto size = parent->getContentSize();
    return {position.x + size.width / 2.f, position.y + size.height / 2.f};
}

inline cocos2d::CCSize fitPanelSize(
    cocos2d::CCSize viewport,
    cocos2d::CCSize targetResolution,
    float horizontalMargin = 18.f,
    float verticalMargin = 18.f
) {
    auto fitted = fitInside(
        {viewport.width, viewport.height},
        {targetResolution.width, targetResolution.height},
        horizontalMargin,
        verticalMargin
    );
    return {fitted.width, fitted.height};
}

inline cocos2d::CCLayerColor* createPanel(
    cocos2d::CCNode* parent,
    cocos2d::CCSize size,
    cocos2d::CCPoint position,
    cocos2d::ccColor4B color = MenuPalette::panel
) {
    if (!parent || size.width <= 0.f || size.height <= 0.f) {
        return nullptr;
    }

    auto panel = cocos2d::CCLayerColor::create({0, 0, 0, 0}, size.width, size.height);
    if (!panel) {
        return nullptr;
    }

    auto background = geode::NineSlice::create("GJ_square01.png");
    if (!background) {
        return nullptr;
    }
    background->setContentSize(size);
    background->setColor({color.r, color.g, color.b});
    background->setOpacity(color.a);
    background->setAnchorPoint({.5f, .5f});
    background->setPosition({size.width * .5f, size.height * .5f});
    panel->addChild(background, -1);
    panel->setAnchorPoint({.5f, .5f});
    panel->setPosition(centeredPosition(parent, position));
    parent->addChild(panel);
    return panel;
}

inline cocos2d::CCLabelBMFont* createGameLabel(
    cocos2d::CCNode* parent,
    std::string_view text,
    cocos2d::CCPoint position,
    float scale,
    cocos2d::ccColor3B color = {255, 255, 255},
    bool alignLeft = false,
    float maxWidth = 0.f,
    std::string_view font = "bigFont.fnt"
) {
    if (!parent || text.empty() || scale <= 0.f) {
        return nullptr;
    }

    auto textValue = std::string(text);
    auto fontValue = std::string(font);
    auto label = cocos2d::CCLabelBMFont::create(textValue.c_str(), fontValue.c_str());
    if (!label) {
        return nullptr;
    }

    scale *= menuTextScale();
    if (highContrastEnabled() && color == MenuPalette::muted) {
        color = {255, 255, 255};
    }
    if (maxWidth > 0.f && label->getContentSize().width > 0.f) {
        scale = std::min(scale, maxWidth / label->getContentSize().width);
    }
    label->setScale(scale);
    label->setColor(color);
    label->setAnchorPoint(alignLeft ? cocos2d::CCPoint{0.f, .5f} : cocos2d::CCPoint{.5f, .5f});
    label->setPosition(centeredPosition(parent, position));
    parent->addChild(label);
    return label;
}

inline cocos2d::CCLabelTTF* createModernLabel(
    cocos2d::CCNode* parent,
    std::string_view text,
    cocos2d::CCPoint position,
    float scale,
    cocos2d::ccColor3B color = MenuPalette::text,
    bool alignLeft = false,
    float maxWidth = 0.f
) {
    if (!parent || text.empty() || scale <= 0.f) {
        return nullptr;
    }

    auto textValue = std::string(text);
    auto label = cocos2d::CCLabelTTF::create(textValue.c_str(), "Arial", 22.f);
    if (!label) {
        return nullptr;
    }

    scale *= menuTextScale();
    if (highContrastEnabled() && color == MenuPalette::muted) {
        color = MenuPalette::text;
    }
    if (maxWidth > 0.f && label->getContentSize().width > 0.f) {
        scale = std::min(scale, maxWidth / label->getContentSize().width);
    }
    label->setScale(scale);
    label->setColor(color);
    label->setAnchorPoint(alignLeft ? cocos2d::CCPoint{0.f, .5f} : cocos2d::CCPoint{.5f, .5f});
    label->setPosition(centeredPosition(parent, position));
    parent->addChild(label);
    return label;
}

class MenuActionItem final : public cocos2d::CCMenuItemSprite {
public:
    static MenuActionItem* create(
        cocos2d::CCSize size,
        std::string_view title,
        std::string_view description,
        std::function<void()> callback,
        bool selected = false
    ) {
        if (size.width <= 0.f || size.height <= 0.f) {
            return nullptr;
        }
        auto normal = createSurface(size, title, false);
        auto pressed = createSurface(size, title, true);
        if (!normal || !pressed) {
            return nullptr;
        }
        if (!description.empty()) {
            auto descriptionText = std::string(description);
            for (auto surface : {normal, pressed}) {
                auto label = cocos2d::CCLabelTTF::create(descriptionText.c_str(), "Arial", 10.f);
                if (label) {
                    label->setColor(MenuPalette::muted);
                    label->setAnchorPoint({.5f, .5f});
                    label->setPosition({size.width * .5f, 11.f});
                    label->setDimensions({size.width - 16.f, 14.f});
                    label->setHorizontalAlignment(cocos2d::kCCTextAlignmentCenter);
                    surface->addChild(label, 2);
                }
            }
        }

        auto item = new MenuActionItem();
        if (!item || !item->initWithNormalSprite(normal, pressed, nullptr, nullptr, nullptr)) {
            delete item;
            return nullptr;
        }
        item->m_callback = std::move(callback);
        item->m_selected = selected;
        item->autorelease();
        return item;
    }

    void activate() override {
        if (this->isEnabled() && m_callback) {
            m_callback();
        }
    }

    bool isSelected() const noexcept {
        return m_selected;
    }

    void setCallback(std::function<void()> callback) {
        m_callback = std::move(callback);
    }

private:
    static cocos2d::CCSprite* createSurface(
        cocos2d::CCSize size,
        std::string_view title,
        bool pressed
    ) {
        if (title == "×") {
            if (auto close = cocos2d::CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png")) {
                return close;
            }
        }

        auto caption = title.empty() ? std::string(" ") : std::string(title);
        return ButtonSprite::create(
            caption.c_str(),
            static_cast<int>(size.width),
            0,
            .6f,
            true,
            "goldFont.fnt",
            pressed ? "GJ_button_02.png" : "GJ_button_01.png",
            size.height
        );
    }

    std::function<void()> m_callback;
    bool m_selected = false;
};

inline cocos2d::CCMenu* createMenuForItem(
    cocos2d::CCNode* parent,
    MenuActionItem* item,
    cocos2d::CCPoint position
) {
    if (!parent || !item) {
        return nullptr;
    }
    auto menu = cocos2d::CCMenu::createWithItem(item);
    if (!menu) {
        return nullptr;
    }
    menu->setPosition(centeredPosition(parent, position));
    parent->addChild(menu, 10);
    return menu;
}

inline cocos2d::CCMenu* createNavigationButton(
    cocos2d::CCNode* parent,
    std::string_view text,
    cocos2d::CCPoint position,
    cocos2d::CCSize size,
    bool selected,
    std::function<void()> callback
) {
    size.width *= menuControlScale();
    size.height *= menuControlScale();
    return createMenuForItem(
        parent,
        MenuActionItem::create(size, text, {}, std::move(callback), selected),
        position
    );
}

inline cocos2d::CCMenu* createActionRow(
    cocos2d::CCNode* parent,
    std::string_view title,
    std::string_view description,
    cocos2d::CCPoint position,
    float width,
    std::function<void()> callback,
    bool enabled = true
) {
    constexpr float height = 56.f;
    width *= menuControlScale();
    auto item = MenuActionItem::create(
        {width, height * menuControlScale()}, title, description, std::move(callback)
    );
    if (item) {
        item->setEnabled(enabled);
    }
    return createMenuForItem(parent, item, position);
}

struct TextInputControl {
    cocos2d::CCMenu* menu = nullptr;
    cocos2d::CCTextFieldTTF* field = nullptr;
};

inline TextInputControl createTextInput(
    cocos2d::CCNode* parent,
    std::string_view placeholder,
    std::string_view value,
    cocos2d::CCPoint position,
    cocos2d::CCSize size
) {
    if (!parent || size.width <= 0.f || size.height <= 0.f) {
        return {};
    }

    auto item = MenuActionItem::create(size, {}, {}, [] {});
    if (!item) {
        return {};
    }
    auto placeholderValue = std::string(placeholder);
    auto field = cocos2d::CCTextFieldTTF::textFieldWithPlaceHolder(
        placeholderValue.c_str(), "Arial", std::min(20.f, size.height * .45f)
    );
    if (!field) {
        return {};
    }
    auto fieldValue = std::string(value);
    field->setString(fieldValue.c_str());
    field->setColor(MenuPalette::text);
    field->setAnchorPoint({.5f, .5f});
    field->setPosition({size.width / 2.f, size.height / 2.f});
    item->addChild(field, 3);

    auto menu = createMenuForItem(parent, item, position);
    if (!menu) {
        return {};
    }
    item->setEnabled(true);
    item->setCallback([field] { field->attachWithIME(); });
    return {menu, field};
}

struct ScrollArea {
    cocos2d::extension::CCScrollView* view = nullptr;
    cocos2d::CCNode* content = nullptr;
};

inline ScrollArea createScrollArea(
    cocos2d::CCNode* parent,
    cocos2d::CCSize viewSize,
    cocos2d::CCPoint position,
    float contentHeight
) {
    if (!parent || viewSize.width <= 0.f || viewSize.height <= 0.f || contentHeight < viewSize.height) {
        return {};
    }

    auto content = cocos2d::CCNode::create();
    if (!content) {
        return {};
    }
    content->setContentSize({viewSize.width, contentHeight});
    auto view = cocos2d::extension::CCScrollView::create(viewSize, content);
    if (!view) {
        return {};
    }
    view->setDirection(cocos2d::extension::kCCScrollViewDirectionVertical);
    view->setBounceable(false);
    view->setClippingToBounds(true);
    view->setAnchorPoint({.5f, .5f});
    view->setPosition(centeredPosition(parent, position));
    parent->addChild(view, 1);
    view->setContentOffset({0.f, viewSize.height - contentHeight});
    return {view, content};
}

}
