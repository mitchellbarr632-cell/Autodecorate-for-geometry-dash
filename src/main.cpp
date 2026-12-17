#include "DecoratePopup.hpp"
#include "Engine.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
	ad::reloadCustomPresets();
	log::info("Auto Decorate: {} presets ({} custom)", ad::allPresets().size(), ad::allPresets().size() - ad::builtinCount());
}

class $modify(AutoDecorateEditorUI, EditorUI) {
	bool init(LevelEditorLayer* lel) {
		if (!EditorUI::init(lel)) return false;

		auto* spr = ButtonSprite::create("Deco", 40, true, "bigFont.fnt", "GJ_button_01.png", 28.f, .5f);
		auto* btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecorateEditorUI::onAutoDecorate));
		btn->setID("auto-decorate-button"_spr);

		if (auto* menu = this->getChildByID("undo-menu")) {
			menu->addChild(btn);
			menu->updateLayout();
		} else {
			// fallback if another mod renamed the menu: our own small menu in the top-left corner
			auto* menu2 = CCMenu::create();
			auto win = CCDirector::get()->getWinSize();
			menu2->setPosition({50.f, win.height - 30.f});
			menu2->addChild(btn);
			this->addChild(menu2, 10);
		}
		return true;
	}

	void onAutoDecorate(CCObject*) {
		if (auto* popup = DecoratePopup::create(m_editorLayer)) popup->show();
	}
};
