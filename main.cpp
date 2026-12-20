#include <Geode/Geode.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "AddPopup.hpp"

using namespace geode::prelude;

// Adds a big green "+ Main" button to the top right of a level screen.
static void addPlusButton(CCLayer* layer, CCObject* target, SEL_MenuHandler callback) {
    auto sprite = ButtonSprite::create("+ Main");
    sprite->setScale(0.8f);
    auto btn = CCMenuItemSpriteExtra::create(sprite, target, callback);
    btn->setID("add-main-level-button"_spr);

    auto menu = CCMenu::create();
    menu->setID("add-main-level-menu"_spr);
    menu->setPosition({0.f, 0.f});
    auto winSize = CCDirector::get()->getWinSize();
    btn->setPosition({winSize.width - 55.f, winSize.height - 25.f});
    menu->addChild(btn);
    layer->addChild(menu, 1000);
    log::info("Main Levels Plus: added + button");
    Notification::create("Main Levels Plus: button added", NotificationIcon::Success, 1.5f)->show();
}

// Proof the mod is running: a toast on the main menu.
class $modify(MLPMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static bool shown = false;
        if (!shown) {
            shown = true;
            Notification::create("Main Levels Plus v1.0.1 loaded", NotificationIcon::Success, 3.f)->show();
        }
        return true;
    }
};

// Plus button on every online / saved level.
class $modify(MLPLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        addPlusButton(this, this, menu_selector(MLPLevelInfoLayer::onAddMain));
        return true;
    }

    void onAddMain(CCObject*) {
        AddPopup::create(m_level)->show();
    }
};

// Plus button on levels in your editor, so you can add them without publishing.
class $modify(MLPEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if (!EditLevelLayer::init(level)) return false;
        addPlusButton(this, this, menu_selector(MLPEditLevelLayer::onAddMain));
        return true;
    }

    void onAddMain(CCObject*) {
        AddPopup::create(m_level)->show();
    }
};

// Makes the game "know" our added levels and skip the main-level integrity check for them.
class $modify(LevelTools) {
    static GJGameLevel* getLevel(int levelID, bool loadFromSave) {
        if (auto entry = mlp::find(levelID)) {
            return mlp::build(*entry);
        }
        return LevelTools::getLevel(levelID, loadFromSave);
    }

    static bool verifyLevelIntegrity(gd::string levelString, int levelID) {
        if (mlp::find(levelID)) return true;
        return LevelTools::verifyLevelIntegrity(levelString, levelID);
    }
};

// Adds a page for each added level at the end of the main levels list.
class $modify(MLPLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;

        auto const& list = mlp::entries();
        if (list.empty() || !m_scrollLayer) return true;

        // If the game ends the list with a "coming soon" page, insert before it instead.
        int insertAt = m_scrollLayer->getTotalPages();
        for (auto const& entry : list) {
            auto level = LevelTools::getLevel(entry.id, false);
            auto levelPage = LevelPage::create(level);
            m_scrollLayer->addPage(levelPage, insertAt);
            insertAt++;
        }
        return true;
    }
};
