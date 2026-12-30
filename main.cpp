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
        char const* names[] = {"Easy", "Normal", "Hard", "Very Hard"};
        for (int i = 0; i < 4; i++) {
            auto label = ButtonSprite::create(names[i]);
            label->setScale(0.5f);
            auto choice = CCMenuItemSpriteExtra::create(
                label, this, menu_selector(AutoBuildUI::onAutoBuild)
            );
            choice->setTag(i);
            choice->setPosition({(i - 1.5f) * 85.f, 0.f});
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

    // add an object with extra properties, written like level data
    // (key,value pairs; row 0 sits on the ground)
    void placeWith(int id, int col, int row, std::string const& props) {
        std::string data = fmt::format(
            "1,{},2,{},3,{},{};", id, col * 30 + 15, row * 30 + 15, props
        );
        m_editorLayer->createObjectsFromString(data, false, false);
    }

    // a pixel cat spirit that floats behind the level and follows you,
    // plus twinkling stars
    void addBuddy(int end) {
        constexpr int BUDDY = 901, STARS = 902;
        // F = fur, D = dark, P = pink
        char const* art[] = {
            ".F......F.",
            ".FF....FF.",
            ".FPF..FPF.",
            ".FFFFFFFF.",
            "FFFFFFFFFF",
            "FFDDFFDDFF",
            "FFDDFFDDFF",
            "FPPFDDFPPF",
            ".FFFFFFFF.",
            "..FFFFFF..",
            "...F..F..."
        };
        // custom colors: channel 11 fur, 12 dark, 13 pink, 14 stars
        placeWith(899, 0, 20, "23,11,7,150,8,220,9,255,10,0,35,0.55");
        placeWith(899, 0, 21, "23,12,7,40,8,20,9,90,10,0,35,0.8");
        placeWith(899, 0, 22, "23,13,7,255,8,120,9,200,10,0,35,0.7");
        placeWith(899, 0, 23, "23,14,7,255,8,245,9,180,10,0,35,0.8");

        // each pixel is a half-size square you can't touch, on a back layer
        for (int r = 0; r < 11; r++) {
            for (int c = 0; c < 10; c++) {
                char k = art[r][c];
                if (k == '.') continue;
                int channel = k == 'F' ? 11 : k == 'D' ? 12 : 13;
                gd_object(211, 300 + c * 15, 270 - r * 15, fmt::format(
                    "21,{},32,0.5,121,1,24,-3,57,{}", channel, BUDDY));
            }
        }
        // small diamonds scattered across the sky
        for (int i = 0; i < 22; i++) {
            gd_object(211, 40 + i * 47 % 620, 150 + i * 83 % 230, fmt::format(
                "21,14,6,45,32,{},121,1,24,-3,57,{}",
                i % 3 == 0 ? "0.25" : "0.15", STARS + i % 2));
        }

        // lock both to the player's x so they stay on screen
        for (int group : {BUDDY, STARS, STARS + 1}) {
            placeWith(901, 1, 24 + group % 3, fmt::format(
                "51,{},28,0,29,0,10,999,58,1", group));
        }
        // the cat drifts up, down and side to side
        int const dx[4] = {60, 45, -60, -45};
        int const dy[4] = {60, -45, 30, -45};
        for (int col = 3, i = 0; col < end; col += 8, i++) {
            placeWith(901, col, 27, fmt::format(
                "51,{},28,{},29,{},10,0.7,30,1", BUDDY, dx[i % 4], dy[i % 4]));
        }
        // the two star groups take turns fading
        for (int col = 2, i = 0; col < end; col += 4, i++) {
            placeWith(1007, col, 28, fmt::format(
                "51,{},10,0.35,35,{}", STARS, i % 2 ? "1" : "0.15"));
            placeWith(1007, col, 29, fmt::format(
                "51,{},10,0.35,35,{}", STARS + 1, i % 2 ? "0.15" : "1"));
        }
    }

    // like placeWith, but at an exact position instead of a grid square
    void gd_object(int id, int px, int py, std::string const& props) {
        std::string data = fmt::format("1,{},2,{},3,{},{};", id, px, py, props);
        m_editorLayer->createObjectsFromString(data, false, false);
    }

    // colors, pulses, shake, entry animations and moving decorations
    void addEffects(std::vector<int> const& starts, int end, int level) {
        // background and ground color for each part
        int const colors[6][3] = {
            {40, 90, 255}, {170, 50, 255}, {255, 60, 150},
            {0, 190, 190}, {255, 120, 30}, {200, 30, 60}
        };
        // entry animations: from bottom, top, scale in, left, right, fade
        int const enter[6] = {23, 24, 27, 25, 26, 22};

        for (size_t i = 0; i < starts.size(); i++) {
            int col = starts[i];
            auto c = colors[i % 6];
            // 1000 is the background channel, 1001 is the ground
            placeWith(899, col, 14, fmt::format(
                "23,1000,7,{},8,{},9,{},10,0.5", c[0], c[1], c[2]));
            placeWith(899, col, 15, fmt::format(
                "23,1001,7,{},8,{},9,{},10,0.5", c[0] / 2, c[1] / 2, c[2] / 2));
            placeWith(enter[i % 6], col, 16, "36,1");
            // screen shake when a new part starts
            placeWith(1520, col, 17, fmt::format(
                "75,{},84,0,10,0.4", level + 1));
        }

        // extra color shifts in the middle of each part
        for (size_t i = 0; i < starts.size(); i++) {
            int next = i + 1 < starts.size() ? starts[i + 1] : end;
            int col = (starts[i] + next) / 2;
            auto c = colors[(i + 1) % 6];
            placeWith(899, col, 14, fmt::format(
                "23,1000,7,{},8,{},9,{},10,2", c[0] / 2, c[1] / 2, c[2] / 2));
            // switch entry animation too
            placeWith(enter[(i + 3) % 6], col, 16, "36,1");
        }

        // white background pulses
        for (int col = 8; col < end; col += 8) {
            placeWith(1006, col, 18,
                "7,255,8,255,9,255,45,0.05,46,0,47,0.35,51,1000,52,0");
        }

        // floating blocks above the play area that bob up and down
        constexpr int GROUP = 900;
        for (int col = 6; col < end; col += 7) {
            placeWith(1, col, 11 + col % 2, fmt::format("57,{},121,1", GROUP));
        }
        bool up = true;
        for (int col = 2; col < end; col += 10) {
            placeWith(901, col, 19, fmt::format(
                "51,{},28,0,29,{},10,0.8,30,1", GROUP, up ? 30 : -30));
            up = !up;
        }
    }

    void onOpenPicker(CCObject*) {
        m_fields->picker->setVisible(!m_fields->picker->isVisible());
    }

    void onAutoBuild(CCObject* sender) {
        m_fields->picker->setVisible(false);
        // 0 = easy, 1 = normal, 2 = hard, 3 = very hard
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
        std::vector<int> starts = {1}; // where each part begins

        auto cube = [&] {
            for (int i = 0; i < count; i++) {
                switch (roll(0, 2)) {
                    case 0: {
                        int n = level == 0 ? 1
                            : level == 3 ? roll(2, 3) : roll(level, level + 1);
                        for (int s = 0; s < n; s++) place(SPIKE, x++, 0);
                    } break;
                    case 1: place(BLOCK, x++, 0); break;
                    case 2: {
                        int len = roll(3, 6);
                        for (int s = 0; s < len; s++) place(BLOCK, x++, 0);
                    } break;
                }
                x += level == 3 ? roll(4, 5) : roll(8 - level * 2, 11 - level * 2);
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

        // very hard ship and wave: floor and roof together, one small gap
        auto gates = [&](int opening, int shift, int spacing) {
            int bottom = 2; // lowest open row
            for (int i = 0; i < count + 2; i++) {
                for (int row = 0; row < 10; row++) {
                    if (row < bottom || row >= bottom + opening) {
                        place(BLOCK, x, row);
                    }
                }
                // move the gap up or down by a random amount
                int next = bottom;
                while (next == bottom || std::abs(next - bottom) > shift) {
                    next = roll(1, 9 - opening);
                }
                bottom = next;
                x += spacing;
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
            starts.push_back(x);
            x += 10;
        };

        if (level == 3) {
            place(202, 6, 1); // 2x speed portal
        }

        cube();
        portal(SHIP, 0);
        if (level == 3) gates(4, 2, 9);
        else flying(3 + level);
        portal(BALL, 10);
        flipping(7, level == 3 ? 9 : 18 - level * 4);
        portal(WAVE, 8);
        if (level == 3) gates(3, 3, 7);
        else flying(2 + level);
        portal(SPIDER, 10);
        flipping(8, level == 3 ? 5 : 14 - level * 3);
        portal(CUBE, 9);

        addEffects(starts, x, level);
        addBuddy(x);
    }
};
