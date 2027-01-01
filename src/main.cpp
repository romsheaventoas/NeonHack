#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
using namespace geode::prelude;

static bool noclip = false, hitboxes = false, mini = false;
static float speed = 1.f;

class $modify(NeonPlay, PlayLayer) {
    struct Fields {
        CCNode* panel = nullptr;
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

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        noclip = hitboxes = mini = false;
        speed = 1.f;
        auto win = CCDirector::get()->getWinSize();

        auto root = CCMenu::create();
        root->setPosition({0, 0});
        root->setTouchPriority(-500);
        m_uiLayer->addChild(root, 100);

        auto panel = CCNode::create();
        panel->setVisible(false);
        m_uiLayer->addChild(panel, 100);
        m_fields->panel = panel;

        auto icon = CCSprite::create("boton.png"_spr);
        icon->setScale(40.f / icon->getContentWidth());
        auto open = CCMenuItemExt::createSpriteExtra(icon, [this](auto) {
            auto p = m_fields->panel;
            p->setVisible(!p->isVisible());
        });
        open->setPosition({35, win.height - 35});
        root->addChild(open);
        // mantener presionado = atravesar
        m_fields->ghost = button(root, "GHOST", {win.width - 45, win.height / 2}, [] {});

        buildWindow(panel, win);
        return true;
    }

    static CCScale9Sprite* box(CCSize size, ccColor3B color, CCPoint pos) {
        auto b = CCScale9Sprite::create("square02b_001.png");
        b->setContentSize(size);
        b->setColor(color);
        b->setPosition(pos);
        return b;
    }

    static CCLabelBMFont* label(CCNode* parent, char const* text, CCPoint pos,
                                float scale, ccColor3B color) {
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setAnchorPoint({0, .5f});
        l->setPosition(pos);
        l->setScale(scale);
        l->setColor(color);
        parent->addChild(l);
        return l;
    }

    static CCMenu* menuIn(CCNode* parent) {
        auto m = CCMenu::create();
        m->setPosition({0, 0});
        m->setTouchPriority(-501);
        parent->addChild(m);
        return m;
    }

    // tarjeta con titulo y descripcion; se ilumina al activarse
    void card(CCMenu* page, CCPoint pos, char const* name, char const* desc,
              std::function<bool()> press) {
        ccColor3B off{32, 36, 44}, on{40, 150, 185};
        auto node = CCNode::create();
        node->setContentSize({125, 46});
        auto bg = box({125, 46}, off, {62.5f, 23});
        node->addChild(bg);
        label(node, name, {8, 31}, .36f, {255, 255, 255});
        label(node, desc, {8, 13}, .21f, {190, 215, 225});
        auto item = CCMenuItemExt::createSpriteExtra(node, [bg, press, off, on](auto) {
            bg->setColor(press() ? on : off);
        });
        item->setPosition(pos);
        page->addChild(item);
    }

    void buildWindow(CCNode* panel, CCSize win) {
        float x = win.width / 2 - 190, y = win.height / 2 - 115;
        ccColor3B ice{225, 247, 253};
        panel->addChild(box({380, 230}, {15, 17, 22}, win / 2));
        label(panel, "Neon Menu", {x + 14, y + 207}, .5f, ice);

        auto tabs = menuIn(panel);
        CCMenu* pages[3];
        std::array<CCScale9Sprite*, 3> marks;
        for (int i = 0; i < 3; i++) {
            pages[i] = menuIn(panel);
            pages[i]->setVisible(i == 0);
            marks[i] = box({88, 32}, i == 0 ? ccColor3B{40, 150, 185} : ccColor3B{15, 17, 22},
                           {44, 16});
        }
        char const* names[3] = {"Jugador", "Nivel", "Troll"};
        for (int i = 0; i < 3; i++) {
            auto node = CCNode::create();
            node->setContentSize({88, 32});
            node->addChild(marks[i]);
            label(node, names[i], {10, 17}, .4f, ice);
            std::array<CCMenu*, 3> p{pages[0], pages[1], pages[2]};
            auto item = CCMenuItemExt::createSpriteExtra(node, [i, p, marks](auto) {
                for (int k = 0; k < 3; k++) {
                    p[k]->setVisible(k == i);
                    marks[k]->setColor(k == i ? ccColor3B{40, 150, 185} : ccColor3B{15, 17, 22});
                }
            });
            item->setPosition({x + 52, y + 170 - i * 38.f});
            tabs->addChild(item);
        }
        button(tabs, "X", {x + 362, y + 212}, [panel] { panel->setVisible(false); });

        float left = x + 172, right = x + 305, top = y + 165;
        card(pages[0], {left, top}, "Noclip", "No mueres al chocar", [this] {
            noclip = !noclip; if (noclip) mark();
            return noclip;
        });
        card(pages[0], {right, top}, "Mini", "Jugador chiquito", [this] {
            mini = !mini; mark(); m_player1->togglePlayerScale(mini, true);
            return mini;
        });
        card(pages[0], {left, top - 54}, "Gravedad", "Voltea al jugador", [this] {
            mark(); m_player1->flipGravity(!m_player1->m_isUpsideDown, true);
            return static_cast<bool>(m_player1->m_isUpsideDown);
        });
        card(pages[1], {left, top}, "Velocidad", "x0.5, x0.25, x1.5, normal", [this] {
            speed = speed == 1.f ? .5f : speed == .5f ? .25f : speed == .25f ? 1.5f : 1.f;
            if (speed != 1.f) mark();
            Notification::create(fmt::format("Velocidad x{}", speed))->show();
            return speed != 1.f;
        });
        card(pages[1], {right, top}, "Hitboxes", "Ver zonas de choque", [this] {
            hitboxes = !hitboxes; if (hitboxes) mark();
            return hitboxes;
        });
        card(pages[2], {left, top}, "Mega Troll", "Efecto absurdo", [this] {
            troll(); return false;
        });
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
