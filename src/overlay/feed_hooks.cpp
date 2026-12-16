// Screen-only hitbox overlay hooks. No predictive physics or simulated players.
#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "hitboxes.hpp"
#include "level_overlay/level_overlay.hpp"
#include "player_overlay.hpp"


using namespace geode::prelude;

namespace layoutfeed {
    namespace {
        void setupForLayer(GJBaseGameLayer* layer) {
            player_overlay::attach(layer);
            hitboxes::attach(layer);
        }

        void teardownForLayer(GJBaseGameLayer* layer) {
            hitboxes::detach(layer);
            player_overlay::detach(layer);
        }

        void updateOverlays(GJBaseGameLayer* layer) {
            hitboxes::update(layer);
        }

        void toggleSetting(char const* key) {
            if (!player_overlay::layer()) return;
            auto* mod = Mod::get();
            mod->setSettingValue<bool>(key, !mod->getSettingValue<bool>(key));
        }
    }

    class $modify(FeedPlayLayer, PlayLayer) {
        bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
            if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
            if (level_overlay::inLevelB()) return true;
            setupForLayer(this);
            return true;
        }

        void updateVisibility(float dt) override {
            PlayLayer::updateVisibility(dt);
            if (!level_overlay::inLevelB()) updateOverlays(this);
        }

        void onQuit() {
            if (!level_overlay::inLevelB()) teardownForLayer(this);
            PlayLayer::onQuit();
        }
    };

    class $modify(FeedEditorLayer, LevelEditorLayer) {
        bool init(GJGameLevel* level, bool unknown) {
            if (!LevelEditorLayer::init(level, unknown)) return false;
            setupForLayer(this);
            return true;
        }

        void updateVisibility(float dt) override {
            LevelEditorLayer::updateVisibility(dt);
            updateOverlays(this);
        }

        void onExit() override {
            teardownForLayer(this);
            LevelEditorLayer::onExit();
        }
    };


}

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "toggle-hitboxes-keybind",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) layoutfeed::toggleSetting("show-hitboxes");
        }
    );

}
