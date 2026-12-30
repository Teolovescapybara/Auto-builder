#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <random>

using namespace geode::prelude;

class $modify(AutoBuildUI, EditorUI) {
    struct Fields {
        CCMenu* picker = nullptr;
        int limit = 1000000; // furthest x anything may be placed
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

    // a rectangle of any size, optionally tilted
    void rect(int px, int py, int w, int h, int channel, int layer, int turn = 0) {
        gd_object(211, px, py, fmt::format(
            "21,{},128,{:.3f},129,{:.3f},6,{},121,1,24,{}",
            channel, w / 30.f, h / 30.f, turn, layer));
    }

    // a mossy log: bark, grain, knots and grass spilling over the top
    void skinBlock(int px, int py, int col) {
        rect(px, py, 33, 33, 21, 5);
        rect(px, py - 13, 33, 6, 28, 7);       // shaded underside
        rect(px, py + 2, 33, 2, 29, 7);        // light grain
        rect(px, py - 5, 33, 2, 22, 7);        // dark grain
        rect(px + (col % 2 ? 7 : -7), py - 2, 7, 5, 28, 7);   // knot
        rect(px, py + 12, 33, 8, 16, 7);       // moss
        for (int i = 0; i < 5; i++) {          // hanging and standing blades
            int bx = px - 12 + i * 6;
            rect(bx, py + 7 - (col + i) % 3, 3, 7 + (col + i) % 4, i % 2 ? 23 : 16, 7);
            rect(bx + 2, py + 17, 2, 6, 24, 7, (i - 2) * 12);
        }
    }

    // a sharpened wooden stake covering the black spike
    void skinSpike(int px, int py) {
        for (int i = 0; i < 10; i++) {
            int w = 29 - i * 3;
            int y = py - 14 + i * 3;
            rect(px, y, w, 4, i > 7 ? 26 : 21, 7);          // wood, pale tip
            rect(px - w / 3, y, w / 3 + 1, 4, 28, 7);       // shaded side
            if (i < 8) rect(px + w / 5, y, 2, 4, 29, 7);    // grain
        }
    }

    // distant hills, ferns and falling leaves
    void addScenery(int end) {
        for (int col = 0; col < end; col += 7) {
            for (int i = 0; i < 5; i++) { // stepped hill
                int w = 260 - i * 46, y = 14 + i * 16 + (col % 3) * 6;
                gd_object(211, col * 30, y, fmt::format(
                    "21,31,128,{:.3f},129,0.6,121,1,24,-5,25,-20", w / 30.f));
            }
        }
        for (int col = 5; col < end; col += 6) { // fern
            for (int i = -3; i <= 3; i++) {
                rect(col * 30 + i * 6, 14 - std::abs(i) * 2, 4,
                     28 - std::abs(i) * 4, i % 2 ? 23 : 16, -1, i * 22);
            }
        }
        for (int col = 3; col < end; col += 9) { // bark and moss on trunks
            int px = col * 30, top = 200 + (col * 13) % 90;
            for (int y = 22; y < top - 20; y += 23) {
                rect(px + (y % 3) * 4 - 4, y, 3, 13, 28, -5);
                if (y % 2) rect(px - 8, y + 6, 9, 5, 23, -5, 20);
            }
        }
        for (int col = 1; col < end; col += 5) { // pebbles
            rect(col * 30 + 6, 4, 10, 7, 28, -1);
            rect(col * 30 + 5, 6, 6, 3, 29, -1);
            rect(col * 30 + 17, 3, 6, 5, 22, -1);
        }
        for (int col = 14; col < end; col += 23) { // butterflies
            int px = col * 30, py = 120 + col % 5 * 18;
            for (int side : {-1, 1}) {
                rect(px + side * 7, py + 3, 11, 9, 15, -3, side * 30);
                rect(px + side * 6, py - 5, 8, 7, 20, -3, -side * 30);
                rect(px + side * 8, py + 4, 4, 3, 14, -1, side * 30);
            }
            rect(px, py, 3, 16, 12, -1);
        }
        // leaves that drift down beside the player, then start again
        constexpr int LEAVES = 907;
        for (int i = 0; i < 24; i++) {
            gd_object(211, 40 + i * 53 % 620, 260 + i * 41 % 260, fmt::format(
                "21,{},128,0.3,129,0.18,6,{},121,1,24,-1,57,{}",
                i % 3 == 0 ? 15 : i % 3 == 1 ? 24 : 16, i * 37 % 180, LEAVES));
        }
        placeWith(901, 1, 60, "51,907,28,0,29,0,10,999,58,1");
        for (int col = 2; col < end; col += 12) {
            placeWith(901, col, 61, "51,907,28,-60,29,-270,10,0.7");
            placeWith(901, col + 10, 62, "51,907,28,60,29,270,10,0");
        }
        // leafy bushes with berries
        for (int col = 9; col < end; col += 13) {
            for (int i = 0; i < 7; i++) {
                deco(col * 30 + i * 9 - 27, 10 + (i % 3) * 7 + (i == 3 ? 9 : 0),
                     i % 3 == 0 ? 25 : i % 3 == 1 ? 23 : 16, 0.55f, -1, i * 31);
            }
            for (int i = 0; i < 4; i++) {
                deco(col * 30 + i * 14 - 20, 14 + (i * 11) % 17, 20, 0.12f, -1, 45);
            }
        }
        // clouds and birds that travel with you
        constexpr int SKY = 908;
        auto sky = [&](int px, int py, int w, int h, int channel, int turn) {
            gd_object(211, px, py, fmt::format(
                "21,{},128,{:.3f},129,{:.3f},6,{},121,1,24,-5,25,-30,57,{}",
                channel, w / 30.f, h / 30.f, turn, SKY));
        };
        for (int i = 0; i < 4; i++) {
            int px = 60 + i * 170, py = 285 + (i % 2) * 35;
            sky(px, py, 80, 16, 32, 0);
            sky(px - 8, py + 11, 44, 16, 32, 0);
            sky(px + 18, py + 8, 30, 12, 32, 0);
        }
        for (int i = 0; i < 3; i++) {
            int px = 180 + i * 140, py = 250 + (i * 37) % 50;
            sky(px - 6, py, 14, 3, 28, 25);
            sky(px + 6, py, 14, 3, 28, -25);
        }
        placeWith(901, 1, 64, "51,908,28,0,29,0,10,999,58,1");
        placeWith(899, 0, 65, "23,32,7,215,8,240,9,235,10,0,35,0.3");

        placeWith(899, 0, 63, "23,31,7,45,8,115,9,100,10,0,35,0.55");
    }

    // swaying-look grass, flowers, mushrooms, trees and light rays
    void addForest(int end) {
        for (int col = 0; col < end; col++) {
            int px = col * 30;
            for (int i = 0; i < 4; i++) {
                int h = 10 + (col * 7 + i * 5) % 11;
                int lean = ((col * 3 + i * 7) % 5 - 2) * 9;
                int shade = i % 3 == 0 ? 23 : i % 3 == 1 ? 16 : 24;
                rect(px + i * 8, h / 2, 3, h, shade, -1, lean);
            }
            if (col % 11 == 4) { // flower
                rect(px + 15, 9, 2, 18, 23, -1);
                deco(px + 15, 20, col % 2 ? 20 : 14, 0.22f, -1, 45);
                deco(px + 15, 20, 15, 0.09f, -1);
            }
            if (col % 17 == 9) { // mushroom
                rect(px + 10, 6, 6, 12, 14, -1);
                rect(px + 10, 14, 18, 6, 20, -1);
                rect(px + 10, 18, 10, 4, 20, -1);
                rect(px + 7, 15, 3, 3, 19, -1);
            }
        }
        for (int col = 3; col < end; col += 9) {
            int px = col * 30, top = 200 + (col * 13) % 90;
            rect(px, top / 2, 24, top, 22, -5);      // trunk
            rect(px - 7, top / 2, 4, top, 28, -5);   // shadow side
            rect(px + 6, top / 2, 3, top, 29, -5);   // light side
            rect(px - 17, 7, 24, 8, 22, -5, -25);    // roots
            rect(px + 17, 7, 24, 8, 22, -5, 25);
            rect(px + 22, top - 45, 44, 7, 22, -5, -30); // branch
            // round, leafy crown: dark underneath, light on top
            for (int i = 0; i < 26; i++) {
                int dx = (i * 37 + col) % 109 - 54;
                int dy = i * 3 - 15 + (i * 11) % 13;
                int shade = i < 9 ? 25 : i < 18 ? 23 : 16;
                deco(px + dx * (34 - i) / 26, top + dy, shade,
                     0.95f - (i % 4) * 0.1f, -5, (i * 23) % 90);
            }
        }
        // soft beams of sunlight
        for (int col = 10; col < end; col += 19) {
            gd_object(211, col * 30, 170, "21,30,128,0.9,129,13,6,28,121,1,24,-5");
            gd_object(211, col * 30 + 70, 170, "21,30,128,0.4,129,13,6,28,121,1,24,-5");
        }
        placeWith(899, 0, 45, "23,30,7,255,8,245,9,190,10,0,35,0.12");
    }


    // add an object with extra properties, written like level data
    // (key,value pairs; row 0 sits on the ground)
    void placeWith(int id, int col, int row, std::string const& props) {
        if (col * 30 > m_fields->limit) return;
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
            size_t c = 0;
            while (c < art[r].size()) {
                char k = art[r][c];
                size_t n = 1;
                while (c + n < art[r].size() && art[r][c + n] == k) n++;
                if (k != '.') {
                    int channel = k == 'D' ? 12 : k == 'S' ? 13
                        : k == 'O' ? 15 : k == 'L' ? 16 : k == 'H' ? 17
                        : k == 'W' ? 18 : k == 'E' ? 19 : k == 'P' ? 20
                        : k == 'Y' ? 14 : k == 'I' ? 26 : k == 'X' ? 27 : 11;
                    // ear pixels get an extra group so they can wiggle
                    std::string groups = group;
                    if (k == 'R' || (k == 'P' && group == "901" && r < 12)) {
                        groups += ".905";
                    }
                    // slightly bigger than a pixel so there are no cuts
                    gd_object(211,
                        left + static_cast<int>((c + (n - 1) / 2.f) * step),
                        top - static_cast<int>(r * step),
                        fmt::format("21,{},128,{:.3f},129,{:.3f},121,1,24,-3,57,{}",
                            channel, (n * step + 1.6f) / 30.f,
                            (step + 1.6f) / 30.f, groups));
                }
                c += n;
            }
        }
    }

    // a big capybara that stays beside you, with friends along the way
    void addBuddy(int end) {
        // body and face, with a yuzu orange balanced on its head
        std::vector<std::string> const capy = {
            "................................................DDLLLLD.....",
            "...............................................DOLLLLLLD....",
            "..............................................DOOOLLLLD.....",
            "........................................DDD..DOYYYOOOOD.....",
            ".......................................DRRRDDOOYYYOOOOOD....",
            "......................................DRRRRRDOOOOOOOOOOD....",
            ".....................................DRRRPRRROOOOOOOOOOD....",
            ".....................................DRRPPPRRDOOOOOOOOD.....",
            ".....................................DRRPPPRRDDOOOOOOD......",
            ".....................................DRRPPPRRFFFOOOOFD......",
            ".....................................DRRRPRRRHHHHHFFFFDD....",
            "....................................DFHRRRRRHHHHHHHHHFFFD...",
            ".................DDDDDDDDDDDDD....DDFHHHRRRHHHHHHHHHHHFFFDD.",
            "............DDDDDFFFFFFFFFFFFFDDDDFFFHHHHHHHWWWWWWWHSHFFFFFD",
            ".........DDDFFHHHHHHHHHHHHHHHFFFFFFFFFHHHHHHHHEDDHHHSSSSDDSD",
            ".......DDHHHHHIIIIIIIIIIIIIHHHHHHHFFFFFFFHHHHDDDDDFSSSSDDDD.",
            "......DHHHHIIIIIIIIIIIIIIIIIIIHHHHHHFFFFFFFFFDDDDDFSSSSSDDSD",
            "....DDHHHHIIIIIIIIIIIIIIIIIIIIIHHHHHHHFFFFFFFFDDDFFSSSSSSSSD",
            "...DHHHHHHHIIIIIIIIIIIIIIIIIIIHHHHFFHHHWWFWWFFFFFFSSSSSSSSD.",
            "..DFHWWFFHHHFFIIIIIIIIIIIIIHHHHHHHFFHHHFFFFFFWWFFFSSSSSSSSDD",
            ".DFFHHHFFHHHFFHHHHHWWWHHHHFFFFHHHHHHHFFFFFWWFFFFFFSSSSSSSSDS",
            "DFFWWFFHHHHHHHFFHHHHWWHFFHHHHHHHHHHHHHFWWFFFFFFFFSSSSSSSSSDS",
            "DFFFFFFHHHHHHHHHHHFFHWWHHFFHHFFFFHHHFFWWWWFFFFFFFSSSSSSSSSDS",
            "FFFFFFWWFFFHHHHHHHHHHHWWHHHHHHHHHHFWWFFFFFWWFFFFFFSSSSDDDDDS",
            "FFFFFFFWWFFWWFHHHFFHHHWWHHHFFFFFFFFFFFFFFFFFFFFFFFDDDDSSSSSS",
            "FFFFFFFFFFFFWWFFFFFFFFFWWFFFWWFFFFFFFFWWFFFFFFFFFFFSSSSSSSFF",
            "FFFFFFWWFFFFFFFFWWFWWFFWWFWWFFFFFFFFFFFWWFFFFFFFFFFFSSSSFFDD",
            "FFFFFFFFFFWWFFFWWWWWWWWWWWWWWWWFFFFFFFWWFFWWFFFFFFFFFSFFFD..",
            "DFFFFFFFFFWWWWWWWWWWWWWWWWWWWWWWWWWWFFFFFFFFFWWFFFFFFFFDD...",
            "DFFFFFFWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWFWWFFFFFDDDDDD.....",
            ".DFFFWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWFFFFDDDD...........",
            "..DFWWWWWWWWWWWXXXXXXXXXXXXXXXWWWWWWWWWWWWFFD...............",
            "...DWWWWWWWXXXXXXXXXXXXXXXXXXXXXXXWWWWWWWWWD................",
            "....DDWWWXXXXXXXXXXXXXXXXXXXXXXXXXXXWWWWWDD.................",
            ".....DWWXXXXXXXXXXXXXXXXXXXXXXXXXXXXXWWWDDD.................",
            ".....DWWWXXXXXXXXXXXXXXXXXXXXXXXXXXXWWDDDDD.................",
            ".....DFWWWWXXXXXXXXXXXXXXXXXXXXXXXWWWWDDDDD.................",
            ".....DFFFFWWWWDDDXXXXXXXXXXXXXWWWWWWFFDDDDD.................",
            ".....DFFFFFFFFDDDDDDDDDDDDDDDDWFFFFFFFDDDDD.................",
            ".....DFFFFFFFFDDDD...........DFFFFFFFFDDDD..................",
            "......DDDDDDDD.DD.............DDDDDDDD.DD...................",
            ".......DDDDDD..................DDDDDD......................."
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
            {23, 40, 130, 55}, {24, 110, 215, 80}, {25, 25, 85, 55},
            {26, 222, 172, 114}, {27, 96, 58, 32}, {28, 66, 40, 22},
            {29, 150, 105, 62}
        };
        int row = 20;
        for (auto const& c : palette) {
            placeWith(899, 0, row++, fmt::format(
                "23,{},7,{},8,{},9,{},10,0", c[0], c[1], c[2], c[3]));
        }

        // the big capybara, right next to the player
        paint(capy, 75, 172, 0.125f, "901");
        // eyelid, hidden until it blinks
        gd_object(211, 251, 114, "21,11,128,0.68,129,0.55,121,1,24,-1,57,901.906");

        // little friends and floating oranges along the level
        for (int col = 18; col < end - 4; col += 22) {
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
            placeWith(901, 1, 48 + group % 3, fmt::format(
                "51,{},28,0,29,0,10,999,58,1", group));
        }
        placeWith(1007, 1, 52, "51,906,10,0,35,0");

        int const dx[4] = {20, 15, -20, -15};
        int const dy[4] = {30, -20, 15, -25};
        for (int col = 3, i = 0; col < end; col += 6, i++) {
            // the capybara drifts
            placeWith(901, col, 53, fmt::format(
                "51,901,28,{},29,{},10,0.5,30,1", dx[i % 4], dy[i % 4]));
            // friends hop up, then back down
            placeWith(901, col, 54, "51,904,28,0,29,24,10,0.25,30,3");
            placeWith(901, col + 3, 54, "51,904,28,0,29,-24,10,0.25,30,2");
        }
        for (int col = 5, i = 0; col < end; col += 9, i++) {
            // ear wiggle
            placeWith(901, col, 55, "51,905,28,0,29,8,10,0.12");
            placeWith(901, col + 1, 55, "51,905,28,0,29,-8,10,0.12");
            // blink
            placeWith(1007, col + 3, 56, "51,906,10,0,35,1");
            placeWith(1007, col + 4, 56, "51,906,10,0,35,0");
        }
        // the two sparkle groups take turns fading
        for (int col = 2, i = 0; col < end; col += 4, i++) {
            placeWith(1007, col, 57, fmt::format(
                "51,902,10,0.35,35,{}", i % 2 ? "1" : "0.15"));
            placeWith(1007, col, 58, fmt::format(
                "51,903,10,0.35,35,{}", i % 2 ? "0.15" : "1"));
        }
    }

    // like placeWith, but at an exact position instead of a grid square
    void gd_object(int id, int px, int py, std::string const& props) {
        if (px > m_fields->limit) return;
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

        m_fields->limit = 1000000;
        constexpr int BLOCK = 1;
        constexpr int SPIKE = 8;
        // game mode portals
        constexpr int CUBE = 12, SHIP = 13, BALL = 47, WAVE = 660, SPIDER = 1331;
        constexpr int UFO = 111, ROBOT = 745, SWING = 1933;

        std::mt19937 rng(std::random_device{}());
        auto roll = [&](int lo, int hi) {
            return std::uniform_int_distribution<int>(lo, hi)(rng);
        };

        // about 2:10. Very hard runs its last quarter at 2x speed
        int const top = level; // the difficulty you picked
        int const finish = top == 3 ? 1420 : 1350;
        int const length = finish / 16; // every game mode twice
        int stop = 0; // column where the current part ends
        int x = 12;
        std::vector<int> starts = {1}; // where each part begins

        auto cube = [&] {
            while (x < stop) {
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
            for (int i = 0; x < stop; i++) {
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
            while (x < stop) {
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
            for (int i = 0; x < stop || i % 2 != 0; i++) {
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

        int const modes[8] = {
            CUBE, SHIP, BALL, UFO, WAVE, ROBOT, SPIDER, SWING
        };
        for (int part = 0; part < 16; part++) {
            // starts easy and climbs to the difficulty you picked
            level = part * (top + 1) / 16;
            // leave room for the next portal
            stop = (part + 1) * length - 16;
            if (part == 15) stop = finish - 40; // never run past the finish
            switch (modes[part % 8]) {
                case CUBE:
                case ROBOT: cube(); break;
                case SHIP:
                    if (level == 3) gates(4, 2, 9);
                    else flying(3 + level);
                    break;
                case BALL: flipping(7, level == 3 ? 9 : 18 - level * 4); break;
                case UFO:
                    if (level == 3) gates(4, 2, 10);
                    else flying(2 + level);
                    break;
                case WAVE:
                    if (level == 3) gates(3, 3, 7);
                    else flying(2 + level);
                    break;
                case SPIDER: flipping(8, level == 3 ? 5 : 14 - level * 3); break;
                case SWING:
                    if (level == 3) gates(5, 2, 11);
                    else flying(2 + level);
                    break;
            }
            if (part == 15) break;
            // walls guide you into the portal unless you're already grounded
            int now = modes[part % 8];
            portal(modes[(part + 1) % 8], now == CUBE || now == ROBOT ? 0 : 10);
            place(10, x - 10, 1); // normal gravity again
            if (top == 3 && part == 11) place(202, x - 10, 1); // 2x speed
        }
        level = top;

        // the game draws its end wall about 11 blocks past the end trigger
        x = finish + 11; // grass and scenery stop here
        m_fields->limit = x * 30;
        placeWith(3600, finish, 1, "36,1"); // end trigger

        addEffects(starts, x, level);
        addBuddy(x);
        addForest(x);
        addScenery(x);
        m_fields->limit = 1000000;
    }
};
