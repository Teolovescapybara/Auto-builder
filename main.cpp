#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <random>

using namespace geode::prelude;

class $modify(AutoBuildUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        auto sprite = ButtonSprite::create("Auto");
        sprite->setScale(0.6f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AutoBuildUI::onAutoBuild)
        );
        button->setID("auto-build-button"_spr);

        // Own menu near the top centre, so it works on any screen size
        auto menu = CCMenu::create();
        menu->setID("auto-build-menu"_spr);
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({size.width / 2, size.height - 55.f});
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    // col and row are grid squares; row 0 sits on the ground
    void place(int id, int col, int row) {
        m_editorLayer->createObject(
            id, {col * 30.f + 15.f, row * 30.f + 105.f}, false
        );
    }

    void onAutoBuild(CCObject*) {
        if (m_editorLayer->m_objects->count() > 0) {
            FLAlertLayer::create(
                "Auto Builder", "Open an <cy>empty level</c> first.", "OK"
            )->show();
            return;
        }

        constexpr int BLOCK = 1;
        constexpr int SPIKE = 8;

        std::mt19937 rng(std::random_device{}());
        auto roll = [&](int lo, int hi) {
            return std::uniform_int_distribution<int>(lo, hi)(rng);
        };

        int count = static_cast<int>(
            Mod::get()->getSettingValue<int64_t>("obstacles")
        );
        int x = 12; // safe run-up at the start

        for (int i = 0; i < count; i++) {
            switch (roll(0, 3)) {
                case 0: { // one or two spikes
                    int n = roll(1, 2);
                    for (int s = 0; s < n; s++) place(SPIKE, x++, 0);
                } break;
                case 1: { // single block
                    place(BLOCK, x++, 0);
                } break;
                case 2: { // low platform
                    int len = roll(3, 6);
                    for (int s = 0; s < len; s++) place(BLOCK, x++, 0);
                } break;
                case 3: { // two-step staircase
                    for (int s = 0; s < 3; s++) place(BLOCK, x++, 0);
                    for (int s = 0; s < 3; s++) {
                        place(BLOCK, x, 0);
                        place(BLOCK, x++, 1);
                    }
                } break;
            }
            x += roll(6, 9); // room to land before the next one
        }
    }
};
