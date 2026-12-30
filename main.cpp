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
        int px = col * 30 + 15, py = row * 30 + 15;
        if (id == 1) skinBlock(px, py, col);
        if (id == 8) skinSpike(px, py);
    }

    // a no-touch colored square used for all the decorations
    void deco(int px, int py, int channel, float scale, int layer, int turn = 0) {
        gd_object(211, px, py, fmt::format(
            "21,{},32,{},6,{},121,1,24,{}", channel, scale, turn, layer));
    }

    // a mossy log: wood, bark lines, grass on top and a hanging leaf
    void skinBlock(int px, int py, int col) {
        deco(px, py, 21, 1.0f, 5);
        deco(px - 7, py - 3, 22, 0.2f, 7);
        deco(px + 6, py - 9, 22, 0.15f, 7);
        for (int i = -1; i <= 1; i++) {
            deco(px + i * 10, py + 11, i == 0 ? 24 : 16, 0.33f, 7);
        }
        deco(px + (col % 2 ? 9 : -9), py + 4, 23, 0.25f, 7, 45);
    }

    // thorn bush leaves around the bottom of a spike
    void skinSpike(int px, int py) {
        deco(px - 10, py - 11, 23, 0.3f, 7, 45);
        deco(px + 10, py - 11, 16, 0.3f, 7, 45);
        deco(px, py - 13, 24, 0.2f, 7, 45);
    }

    // grass along the ground and layered trees in the distance
    void addForest(int end) {
        for (int col = 0; col < end; col++) {
            int px = col * 30;
            for (int i = 0; i < 3; i++) {
                int h = (col * 7 + i * 5) % 3;
                deco(px + i * 10 + 3, 3, 23, 0.25f, -1, 45);
                deco(px + i * 10 + 3, 8 + h * 2, i % 2 ? 24 : 16, 0.15f, -1, 45);
            }
            if (col % 11 == 4) { // a little flower
                deco(px + 15, 16, col % 2 ? 20 : 14, 0.2f, -1, 45);
            }
        }
        for (int col = 3; col < end; col += 8) {
            int px = col * 30, top = 195 + (col * 13) % 90;
            for (int y = 15; y < top; y += 27) {
                deco(px, y, 22, 0.9f, -5);
            }
            // canopy: three rounded layers of leaves
            for (int layer = 0; layer < 3; layer++) {
                for (int i = -2 + layer; i <= 2 - layer; i++) {
                    deco(px + i * 27, top + layer * 24,
                         layer == 2 ? 16 : (i % 2 ? 25 : 23), 1.0f, -5, i % 2 * 45);
                }
            }
        }
    }

    // add an object with extra properties, written like level data
    // (key,value pairs; row 0 sits on the ground)
    void placeWith(int id, int col, int row, std::string const& props) {
        std::string data = fmt::format(
            "1,{},2,{},3,{},{};", id, col * 30 + 15, row * 30 + 15, props
        );
        m_editorLayer->createObjectsFromString(data, false, false);
    }

    // draw pixel art out of small squares you can't touch, on a back layer
    // F fur, D dark, S snout, O orange, L leaf, E eyelid
    void paint(std::vector<std::string> const& art, int left, int top,
               float scale, std::string const& group) {
        float step = 30.f * scale;
        for (size_t r = 0; r < art.size(); r++) {
            for (size_t c = 0; c < art[r].size(); c++) {
                char k = art[r][c];
                if (k == '.') continue;
                int channel = k == 'D' ? 12 : k == 'S' ? 13
                    : k == 'O' ? 15 : k == 'L' ? 16 : k == 'H' ? 17
                    : k == 'W' ? 18 : k == 'E' ? 19 : k == 'P' ? 20
                    : k == 'Y' ? 14 : 11;
                // ear pixels get an extra group so they can wiggle
                std::string groups = group;
                if (k == 'R' || (group == "901" && k == 'P' && r < 5)) groups += ".905";
                gd_object(211, left + static_cast<int>(c * step),
                    top - static_cast<int>(r * step), fmt::format(
                    "21,{},32,{},121,1,24,-3,57,{}", channel, scale, groups));
            }
        }
    }

    // a big capybara that stays beside you, with friends along the way
    void addBuddy(int end) {
        // body and face, with a yuzu orange balanced on its head
        std::vector<std::string> const capy = {
            "......................OOLL....",
            ".....................OYOOOO...",
            ".................RRR.OOOOOO...",
            "................DRPRDOOOOOOD..",
            "...............DFRPRFFOOOOFFD.",
            "...............DFFFFFFFFFFFFD.",
            ".......DDDDDDDDDFFFFFFFFFFFFDD",
            "....DDDFFFFFFFFFFFFFFEDFSSSSSS",
            "..DDFFHHHHHHHHHFFFFFFDDFSSSSDD",
            ".DFFHHHHHHHHHHHHHFFFFFFFSSSSDD",
            "DFFHHHHHHHHHHHHHHHFFFFPPSSSSSS",
            "FFFFHHHHHHHHHHHHHFFFFFPPSSSSSS",
            "FFFFFFHHHHHHHHHFFFFFFFFFSDDDDD",
            "FFFFFFFFFFFFFFFFFFFFFFFFSSSSSS",
            "FFFFFFFFFFFFFFFFFFFFFFFFSSSSSS",
            "DFFFFFFFWWWWWWWWWWFFFFFDDDDDDD",
            ".DFFFWWWWWWWWWWWWWWWWFWD......",
            "..DDWWWWWWWWWWWWWWWWWWWD......",
            "...DWWWWWWWWWWWWWWWDWWWD......",
            "...DWWWDWWWDDDDDWWWDWWWD......",
            "....DDD.DDD.....DDD.DDD......."
        };
        std::vector<std::string> const mini = {
            "......OO.",
            ".....FFF.",
            "....FFDFS",
            ".FFFFFFSS",
            "FFFFFFFS.",
            "FFFFFFF..",
            ".D.D.D.D."
        };
        std::vector<std::string> const orange = {".L.", "OOO", "OOO"};

        // custom colors: fur, dark, snout, sparkles, orange, leaf
        // fur, forest decorations and capybara shading
        int const palette[][4] = {
            {11, 170, 112, 62}, {12, 55, 32, 18}, {13, 205, 162, 112},
            {14, 255, 245, 180}, {15, 255, 165, 30}, {16, 70, 190, 70},
            {17, 205, 150, 90}, {18, 125, 78, 42}, {19, 255, 255, 255},
            {20, 245, 140, 150}, {21, 130, 85, 48}, {22, 85, 52, 28},
            {23, 40, 130, 55}, {24, 110, 215, 80}, {25, 25, 85, 55}
        };
        int row = 20;
        for (auto const& c : palette) {
            placeWith(899, 0, row++, fmt::format(
                "23,{},7,{},8,{},9,{},10,0", c[0], c[1], c[2], c[3]));
        }

        // the big capybara, right next to the player
        paint(capy, 75, 172, 0.25f, "901");
        // eyelid, hidden until it blinks
        gd_object(211, 236, 116, "21,11,32,0.5,121,1,24,-1,57,901.906");

        // little friends and floating oranges along the level
        for (int col = 18; col < end; col += 22) {
            paint(mini, col * 30, 375, 0.3f, "904");
        }
        for (int col = 7; col < end; col += 9) {
            paint(orange, col * 30, col % 2 ? 345 : 315, 0.3f, "900");
        }
        // twinkling sparkles that follow you
        for (int i = 0; i < 30; i++) {
            gd_object(211, 30 + i * 47 % 600, 165 + i * 83 % 220, fmt::format(
                "21,14,6,45,32,{},121,1,24,-3,57,{}",
                i % 3 == 0 ? "0.25" : "0.15", 902 + i % 2));
        }

        // lock the capybara and sparkles to the player's x
        for (int group : {901, 902, 903}) {
            placeWith(901, 1, 40 + group % 3, fmt::format(
                "51,{},28,0,29,0,10,999,58,1", group));
        }
        placeWith(1007, 1, 44, "51,906,10,0,35,0");

        int const dx[4] = {20, 15, -20, -15};
        int const dy[4] = {30, -20, 15, -25};
        for (int col = 3, i = 0; col < end; col += 6, i++) {
            // the capybara drifts
            placeWith(901, col, 45, fmt::format(
                "51,901,28,{},29,{},10,0.5,30,1", dx[i % 4], dy[i % 4]));
            // friends hop up, then back down
            placeWith(901, col, 46, "51,904,28,0,29,24,10,0.25,30,3");
            placeWith(901, col + 3, 46, "51,904,28,0,29,-24,10,0.25,30,2");
        }
        for (int col = 5, i = 0; col < end; col += 9, i++) {
            // ear wiggle
            placeWith(901, col, 47, "51,905,28,0,29,8,10,0.12");
            placeWith(901, col + 1, 47, "51,905,28,0,29,-8,10,0.12");
            // blink
            placeWith(1007, col + 3, 48, "51,906,10,0,35,1");
            placeWith(1007, col + 4, 48, "51,906,10,0,35,0");
        }
        // the two sparkle groups take turns fading
        for (int col = 2, i = 0; col < end; col += 4, i++) {
            placeWith(1007, col, 49, fmt::format(
                "51,902,10,0.35,35,{}", i % 2 ? "1" : "0.15"));
            placeWith(1007, col, 50, fmt::format(
                "51,903,10,0.35,35,{}", i % 2 ? "0.15" : "1"));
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
            {90, 180, 160}, {120, 190, 100}, {70, 160, 190},
            {200, 170, 90}, {80, 150, 110}, {90, 110, 170}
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

        // the floating oranges bob up and down
        constexpr int GROUP = 900;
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
                switch (roll(0, 3)) {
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
                    case 3: { // hop up the trees: one high, then two high
                        for (int s = 0; s < 3; s++) place(BLOCK, x++, 0);
                        for (int s = 0; s < 3; s++) {
                            place(BLOCK, x, 0);
                            place(BLOCK, x++, 1);
                        }
                        for (int i = -1; i <= 1; i++) { // leaves above
                            deco((x - 2) * 30 + i * 24, 180, 23, 0.9f, -3, 45);
                        }
                        deco((x - 2) * 30, 205, 16, 0.9f, -3, 45);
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
        addForest(x);
    }
};
