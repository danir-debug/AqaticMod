#include <Geode/Geode.hpp>
#include <Geode/modify/AppDelegate.hpp>
#include <Geode/modify/MenuLayer.hpp>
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

class QuickMenuPopup : public CCLayerColor {
private:
    CCMenuItemToggler* m_noclipToggle = nullptr;
    CCMenuItemToggler* m_hitboxToggle = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    bool m_registered = false;

    bool init() override {
        auto winSize = CCDirector::get()->getWinSize();
        if (!CCLayerColor::initWithColor({0, 0, 0, 145}, winSize.width, winSize.height)) {
            return false;
        }

        this->setZOrder(20000);

        CCSize panelSize = {284.f, 216.f};
        auto panel = CCLayerColor::create({16, 26, 54, 245}, panelSize.width, panelSize.height);
        if (!panel) {
            return false;
        }
        panel->ignoreAnchorPointForPosition(false);
        panel->setAnchorPoint({0.5f, 0.5f});
        panel->setPosition({winSize.width * 0.5f, winSize.height * 0.5f});
        this->addChild(panel);

        auto mod = Mod::get();

        auto title = CCLabelBMFont::create("Aqatic // LANGIT", "bigFont.fnt");
        if (title) {
            title->setScale(0.55f);
            title->setColor({115, 220, 255});
            title->setPosition({panelSize.width * 0.5f, panelSize.height - 24.f});
            panel->addChild(title);
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->ignoreAnchorPointForPosition(false);
        menu->setContentSize(panelSize);
        panel->addChild(menu);

        float leftX = 20.f;
        float rightX = panelSize.width - 34.f;

        // 1. Noclip
        auto noclipLabel = CCLabelBMFont::create("Noclip", "bigFont.fnt");
        if (noclipLabel) {
            noclipLabel->setScale(0.52f);
            noclipLabel->setAnchorPoint({0.f, 0.5f});
            noclipLabel->setPosition({leftX, 152.f});
            panel->addChild(noclipLabel);
        }

        m_noclipToggle = CCMenuItemExt::createTogglerWithStandardSprites(0.78f, [](CCMenuItemToggler* sender) {
            bool nextState = !sender->isToggled();
            Mod::get()->setSettingValue<bool>("noclip", nextState);
        });
        if (m_noclipToggle) {
            m_noclipToggle->toggle(mod->getSettingValue<bool>("noclip"));
            m_noclipToggle->setPosition({rightX, 152.f});
            menu->addChild(m_noclipToggle);
        }

        // 2. Show Hitbox on Death
        auto hitboxLabel = CCLabelBMFont::create("Hitbox on Death", "bigFont.fnt");
        if (hitboxLabel) {
            hitboxLabel->setScale(0.52f);
            hitboxLabel->setAnchorPoint({0.f, 0.5f});
            hitboxLabel->setPosition({leftX, 114.f});
            panel->addChild(hitboxLabel);
        }

        m_hitboxToggle = CCMenuItemExt::createTogglerWithStandardSprites(0.78f, [](CCMenuItemToggler* sender) {
            bool nextState = !sender->isToggled();
            Mod::get()->setSettingValue<bool>("show-hitbox-on-death", nextState);
        });
        if (m_hitboxToggle) {
            m_hitboxToggle->toggle(mod->getSettingValue<bool>("show-hitbox-on-death"));
            m_hitboxToggle->setPosition({rightX, 114.f});
            menu->addChild(m_hitboxToggle);
        }

        // 3. Speedhack
        float currentSpeed = mod->getSettingValue<float>("speedhack");
        m_speedLabel = CCLabelBMFont::create(fmt::format("Speed: {:.2f}x", currentSpeed).c_str(), "bigFont.fnt");
        if (m_speedLabel) {
            m_speedLabel->setScale(0.5f);
            m_speedLabel->setAnchorPoint({0.f, 0.5f});
            m_speedLabel->setPosition({leftX, 76.f});
            panel->addChild(m_speedLabel);
        }

        auto minusBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("-", 22, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.65f),
            [this](CCMenuItemSpriteExtra*) {
                this->setSpeed(Mod::get()->getSettingValue<float>("speedhack") - 0.1f);
            }
        );
        if (minusBtn) {
            minusBtn->setPosition({panelSize.width - 102.f, 76.f});
            menu->addChild(minusBtn);
        }

        auto resetBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("1.0x", 38, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.6f),
            [this](CCMenuItemSpriteExtra*) {
                this->setSpeed(1.0f);
            }
        );
        if (resetBtn) {
            resetBtn->setPosition({panelSize.width - 68.f, 76.f});
            menu->addChild(resetBtn);
        }

        auto plusBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("+", 22, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.65f),
            [this](CCMenuItemSpriteExtra*) {
                this->setSpeed(Mod::get()->getSettingValue<float>("speedhack") + 0.1f);
            }
        );
        if (plusBtn) {
            plusBtn->setPosition({panelSize.width - 34.f, 76.f});
            menu->addChild(plusBtn);
        }

        auto settingsBtn = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("All Settings", 112, true, "goldFont.fnt", "GJ_button_01.png", 26.f, 0.65f),
            [this](CCMenuItemSpriteExtra*) {
                this->closePopup();
                openSettingsPopup(Mod::get());
            }
        );
        if (settingsBtn) {
            settingsBtn->setPosition({panelSize.width * 0.5f, 30.f});
            menu->addChild(settingsBtn);
        }

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        if (closeSpr) {
            closeSpr->setScale(0.65f);
            auto closeBtn = CCMenuItemExt::createSpriteExtra(closeSpr, [this](CCMenuItemSpriteExtra*) {
                this->closePopup();
            });
            closeBtn->setPosition({panelSize.width - 12.f, panelSize.height - 12.f});
            menu->addChild(closeBtn);
        }

        return true;
    }

    void closePopup() {
        this->removeFromParentAndCleanup(true);
    }

    void onEnter() override {
        CCLayerColor::onEnter();
        if (!m_registered) {
            CCTouchDispatcher::get()->addTargetedDelegate(this, -1000, true);
            m_registered = true;
        }
    }

    void onExit() override {
        if (m_registered) {
            CCTouchDispatcher::get()->removeDelegate(this);
            m_registered = false;
        }
        CCLayerColor::onExit();
    }

    bool ccTouchBegan(CCTouch*, CCEvent*) override {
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

    void show() {
        if (auto scene = CCDirector::get()->getRunningScene()) {
            scene->addChild(this, 20000);
        }
    }
};

class FloatingButton : public CCLayer {
private:
    CCLayerColor* m_badge = nullptr;
    CCPoint m_touchStartPos = {0.f, 0.f};
    CCPoint m_nodeStartPos = {0.f, 0.f};
    bool m_dragging = false;
    bool m_registered = false;
    static Ref<FloatingButton> s_instance;

    bool init() override {
        if (!CCLayer::init()) {
            return false;
        }

        auto winSize = CCDirector::get()->getWinSize();
        this->setContentSize(winSize);
        this->setAnchorPoint({0.f, 0.f});
        this->setPosition({0.f, 0.f});
        this->setZOrder(10000);

        CCSize badgeSize = {92.f, 30.f};
        auto badge = CCLayerColor::create({18, 36, 72, 225}, badgeSize.width, badgeSize.height);
        if (badge) {
            badge->ignoreAnchorPointForPosition(false);
            badge->setAnchorPoint({0.5f, 0.5f});
            badge->setPosition({72.f, winSize.height - 54.f});

            auto label = CCLabelBMFont::create("Aqatic", "bigFont.fnt");
            if (label) {
                label->setScale(0.46f);
                label->setColor({115, 220, 255});
                label->setPosition({badgeSize.width * 0.5f, badgeSize.height * 0.5f});
                badge->addChild(label);
            }

            this->addChild(badge);
            m_badge = badge;
        }

        this->scheduleUpdate();
        return true;
    }

    void onEnter() override {
        CCLayer::onEnter();
        if (!m_registered && Mod::get()->getSettingValue<bool>("show-floating-btn")) {
            CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
            m_registered = true;
        }
    }

    void onExit() override {
        if (m_registered) {
            CCTouchDispatcher::get()->removeDelegate(this);
            m_registered = false;
        }
        CCLayer::onExit();
    }

    void update(float) override {
        bool visible = Mod::get()->getSettingValue<bool>("show-floating-btn");
        if (m_badge) {
            m_badge->setVisible(visible);
        }
        if (visible && !m_registered && this->getParent()) {
            CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
            m_registered = true;
        } else if (!visible && m_registered) {
            CCTouchDispatcher::get()->removeDelegate(this);
            m_registered = false;
        }
        this->setZOrder(10000);
    }

    bool isTouchOnBadge(CCTouch* touch) const {
        if (!m_badge || !m_badge->isVisible() || !m_badge->getParent()) {
            return false;
        }
        auto localPos = m_badge->getParent()->convertToNodeSpace(touch->getLocation());
        auto rect = m_badge->boundingBox();
        rect.origin.x -= 10.f;
        rect.origin.y -= 10.f;
        rect.size.width += 20.f;
        rect.size.height += 20.f;
        return rect.containsPoint(localPos);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!isTouchOnBadge(touch)) {
            return false;
        }
        m_touchStartPos = touch->getLocation();
        m_nodeStartPos = m_badge->getPosition();
        m_dragging = false;
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_badge) {
            return;
        }
        auto delta = touch->getLocation() - m_touchStartPos;
        if (delta.getLength() > 8.f) {
            m_dragging = true;
        }
        if (m_dragging) {
            auto winSize = CCDirector::get()->getWinSize();
            auto halfW = m_badge->getContentSize().width * 0.5f + 6.f;
            auto halfH = m_badge->getContentSize().height * 0.5f + 6.f;
            auto nextPos = m_nodeStartPos + delta;
            nextPos.x = std::clamp(nextPos.x, halfW, winSize.width - halfW);
            nextPos.y = std::clamp(nextPos.y, halfH, winSize.height - halfH);
            m_badge->setPosition(nextPos);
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
    static void attachToScene(CCScene* targetScene = nullptr) {
        auto scene = targetScene ? targetScene : CCDirector::get()->getRunningScene();
        if (!scene) {
            return;
        }

        if (!s_instance) {
            auto btn = new FloatingButton();
            if (btn && btn->init()) {
                s_instance = btn;
                btn->autorelease();
            } else {
                CC_SAFE_DELETE(btn);
                return;
            }
        }

        if (s_instance->getParent() != scene) {
            if (s_instance->getParent()) {
                s_instance->removeFromParentAndCleanup(false);
            }
            scene->addChild(s_instance, 10000);
        }
    }
};

inline Ref<FloatingButton> FloatingButton::s_instance = nullptr;

class SceneWatcher : public CCObject {
public:
    void ensureButton(float) {
        aqatic::FloatingButton::attachToScene();
    }
};

inline SceneWatcher& getSceneWatcher() {
    static SceneWatcher watcher;
    return watcher;
}

} // namespace aqatic

class $modify(AqaticAppDelegate, AppDelegate) {
    void willSwitchToScene(CCScene* scene) {
        AppDelegate::willSwitchToScene(scene);
        aqatic::applySpeedhack();
        if (scene) {
            aqatic::FloatingButton::attachToScene(scene);
        }
        if (auto scheduler = CCDirector::get()->getScheduler()) {
            scheduler->scheduleSelector(
                schedule_selector(aqatic::SceneWatcher::ensureButton),
                &aqatic::getSceneWatcher(),
                0.f,
                0,
                0.f,
                false
            );
        }
    }

    void applicationWillEnterForeground() {
        AppDelegate::applicationWillEnterForeground();
        aqatic::applySpeedhack();
        aqatic::FloatingButton::attachToScene();
    }
};

class $modify(AqaticMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }
        aqatic::FloatingButton::attachToScene();
        return true;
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
