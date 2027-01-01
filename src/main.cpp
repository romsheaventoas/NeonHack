#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
using namespace geode::prelude;

static bool noclip = false, hitboxes = false, mini = false;
static float speed = 1.f;

class $modify(NeonPlay, PlayLayer) {
    struct Fields {
        CCMenu* panel = nullptr;
        CCMenuItemSpriteExtra* ghost = nullptr;
        bool cheated = false;
    };

    // con trucos usados, el intento cuenta como prueba (no guarda progreso)
    void mark() { m_fields->cheated = true; m_isTestMode = true; }

    CCMenuItemSpriteExtra* button(CCMenu* menu, char const* text, CCPoint pos,
                                  std::function<void()> action) {
        auto spr = ButtonSprite::create(text);
        spr->setScale(.5f);
        spr->runAction(CCRepeatForever::create(CCSequence::create(
            CCTintTo::create(.6f, 255, 60, 200), CCTintTo::create(.6f, 60, 255, 220),
            CCTintTo::create(.6f, 200, 255, 60), nullptr)));
        auto item = CCMenuItemExt::createSpriteExtra(spr, [action](auto) { action(); });
        item->setPosition(pos);
        menu->addChild(item);
        return item;
    }

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        noclip = hitboxes = mini = false;
        speed = 1.f;
        auto win = CCDirector::get()->getWinSize();

        auto root = CCMenu::create();
        root->setPosition({0, 0});
        root->setTouchPriority(-500);
        m_uiLayer->addChild(root, 100);

        auto panel = CCMenu::create();
        panel->setPosition({0, 0});
        panel->setTouchPriority(-501);
        panel->setVisible(false);
        panel->setEnabled(false);
        m_uiLayer->addChild(panel, 100);
        m_fields->panel = panel;

        auto icon = CCSprite::create("boton.png"_spr);
        icon->setScale(40.f / icon->getContentWidth());
        auto open = CCMenuItemExt::createSpriteExtra(icon, [this](auto) {
            auto p = m_fields->panel;
            p->setVisible(!p->isVisible());
            p->setEnabled(p->isVisible());
        });
        open->setPosition({35, win.height - 35});
        root->addChild(open);
        // mantener presionado = atravesar
        m_fields->ghost = button(root, "GHOST", {win.width - 45, win.height / 2}, [] {});

        float y = win.height - 70;
        auto add = [&](char const* t, std::function<void()> f) {
            button(panel, t, {60, y}, std::move(f));
            y -= 28;
        };
        add("Noclip", [this] {
            noclip = !noclip; if (noclip) mark();
            Notification::create(noclip ? "Noclip ON" : "Noclip OFF")->show();
        });
        add("Velocidad", [this] {
            speed = speed == 1.f ? .5f : speed == .5f ? .25f : speed == .25f ? 1.5f : 1.f;
            if (speed != 1.f) mark();
            Notification::create(fmt::format("Velocidad x{}", speed))->show();
        });
        add("Hitboxes", [this] { hitboxes = !hitboxes; if (hitboxes) mark(); });
        add("Mini", [this] { mini = !mini; mark(); m_player1->togglePlayerScale(mini, true); });
        add("Gravedad", [this] { mark(); m_player1->flipGravity(!m_player1->m_isUpsideDown, true); });
        add("Troll", [this] { troll(); });
        return true;
    }

    void troll() {
        auto win = CCDirector::get()->getWinSize();
        auto color = CCLayerColor::create({
            GLubyte(rand() % 256), GLubyte(rand() % 256), GLubyte(rand() % 256), 110},
            win.width, win.height);
        m_uiLayer->addChild(color, 50);
        color->runAction(CCSequence::create(
            CCFadeOut::create(1.f), CCRemoveSelf::create(), nullptr));
        auto text = CCLabelBMFont::create("XD", "bigFont.fnt");
        text->setPosition(win / 2);
        m_uiLayer->addChild(text, 51);
        text->runAction(CCSequence::create(
            CCRotateBy::create(1.f, 720), CCRemoveSelf::create(), nullptr));
        FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        bool ghost = m_fields->ghost && m_fields->ghost->isSelected();
        if (ghost) mark();
        if (object != m_anticheatSpike && (noclip || ghost)) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        if (m_fields->cheated) m_isTestMode = true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_debugDrawNode) return;
        if (hitboxes) {
            bool old = m_isDebugDrawEnabled;
            m_isDebugDrawEnabled = true;
            updateDebugDraw();
            m_isDebugDrawEnabled = old;
        }
        m_debugDrawNode->setVisible(hitboxes || m_isDebugDrawEnabled);
    }
};

class $modify(CCScheduler) {
    void update(float dt) {
        CCScheduler::update(PlayLayer::get() ? dt * speed : dt);
    }
};
