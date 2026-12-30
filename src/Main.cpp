#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

struct OverlayConfig {
    static bool getBool(const std::string& key, bool def = false) {
        return Mod::get()->getSavedValue<bool>(key, def);
    }
    static void setBool(const std::string& key, bool val) {
        Mod::get()->setSavedValue(key, val);
    }
    static float getFloat(const std::string& key, float def = 1.0f) {
        return Mod::get()->getSavedValue<float>(key, def);
    }
    static void setFloat(const std::string& key, float val) {
        Mod::get()->setSavedValue(key, val);
    }
};

// ==========================================
// 1. MOBILE OVERLAY POPUP (GEODE 1.9.1 API)
// ==========================================
class OpenOverlayPopup : public geode::Popup<> {
protected:
    int m_currentTab = 0;
    CCNode* m_contentContainer = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    Slider* m_speedSlider = nullptr;
    std::vector<CCMenuItemSpriteExtra*> m_tabButtons;

    bool setup() override {
        this->setTitle("OpenOverlay by Davlik");
        auto winSize = m_mainLayer->getContentSize();

        auto tabsMenu = CCMenu::create();
        tabsMenu->setPosition({winSize.width / 2, winSize.height - 48.f});
        m_mainLayer->addChild(tabsMenu);

        const char* tabNames[] = {"Player", "Editor", "Visual"};
        for (int i = 0; i < 3; ++i) {
            auto spr = ButtonSprite::create(tabNames[i], 85, true, "bigFont.fnt", "GJ_button_01.png", 28.f, 0.55f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(OpenOverlayPopup::onSwitchTab));
            btn->setTag(i);
            btn->setPosition({(i - 1) * 105.f, 0.f});
            tabsMenu->addChild(btn);
            m_tabButtons.push_back(btn);
        }

        m_contentContainer = CCNode::create();
        m_contentContainer->setContentSize({winSize.width - 30.f, winSize.height - 85.f});
        m_contentContainer->setPosition({15.f, 15.f});
        m_mainLayer->addChild(m_contentContainer);

        this->switchTab(0);
        return true;
    }

    void onSwitchTab(CCObject* sender) {
        this->switchTab(sender->getTag());
    }

    void switchTab(int tabIndex) {
        m_currentTab = tabIndex;
        m_contentContainer->removeAllChildren();

        for (int i = 0; i < (int)m_tabButtons.size(); ++i) {
            auto spr = static_cast<ButtonSprite*>(m_tabButtons[i]->getNormalImage());
            spr->updateBGImage(i == tabIndex ? "GJ_button_02.png" : "GJ_button_01.png");
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_contentContainer->addChild(menu);

        auto size = m_contentContainer->getContentSize();
        float startY = size.height - 25.f;
        float stepY = 38.f;

        if (tabIndex == 0) {
            addToggle(menu, "Noclip", "noclip", {20.f, startY});
            addToggle(menu, "Practice Music Hack", "practice-music", {20.f, startY - stepY});
            addToggle(menu, "Instant Auto-Retry", "auto-retry", {20.f, startY - stepY * 2});

            float speed = OverlayConfig::getFloat("speedhack", 1.0f);
            std::string speedStr = fmt::format("Speedhack: {:.2f}x", speed);
            m_speedLabel = CCLabelBMFont::create(speedStr.c_str(), "bigFont.fnt");
            m_speedLabel->setScale(0.45f);
            m_speedLabel->setAnchorPoint({0.f, 0.5f});
            m_speedLabel->setPosition({20.f, startY - stepY * 3.1f});
            m_contentContainer->addChild(m_speedLabel);

            m_speedSlider = Slider::create(this, menu_selector(OpenOverlayPopup::onSpeedSlider), 0.75f);
            m_speedSlider->setPosition({size.width / 2, startY - stepY * 4.0f});
            m_speedSlider->setValue((speed - 0.1f) / 2.9f);
            m_contentContainer->addChild(m_speedSlider);

            float presets[] = {0.5f, 1.0f, 1.5f};
            for (int i = 0; i < 3; ++i) {
                std::string pText = fmt::format("{:.1f}x", presets[i]);
                auto pSpr = ButtonSprite::create(pText.c_str(), 45, true, "goldFont.fnt", "GJ_button_04.png", 22.f, 0.5f);
                auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(OpenOverlayPopup::onSpeedPreset));
                pBtn->setTag((int)(presets[i] * 10));
                pBtn->setPosition({size.width - 135.f + i * 55.f, startY - stepY * 3.1f});
                menu->addChild(pBtn);
            }

        } else if (tabIndex == 1) {
            addToggle(menu, "3-Coin Limit Bypass", "coin-bypass", {20.f, startY});
            addToggle(menu, "Object Limit Bypass", "obj-bypass", {20.f, startY - stepY});
            addToggle(menu, "Unlimited Editor Zoom", "zoom-bypass", {20.f, startY - stepY * 2});

        } else if (tabIndex == 2) {
            addToggle(menu, "Hide Attempts", "hide-attempts", {20.f, startY});
            addToggle(menu, "No Mirror Portal", "no-mirror", {20.f, startY - stepY});
            addToggle(menu, "No Camera Shake", "no-shake", {20.f, startY - stepY * 2});
        }
    }

    void addToggle(CCMenu* menu, const char* title, const char* key, CCPoint pos) {
        auto label = CCLabelBMFont::create(title, "bigFont.fnt");
        label->setScale(0.45f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({pos.x + 38.f, pos.y});
        m_contentContainer->addChild(label);

        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(OpenOverlayPopup::onToggleOption),
            0.85f
        );
        toggle->setPosition({pos.x + 12.f, pos.y});
        toggle->toggle(OverlayConfig::getBool(key, false));
        toggle->setID(key);
        menu->addChild(toggle);
    }

    void onToggleOption(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        bool newState = !toggler->isToggled();
        OverlayConfig::setBool(toggler->getID(), newState);
    }

    void onSpeedSlider(CCObject*) {
        float val = m_speedSlider->getValue();
        float speed = 0.1f + val * 2.9f;
        OverlayConfig::setFloat("speedhack", speed);
        if (m_speedLabel) {
            m_speedLabel->setString(fmt::format("Speedhack: {:.2f}x", speed).c_str());
        }
    }

    void onSpeedPreset(CCObject* sender) {
        float speed = sender->getTag() / 10.0f;
        OverlayConfig::setFloat("speedhack", speed);
        if (m_speedSlider) m_speedSlider->setValue((speed - 0.1f) / 2.9f);
        if (m_speedLabel) m_speedLabel->setString(fmt::format("Speedhack: {:.2f}x", speed).c_str());
    }

public:
    static OpenOverlayPopup* create() {
        auto ret = new OpenOverlayPopup();
        if (ret && ret->init(380.f, 250.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ==========================================
// 2. DRAGGABLE FLOATING BUTTON (GEODE 1.9.1)
// ==========================================
class DraggableOverlayButton : public CCLayer {
protected:
    CCSprite* m_sprite = nullptr;
    CCPoint m_touchStart;
    CCPoint m_btnStartPos;
    bool m_isDragging = false;

public:
    bool init() override {
        if (!CCLayer::init()) return false;

        this->setTouchEnabled(true);
        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-500);

        m_sprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        if (!m_sprite) {
            m_sprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        }
        m_sprite->setScale(0.85f);
        m_sprite->setOpacity(215);

        float savedX = OverlayConfig::getFloat("btn-x", 40.f);
        float savedY = OverlayConfig::getFloat("btn-y", CCDirector::get()->getWinSize().height - 45.f);
        m_sprite->setPosition({savedX, savedY});
        this->addChild(m_sprite);

        return true;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto pos = touch->getLocation();
        auto box = m_sprite->boundingBox();
        box.origin.x -= 12.f;
        box.origin.y -= 12.f;
        box.size.width += 24.f;
        box.size.height += 24.f;

        if (box.containsPoint(pos)) {
            m_touchStart = pos;
            m_btnStartPos = m_sprite->getPosition();
            m_isDragging = false;
            m_sprite->setScale(0.75f);
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto pos = touch->getLocation();
        if (pos.getDistance(m_touchStart) > 8.f) {
            m_isDragging = true;
        }
        if (m_isDragging) {
            auto winSize = CCDirector::get()->getWinSize();
            float newX = std::clamp(m_btnStartPos.x + (pos.x - m_touchStart.x), 25.f, winSize.width - 25.f);
            float newY = std::clamp(m_btnStartPos.y + (pos.y - m_touchStart.y), 25.f, winSize.height - 25.f);
            m_sprite->setPosition({newX, newY});
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_sprite->setScale(0.85f);
        if (m_isDragging) {
            OverlayConfig::setFloat("btn-x", m_sprite->getPositionX());
            OverlayConfig::setFloat("btn-y", m_sprite->getPositionY());
        } else {
            OpenOverlayPopup::create()->show();
        }
    }

    static DraggableOverlayButton* create() {
        auto ret = new DraggableOverlayButton();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ==========================================
// 3. GAMEPLAY & EDITOR HOOKS
// ==========================================
class $modify(CCScheduler) {
    void update(float dt) {
        float speed = OverlayConfig::getFloat("speedhack", 1.0f);
        if (speed != 1.0f && speed > 0.05f) {
            dt *= speed;
        }
        CCScheduler::update(dt);
    }
};

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (OverlayConfig::getBool("noclip") && obj != m_anticheatSpike) {
            return;
        }
        PlayLayer::destroyPlayer(player, obj);
    }

    void togglePracticeMode(bool practice) {
        PlayLayer::togglePracticeMode(practice);
        if (practice && OverlayConfig::getBool("practice-music")) {
            GameSoundManager::sharedManager()->stopBackgroundMusic();
            this->startMusic();
        }
    }

    void updateAttempts() {
        PlayLayer::updateAttempts();
        if (m_attemptLabel && OverlayConfig::getBool("hide-attempts")) {
            m_attemptLabel->setVisible(false);
        }
    }

    void toggleFlipped(bool flipped, bool noEffects) {
        if (OverlayConfig::getBool("no-mirror")) return;
        PlayLayer::toggleFlipped(flipped, noEffects);
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (OverlayConfig::getBool("no-shake")) return;
        PlayLayer::shakeCamera(duration, strength, interval);
    }
};

class $modify(LevelEditorLayer) {
    bool init(GJGameLevel* level, bool noUI) {
        bool res = LevelEditorLayer::init(level, noUI);
        if (OverlayConfig::getBool("obj-bypass")) {
            GameManager::sharedState()->setGameVariable("0044", true);
        }
        return res;
    }

    void addSpecial(GameObject* obj) {
        if (OverlayConfig::getBool("coin-bypass") && obj && obj->m_objectID == 1329) {
            int realCoins = m_coinCount;
            m_coinCount = 0;
            LevelEditorLayer::addSpecial(obj);
            m_coinCount = realCoins + 1;
            return;
        }
        LevelEditorLayer::addSpecial(obj);
    }
};

class $modify(EditorUI) {
    void zoomIn(CCObject* sender) {
        if (OverlayConfig::getBool("zoom-bypass")) {
            m_editorLayer->m_objectLayer->setScale(m_editorLayer->m_objectLayer->getScale() * 1.25f);
            return;
        }
        EditorUI::zoomIn(sender);
    }

    void zoomOut(CCObject* sender) {
        if (OverlayConfig::getBool("zoom-bypass")) {
            m_editorLayer->m_objectLayer->setScale(m_editorLayer->m_objectLayer->getScale() * 0.8f);
            return;
        }
        EditorUI::zoomOut(sender);
    }
};

$on_mod(Loaded) {
    Loader::get()->queueInMainThread([] {
        auto overlayBtn = DraggableOverlayButton::create();
        overlayBtn->setZOrder(9999);
        overlayBtn->setID("davlik.openoverlay/mobile-btn");
        SceneManager::get()->keepAcrossScenes(overlayBtn);
    });
}
