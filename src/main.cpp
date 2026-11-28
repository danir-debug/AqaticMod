#include <Geode/Geode.hpp>
#include <Geode/modify/AppDelegate.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <cmath>

using namespace geode::prelude;

namespace aqatic {

inline void applySpeedhack() {
    auto mod = Mod::get();
    float speed = std::clamp(mod->getSettingValue<float>("speedhack"), 0.1f, 5.0f);
    if (auto scheduler = CCDirector::get()->getScheduler()) {
        scheduler->setTimeScale(speed);
    }
}

class QuickMenuPopup : public FLAlertLayer {
private:
    CCMenuItemToggler* m_noclipToggle = nullptr;
    CCMenuItemToggler* m_hitboxToggle = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() override {
        CCSize winSize = CCDirector::get()->getWinSize();
        CCSize boxSize = {270.f, 215.f};

        if (!FLAlertLayer::init(nullptr, "Aqatic // LANGIT", "", "OK", nullptr, boxSize.width, false, boxSize.height, 0.f)) {
            return false;
        }

        // Убираем стандартную кнопку OK снизу, чтобы поставить свои элементы
        if (m_buttonMenu) {
            m_buttonMenu->removeAllChildren();
        }

        CCNode* container = m_mainLayer ? static_cast<CCNode*>(m_mainLayer) : static_cast<CCNode*>(this);
        CCPoint center = {winSize.width * 0.5f, winSize.height * 0.5f};
        float leftX = center.x - boxSize.width * 0.5f + 22.f;
        float rightX = center.x + boxSize.width * 0.5f - 34.f;
        float topY = center.y + boxSize.height * 0.5f;

        auto menu = CCMenu::create();
        menu->setPosition(0.f, 0.f);
        container->addChild(menu);

        auto mod = Mod::get();

        // 1. Noclip toggle
        auto noclipLabel = CCLabelBMFont::create("Noclip", "bigFont.fnt");
        noclipLabel->setScale(0.55f);
        noclipLabel->setAnchorPoint({0.f, 0.5f});
        noclipLabel->setPosition({leftX, topY - 62.f});
        container->addChild(noclipLabel);

        m_noclipToggle = CCMenuItemExt::createTogglerWithStandardSprites(0.8f, [](CCMenuItemToggler* sender) {
            bool nextState = !sender->isToggled();
            Mod::get()->setSettingValue<bool>("noclip", nextState);
        });
        m_noclipToggle->toggle(mod->getSettingValue<bool>("noclip"));
        m_noclipToggle->setPosition({rightX, topY - 62.f});
        menu->addChild(m_noclipToggle);

        // 2. Show Hitbox on Death toggle
        auto hitboxLabel = CCLabelBMFont::create("Hitbox on Death", "bigFont.fnt");
        hitboxLabel->setScale(0.55f);
        hitboxLabel->setAnchorPoint({0.f, 0.5f});
        hitboxLabel->setPosition({leftX, topY - 102.f});
        container->addChild(hitboxLabel);

        m_hitboxToggle = CCMenuItemExt::createTogglerWithStandardSprites(0.8f, [](CCMenuItemToggler* sender) {
            bool nextState = !sender->isToggled();
            Mod::get()->setSettingValue<bool>("show-hitbox-on-death", nextState);
        });
        m_hitboxToggle->toggle(mod->getSettingValue<bool>("show-hitbox-on-death"));
        m_hitboxToggle->setPosition({rightX, topY - 102.f});
        menu->addChild(m_hitboxToggle);

        // 3. Speedhack controls
        float currentSpeed = mod->getSettingValue<float>("speedhack");
        m_speedLabel = CCLabelBMFont::create(fmt::format("Speed: {:.2f}x", currentSpeed).c_str(), "bigFont.fnt");
        m_speedLabel->setScale(0.55f);
        m_speedLabel->setAnchorPoint({0.f, 0.5f});
        m_speedLabel->setPosition({leftX, topY - 144.f});
        container->addChild(m_speedLabel);

        auto minusBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("-", 24, true, "bigFont.fnt", "GJ_button_04.png", 26.f, 0.7f),
            [this](CCMenuItemSpriteExtra*) {
                this->setSpeed(Mod::get()->getSettingValue<float>("speedhack") - 0.1f);
            }
        );
        minusBtn->setPosition({rightX - 70.f, topY - 144.f});
        menu->addChild(minusBtn);

        auto resetBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("1.0x", 42, true, "bigFont.fnt", "GJ_button_01.png", 26.f, 0.65f),
            [this](CCMenuItemSpriteExtra*) {
                this->setSpeed(1.0f);
            }
        );
        resetBtn->setPosition({rightX - 35.f, topY - 144.f});
        menu->addChild(resetBtn);

        auto plusBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("+", 24, true, "bigFont.fnt", "GJ_button_04.png", 26.f, 0.7f),
            [this](CCMenuItemSpriteExtra*) {
                this->setSpeed(Mod::get()->getSettingValue<float>("speedhack") + 0.1f);
            }
        );
        plusBtn->setPosition({rightX, topY - 144.f});
        menu->addChild(plusBtn);

        // Кнопка полных настроек Geode
        auto settingsBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("All Settings", 110, true, "goldFont.fnt", "GJ_button_01.png", 28.f, 0.7f),
            [this](CCMenuItemSpriteExtra*) {
                this->keyBackClicked();
                openSettingsPopup(Mod::get());
            }
        );
        settingsBtn->setPosition({center.x, center.y - boxSize.height * 0.5f + 34.f});
        menu->addChild(settingsBtn);

        // Кнопка закрытия попапа
        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        if (closeSpr) {
            closeSpr->setScale(0.75f);
            auto closeBtn = CCMenuItemExt::createSpriteExtra(closeSpr, [this](CCMenuItemSpriteExtra*) {
                this->keyBackClicked();
            });
            closeBtn->setPosition({center.x - boxSize.width * 0.5f + 10.f, topY - 10.f});
            menu->addChild(closeBtn);
        }

        return true;
    }

    void setSpeed(float value) {
        float clamped = std::clamp(std::round(value * 100.f) / 100.f, 0.1f, 5.0f);
        Mod::get()->setSettingValue<float>("speedhack", clamped);
        applySpeedhack();
        if (m_speedLabel) {
            m_speedLabel->setString(fmt::format("Speed: {:.2f}x", clamped).c_str());
        }
    }

public:
    static QuickMenuPopup* create() {
        auto ret = new QuickMenuPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class FloatingButton : public CCLayer {
private:
    CCNode* m_icon = nullptr;
    CCPoint m_touchStartPos = {0.f, 0.f};
    CCPoint m_nodeStartPos = {0.f, 0.f};
    bool m_dragging = false;
    inline static FloatingButton* s_instance = nullptr;

    bool init() override {
        if (!CCLayer::init()) {
            return false;
        }

        auto winSize = CCDirector::get()->getWinSize();
        this->setContentSize(winSize);
        this->setTouchEnabled(true);
        this->setZOrder(9999);

        auto badge = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        if (!badge) {
            badge = CCSprite::create();
        }
        badge->setScale(0.85f);

        auto label = CCLabelBMFont::create("AQ", "bigFont.fnt");
        label->setScale(0.45f);
        label->setPosition(badge->getContentSize() * 0.5f);
        badge->addChild(label);

        badge->setPosition({60.f, winSize.height * 0.65f});
        this->addChild(badge);
        m_icon = badge;

        this->scheduleUpdate();
        return true;
    }

    void update(float) override {
        bool visible = Mod::get()->getSettingValue<bool>("show-floating-btn");
        if (m_icon) {
            m_icon->setVisible(visible);
        }
        this->setTouchEnabled(visible);
    }

    void registerWithTouchDispatcher() override {
        CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
    }

    bool isTouchOnIcon(CCTouch* touch) const {
        if (!m_icon || !m_icon->isVisible()) {
            return false;
        }
        auto localPos = m_icon->getParent()->convertToNodeSpace(touch->getLocation());
        auto rect = m_icon->boundingBox();
        rect.origin.x -= 8.f;
        rect.origin.y -= 8.f;
        rect.size.width += 16.f;
        rect.size.height += 16.f;
        return rect.containsPoint(localPos);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!isTouchOnIcon(touch)) {
            return false;
        }
        m_touchStartPos = touch->getLocation();
        m_nodeStartPos = m_icon->getPosition();
        m_dragging = false;
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto delta = touch->getLocation() - m_touchStartPos;
        if (delta.getLength() > 8.f) {
            m_dragging = true;
        }
        if (m_dragging) {
            auto winSize = CCDirector::get()->getWinSize();
            auto nextPos = m_nodeStartPos + delta;
            nextPos.x = std::clamp(nextPos.x, 24.f, winSize.width - 24.f);
            nextPos.y = std::clamp(nextPos.y, 24.f, winSize.height - 24.f);
            m_icon->setPosition(nextPos);
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (!m_dragging) {
            if (auto popup = QuickMenuPopup::create()) {
                popup->show();
            }
        }
        m_dragging = false;
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        ccTouchEnded(touch, event);
    }

public:
    static void attachToScene() {
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene) {
            return;
        }
        if (s_instance && s_instance->getParent() == scene) {
            return;
        }
        auto btn = new FloatingButton();
        if (btn && btn->init()) {
            btn->autorelease();
            scene->addChild(btn);
            s_instance = btn;
        } else {
            CC_SAFE_DELETE(btn);
        }
    }
};

} // namespace aqatic

class $modify(AqaticAppDelegate, AppDelegate) {
    void willSwitchToScene(CCScene* scene) {
        AppDelegate::willSwitchToScene(scene);
        aqatic::applySpeedhack();
    }

    void applicationWillEnterForeground() {
        AppDelegate::applicationWillEnterForeground();
        aqatic::applySpeedhack();
    }
};

class $modify(AqaticPlayLayer, PlayLayer) {
    struct Fields {
        bool m_hitboxEnabledByDeath = false;
        bool m_prevDebugDrawState = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }
        aqatic::applySpeedhack();
        aqatic::FloatingButton::attachToScene();
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        aqatic::applySpeedhack();
        aqatic::FloatingButton::attachToScene();

        if (m_fields->m_hitboxEnabledByDeath) {
            m_fields->m_hitboxEnabledByDeath = false;
            this->m_isDebugDrawEnabled = m_fields->m_prevDebugDrawState;
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Mod::get()->getSettingValue<bool>("noclip")) {
            return;
        }

        if (Mod::get()->getSettingValue<bool>("show-hitbox-on-death") && !m_fields->m_hitboxEnabledByDeath) {
            m_fields->m_hitboxEnabledByDeath = true;
            m_fields->m_prevDebugDrawState = this->m_isDebugDrawEnabled;
            this->m_isDebugDrawEnabled = true;
        }

        PlayLayer::destroyPlayer(player, object);
    }
};
