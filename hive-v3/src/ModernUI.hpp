#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/NineSlice.hpp>

#include <algorithm>
#include <string>
#include <utility>

namespace hive::ui {
    using namespace geode::prelude;

    namespace colors {
        inline constexpr ccColor4B backdrop{7, 10, 18, 218};
        inline constexpr ccColor4B surface{18, 23, 34, 255};
        inline constexpr ccColor4B raised{25, 32, 46, 255};
        inline constexpr ccColor4B card{29, 37, 53, 255};
        inline constexpr ccColor4B border{53, 66, 88, 255};
        inline constexpr ccColor4B muted{151, 165, 187, 255};
        inline constexpr ccColor4B text{235, 241, 250, 255};
        inline constexpr ccColor4B violet{139, 111, 255, 255};
        inline constexpr ccColor4B cyan{65, 202, 220, 255};
        inline constexpr ccColor4B danger{239, 102, 122, 255};
    }

    struct Theme {
        char const* name;
        ccColor3B accent;
        ccColor3B tint;
    };
    inline constexpr Theme themes[] = {
        {"Obsidian", {139, 111, 255}, {18, 18, 24}},
        {"Arctic", {65, 202, 220}, {14, 26, 34}},
        {"Rose", {240, 100, 160}, {32, 16, 26}},
        {"Emerald", {60, 200, 130}, {12, 28, 22}},
        {"Amber", {240, 170, 50}, {32, 24, 12}},
        {"Crimson", {230, 70, 80}, {32, 14, 16}},
        {"Midnight", {80, 140, 255}, {8, 12, 30}},
    };

    inline Theme theme() {
        const auto name = Mod::get()->getSavedValue<std::string>("hive-v4.theme", "Obsidian");
        for (auto const& item : themes) if (name == item.name) return item;
        return themes[0];
    }

    inline ccColor4B accent() {
        const auto color = theme().accent;
        return ccc4(color.r, color.g, color.b, 255);
    }

    inline bool glassEnabled() {
        return Mod::get()->getSavedValue<bool>("hive-v4.glass", true);
    }

    // Desfoque gaussiano em uma direcao; usado em duas passadas.
    inline CCGLProgram* blurProgram(float stepX, float stepY) {
        static constexpr char const* vertex = R"(
            attribute vec4 a_position;
            attribute vec2 a_texCoord;
            attribute vec4 a_color;
            #ifdef GL_ES
            varying mediump vec2 v_texCoord;
            #else
            varying vec2 v_texCoord;
            #endif
            void main() {
                gl_Position = CC_MVPMatrix * a_position;
                v_texCoord = a_texCoord;
            }
        )";
        static constexpr char const* fragment = R"(
            #ifdef GL_ES
            precision mediump float;
            #endif
            varying vec2 v_texCoord;
            uniform sampler2D CC_Texture0;
            uniform vec2 u_step;
            void main() {
                vec3 sum = vec3(0.0);
                float total = 0.0;
                for (int i = -8; i <= 8; i++) {
                    float x = float(i);
                    float weight = exp(-x * x / 28.0);
                    sum += texture2D(CC_Texture0, v_texCoord + u_step * x).rgb * weight;
                    total += weight;
                }
                gl_FragColor = vec4(sum / total, 1.0);
            }
        )";
        auto program = new CCGLProgram();
        if (!program->initWithVertexShaderByteArray(vertex, fragment)) {
            program->release();
            return nullptr;
        }
        program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
        program->addAttribute(kCCAttributeNameColor, kCCVertexAttrib_Color);
        program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
        program->link();
        program->updateUniforms();
        program->autorelease();
        program->use();
        program->setUniformLocationWith2f(program->getUniformLocationForName("u_step"), stepX, stepY);
        return program;
    }

    // Copia da cena atual desfocada, no tamanho da tela.
    inline CCSprite* blurredScene(CCNode* scene) {
        const auto size = CCDirector::sharedDirector()->getWinSize();
        const int width = static_cast<int>(size.width);
        const int height = static_cast<int>(size.height);
        auto first = CCRenderTexture::create(width, height);
        auto second = CCRenderTexture::create(width, height);
        auto horizontal = blurProgram(2.5f / size.width, 0.f);
        auto vertical = blurProgram(0.f, 2.5f / size.height);
        if (!first || !second || !horizontal || !vertical) return nullptr;

        first->beginWithClear(0.f, 0.f, 0.f, 1.f);
        scene->visit();
        first->end();

        auto pass = CCSprite::createWithTexture(first->getSprite()->getTexture());
        pass->setFlipY(true);
        pass->setPosition({size.width * .5f, size.height * .5f});
        pass->setShaderProgram(horizontal);
        second->beginWithClear(0.f, 0.f, 0.f, 1.f);
        pass->visit();
        second->end();

        auto result = CCSprite::createWithTexture(second->getSprite()->getTexture());
        result->setFlipY(true);
        result->setPosition({size.width * .5f, size.height * .5f});
        result->setShaderProgram(vertical);
        return result;
    }

    // Retangulo arredondado preenchendo o pai a partir de (0, 0).
    inline void rounded(CCNode* parent, CCSize size, ccColor3B color, GLubyte opacity) {
        auto box = geode::NineSlice::create("square02b_001.png");
        if (!box) return;
        box->setContentSize({size.width * 2.f, size.height * 2.f});
        box->setScale(.5f);
        box->setAnchorPoint({.5f, .5f});
        box->setPosition({size.width * .5f, size.height * .5f});
        box->setColor(color);
        box->setOpacity(opacity);
        parent->addChild(box, -1);
    }

    inline CCLabelTTF* label(
        CCNode* parent,
        std::string const& value,
        CCPoint position,
        float fontSize = 14.f,
        ccColor3B color = ccc3(235, 241, 250),
        CCPoint anchor = {0.f, .5f},
        float maxWidth = 0.f
    ) {
        if (!parent || value.empty()) return nullptr;
        auto result = CCLabelTTF::create((value + " ").c_str(), "Arial", fontSize);
        if (!result) return nullptr;
        result->ignoreAnchorPointForPosition(false);
        result->setAnchorPoint(anchor);
        result->setPosition(position);
        if (maxWidth > 0.f && result->getContentSize().width > maxWidth) {
            result->setScale(maxWidth / result->getContentSize().width);
        }
        result->setColor(color);
        parent->addChild(result);
        return result;
    }

    inline CCLayerColor* rect(
        CCNode* parent,
        CCSize size,
        CCPoint position,
        ccColor4B color,
        int zOrder = 0
    ) {
        if (!parent) return nullptr;
        auto result = CCLayerColor::create(color, size.width, size.height);
        if (!result) return nullptr;
        result->ignoreAnchorPointForPosition(false);
        result->setAnchorPoint({.5f, .5f});
        result->setPosition(position);
        parent->addChild(result, zOrder);
        return result;
    }

    inline CCNode* panel(
        CCNode* parent,
        CCSize size,
        CCPoint center,
        ccColor4B color = colors::card
    ) {
        if (!parent) return nullptr;
        auto node = CCNode::create();
        if (!node) return nullptr;
        node->setContentSize(size);
        node->setAnchorPoint({.5f, .5f});
        node->setPosition(center);
        rounded(node, size, ccc3(255, 255, 255), 14);
        parent->addChild(node);
        return node;
    }

    inline geode::Button* button(
        CCNode* parent,
        std::string const& text,
        CCSize size,
        CCPoint center,
        geode::Button::ButtonCallback callback,
        bool primary = false,
        bool compact = false
    ) {
        if (!parent) return nullptr;
        auto face = CCNode::create();
        if (!face) return nullptr;
        face->setContentSize(size);

        const auto tint = accent();
        rounded(face, size, primary ? ccc3(tint.r, tint.g, tint.b) : ccc3(255, 255, 255), primary ? 120 : 24);

        const auto textColor = primary ? ccc3(255, 255, 255) : ccc3(226, 234, 247);
        auto caption = CCLabelTTF::create((" " + text + " ").c_str(), "Arial", compact ? 12.f : 13.f);
        if (caption) {
            caption->setPosition({size.width * .5f, size.height * .5f});
            caption->setColor(textColor);
            const float maxText = size.width - (compact ? 16.f : 24.f);
            if (caption->getContentSize().width > maxText) {
                caption->setScale(maxText / caption->getContentSize().width);
            }
            face->addChild(caption, 2);
        }

        auto result = geode::Button::createWithNode(face, std::move(callback));
        if (!result) return nullptr;
        result->setContentSize(size);
        result->setPosition(center);
        result->setAnimationType(geode::Button::AnimationType::Scale);
        result->setScaleMultiplier(.965f);
        result->setSelectedDuration(.08f);
        result->setUnselectedDuration(.12f);
        result->setTouchMultiplier(1.12f);
        result->setTouchPriority(-510);
        parent->addChild(result);
        return result;
    }

    inline geode::Button* menuButton(
        CCNode* parent,
        std::string const& text,
        CCSize size,
        CCPoint center,
        CCObject* target,
        SEL_MenuHandler selector,
        int tag = 0,
        bool primary = false
    ) {
        auto result = button(
            parent, text, size, center,
            [target, selector](geode::Button* sender) {
                if (target && selector) {
                    (target->*selector)(static_cast<CCObject*>(sender));
                }
            },
            primary
        );
        if (result) result->setTag(tag);
        return result;
    }

    class Window : public CCLayer {
    protected:
        CCNode* m_surface = nullptr;
        CCNode* m_mainLayer = nullptr;
        CCLayerColor* m_dimmer = nullptr;
        CCLabelTTF* m_headerTitle = nullptr;
        float m_windowWidth = 0.f;
        float m_windowHeight = 0.f;
        float m_fit = 1.f;

        void finishClose() {
            removeFromParentAndCleanup(true);
        }

    public:
        bool init(float width, float height) {
            if (!CCLayer::init()) return false;
            const auto screen = CCDirector::sharedDirector()->getWinSize();
            // Mantem o tamanho do layout e reduz a janela inteira para caber na tela.
            m_windowWidth = std::max(1.f, width);
            m_windowHeight = std::max(1.f, height);
            m_fit = std::min({1.f, (screen.width - 20.f) / m_windowWidth, (screen.height - 20.f) / m_windowHeight});

            // This overlay is screen-sized and all child positions are screen-local.
            // CCLayer's default transform must not shift the popup by half the viewport.
            setContentSize(screen);
            setAnchorPoint({0.f, 0.f});
            setPosition({0.f, 0.f});

            auto dimmer = CCLayerColor::create(
                colors::backdrop, screen.width, screen.height
            );
            if (!dimmer) return false;
            dimmer->ignoreAnchorPointForPosition(false);
            dimmer->setAnchorPoint({0.f, 0.f});
            dimmer->setPosition({0.f, 0.f});
            m_dimmer = dimmer;
            addChild(dimmer, 0);

            auto surface = CCLayerColor::create(
                ccc4(0, 0, 0, 0), m_windowWidth, m_windowHeight
            );
            if (!surface) return false;
            surface->ignoreAnchorPointForPosition(false);
            surface->setAnchorPoint({.5f, .5f});
            surface->setPosition({screen.width * .5f, screen.height * .5f});
            addChild(surface, 2);
            m_surface = surface;

            rounded(surface, {m_windowWidth, m_windowHeight}, theme().tint, glassEnabled() ? 165 : 242);
            auto divider = CCLayerColor::create(ccc4(255, 255, 255, 30), m_windowWidth - 24.f, 1.f);
            if (divider) {
                divider->setPosition({12.f, m_windowHeight - 54.f});
                surface->addChild(divider, 2);
            }

            m_mainLayer = CCNode::create();
            if (!m_mainLayer) return false;
            m_mainLayer->setContentSize({m_windowWidth, m_windowHeight});
            m_mainLayer->setAnchorPoint({.5f, .5f});
            m_mainLayer->setPosition({m_windowWidth * .5f, m_windowHeight * .5f});
            surface->addChild(m_mainLayer, 3);

            dimmer->setOpacity(0);
            dimmer->runAction(CCFadeTo::create(.18f, colors::backdrop.a));
            surface->setScale(.94f * m_fit);
            surface->runAction(CCEaseBackOut::create(CCScaleTo::create(.28f, m_fit)));

            button(surface, "×", {34.f, 34.f},
                {m_windowWidth - 28.f, m_windowHeight - 27.f},
                [this](geode::Button*) { close(); }, false, true);

            return true;
        }

        void setTitle(std::string const& title) {
            if (!m_mainLayer || title.empty()) return;
            if (m_headerTitle) {
                m_headerTitle->setString(title.c_str());
                return;
            }
            m_headerTitle = CCLabelTTF::create(title.c_str(), "Arial", 17.f);
            if (!m_headerTitle) return;
            m_headerTitle->setAnchorPoint({0.f, .5f});
            m_headerTitle->setPosition({22.f, m_windowHeight - 27.f});
            m_headerTitle->setColor(ccc3(246, 248, 255));
            m_mainLayer->addChild(m_headerTitle, 10);
        }

        void setTitle(char const* title, char const* = nullptr, float = 1.f, float = 0.f) {
            setTitle(std::string(title ? title : ""));
        }

        void setKeypadEnabled(bool) {}

        virtual void close() {
            if (!getParent()) return;
            if (m_dimmer) m_dimmer->runAction(CCFadeOut::create(.12f));
            if (m_surface) {
                m_surface->runAction(CCSequence::create(
                    CCSpawn::create(
                        CCEaseSineIn::create(CCScaleTo::create(.12f, .96f * m_fit)),
                        nullptr
                    ),
                    CCCallFunc::create(this, callfunc_selector(Window::finishClose)),
                    nullptr
                ));
            } else {
                finishClose();
            }
        }

        void show() {
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            if (!scene || getParent()) return;
            if (glassEnabled()) {
                if (auto blur = blurredScene(scene)) {
                    const auto screen = CCDirector::sharedDirector()->getWinSize();
                    const float width = m_windowWidth * m_fit - 8.f;
                    const float height = m_windowHeight * m_fit - 8.f;
                    auto stencil = CCLayerColor::create(ccc4(255, 255, 255, 255), width, height);
                    stencil->setPosition({(screen.width - width) * .5f, (screen.height - height) * .5f});
                    auto clip = CCClippingNode::create(stencil);
                    clip->addChild(blur);
                    addChild(clip, 1);
                }
            }
            scene->addChild(this, 10000);
        }
    };
}
