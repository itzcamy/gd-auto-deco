// Put this file at: src/main.cpp
#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include <cmath>
#include <random>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr float GRID = 30.f;

    // Object IDs treated as "solid blocks". Add more IDs here if you want
    // other block types to get decorated too.
    const std::unordered_set<int> BLOCK_IDS = {1, 2, 3, 4, 5, 6, 7, 40};

    int toCell(float v) {
        return static_cast<int>(std::floor(v / GRID));
    }

    int64_t cellKey(int gx, int gy) {
        return (static_cast<int64_t>(gx) << 32) | static_cast<uint32_t>(gy);
    }

    struct Dir {
        int dx;
        int dy;
        float rotation;
        bool isSide;
        bool isBottom;
    };

    const Dir DIRS[] = {
        { 0,  1,   0.f, false, false}, // top
        { 1,  0,  90.f, true,  false}, // right
        { 0, -1, 180.f, false, true }, // bottom
        {-1,  0, 270.f, true,  false}, // left
    };
}

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto winSize = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("auto-deco-menu"_spr);
        menu->setPosition({0.f, 0.f});

        auto spr = ButtonSprite::create("Auto Deco");
        spr->setScale(0.6f);

        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(AutoDecoEditorUI::onAutoDeco)
        );
        btn->setPosition({60.f, winSize.height - 75.f});
        menu->addChild(btn);

        this->addChild(menu, 100);
        return true;
    }

    void onAutoDeco(CCObject*) {
        auto lel = m_editorLayer;
        if (!lel || !lel->m_objects) return;

        auto mod = Mod::get();
        int decoID = static_cast<int>(mod->getSettingValue<int64_t>("deco-id"));
        int chance = static_cast<int>(mod->getSettingValue<int64_t>("chance"));
        bool sides = mod->getSettingValue<bool>("sides");
        bool bottom = mod->getSettingValue<bool>("bottom");

        // Every block in the level counts as "occupied" so we only decorate open edges.
        std::unordered_set<int64_t> occupied;
        std::vector<GameObject*> allBlocks;
        for (auto obj : CCArrayExt<GameObject*>(lel->m_objects)) {
            if (!obj || !BLOCK_IDS.contains(obj->m_objectID)) continue;
            occupied.insert(cellKey(toCell(obj->getPositionX()), toCell(obj->getPositionY())));
            allBlocks.push_back(obj);
        }

        // If the user has a selection, only decorate that. Otherwise decorate everything.
        std::vector<GameObject*> targets;
        auto selected = this->getSelectedObjects();
        if (selected && selected->count() > 0) {
            for (auto obj : CCArrayExt<GameObject*>(selected)) {
                if (obj && BLOCK_IDS.contains(obj->m_objectID)) targets.push_back(obj);
            }
        } else {
            targets = allBlocks;
        }

        if (targets.empty()) {
            FLAlertLayer::create("Auto Decorate", "No blocks found to decorate.", "OK")->show();
            return;
        }

        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> roll(1, 100);

        std::unordered_set<int64_t> placed;
        int count = 0;

        for (auto block : targets) {
            int gx = toCell(block->getPositionX());
            int gy = toCell(block->getPositionY());

            for (auto const& d : DIRS) {
                if (d.isSide && !sides) continue;
                if (d.isBottom && !bottom) continue;

                int nx = gx + d.dx;
                int ny = gy + d.dy;
                auto key = cellKey(nx, ny);

                if (occupied.contains(key) || placed.contains(key)) continue;
                if (roll(rng) > chance) continue;

                CCPoint pos = {
                    block->getPositionX() + d.dx * GRID,
                    block->getPositionY() + d.dy * GRID
                };

                auto deco = lel->createObject(decoID, pos, true);
                if (!deco) continue;

                deco->setRotation(d.rotation);
                placed.insert(key);
                count++;
            }
        }

        FLAlertLayer::create(
            "Auto Decorate",
            fmt::format("Added {} decoration objects. Use undo if you don't like it!", count),
            "OK"
        )->show();
    }
};
