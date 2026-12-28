#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <random>

using namespace geode::prelude;

class $modify(AutoBuildUI, EditorUI) {
    struct Fields {
        CCMenu* picker = nullptr;
    };

    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        auto sprite = ButtonSprite::create("Auto");
        sprite->setScale(0.6f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AutoBuildUI::onOpenPicker)
        );
        button->setID("auto-build-button"_spr);

        // Own menu near the top centre, so it works on any screen size
        auto menu = CCMenu::create();
        menu->setID("auto-build-menu"_spr);
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({size.width / 2, size.height - 55.f});
        menu->addChild(button);
        this->addChild(menu, 10);

        // difficulty choices, hidden until Auto is tapped
        auto picker = CCMenu::create();
        picker->setID("difficulty-menu"_spr);
        picker->setPosition({size.width / 2, size.height - 95.f});
        char const* names[] = {"Easy", "Normal", "Hard"};
        for (int i = 0; i < 3; i++) {
            auto label = ButtonSprite::create(names[i]);
            label->setScale(0.6f);
            auto choice = CCMenuItemSpriteExtra::create(
                label, this, menu_selector(AutoBuildUI::onAutoBuild)
            );
            choice->setTag(i);
            choice->setPosition({(i - 1) * 75.f, 0.f});
            picker->addChild(choice);
        }
        picker->setVisible(false);
        this->addChild(picker, 10);
        m_fields->picker = picker;
        return true;
    }

    // col and row are grid squares; row 0 sits on the ground
    void place(int id, int col, int row) {
        m_editorLayer->createObject(
            id, {col * 30.f + 15.f, row * 30.f + 105.f}, false
        );
    }

    void onOpenPicker(CCObject*) {
        m_fields->picker->setVisible(!m_fields->picker->isVisible());
    }

    void onAutoBuild(CCObject* sender) {
        m_fields->picker->setVisible(false);
        // 0 = easy, 1 = normal, 2 = hard
        int level = static_cast<CCNode*>(sender)->getTag();

        if (m_editorLayer->m_objects->count() > 0) {
            FLAlertLayer::create(
                "Auto Builder", "Open an <cy>empty level</c> first.", "OK"
            )->show();
            return;
        }

        constexpr int BLOCK = 1;
        constexpr int SPIKE = 8;
        // game mode portals
        constexpr int CUBE = 12, SHIP = 13, BALL = 47, WAVE = 660, SPIDER = 1331;

        std::mt19937 rng(std::random_device{}());
        auto roll = [&](int lo, int hi) {
            return std::uniform_int_distribution<int>(lo, hi)(rng);
        };

        // obstacles per section (there are five sections)
        int count = std::max(3, static_cast<int>(
            Mod::get()->getSettingValue<int64_t>("obstacles")
        ) / 5);
        int x = 12;

        auto cube = [&] {
            for (int i = 0; i < count; i++) {
                switch (roll(0, 2)) {
                    case 0: {
                        int n = level == 0 ? 1 : roll(level, level + 1);
                        for (int s = 0; s < n; s++) place(SPIKE, x++, 0);
                    } break;
                    case 1: place(BLOCK, x++, 0); break;
                    case 2: {
                        int len = roll(3, 6);
                        for (int s = 0; s < len; s++) place(BLOCK, x++, 0);
                    } break;
                }
                x += roll(8 - level * 2, 11 - level * 2);
            }
        };

        // ship and wave: pillars from the floor and the roof in turn
        auto flying = [&](int maxHeight) {
            for (int i = 0; i < count; i++) {
                int h = roll(2, maxHeight);
                for (int row = 0; row < h; row++) {
                    place(BLOCK, x, i % 2 == 0 ? row : 9 - row);
                }
                x += 12 - level * 2;
            }
        };

        // ball and spider: swap between floor and roof
        auto flipping = [&](int roofRow, int gap) {
            for (int i = 0; i < count; i++) {
                int len = roll(2, 3);
                for (int s = 0; s < len; s++) {
                    if (i % 2 == 0) place(SPIKE, x++, 0);
                    else place(BLOCK, x++, roofRow);
                }
                x += gap;
            }
        };

        // portal near the ground, with a wall above to guide you into it
        auto portal = [&](int id, int height) {
            x += 4;
            for (int row = 3; row < height; row++) place(BLOCK, x, row);
            place(id, x, 1);
            x += 10;
        };

        cube();
        portal(SHIP, 0);
        flying(3 + level);
        portal(BALL, 10);
        flipping(7, 18 - level * 4);
        portal(WAVE, 8);
        flying(2 + level);
        portal(SPIDER, 10);
        flipping(8, 14 - level * 3);
        portal(CUBE, 9);
    }
};
