#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include "AIDecoPopup.hpp"

using namespace geode::prelude;

class $modify(AIDecoEditorUI, EditorUI) {
	bool init(LevelEditorLayer* layer) {
		if (!EditorUI::init(layer)) return false;

		// New editor session: forget old "undo last" data.
		AIDecoPopup::clearBatch();

		auto winSize = CCDirector::get()->getWinSize();

		auto spr = ButtonSprite::create("AI Deco");
		spr->setScale(0.6f);

		auto btn = CCMenuItemSpriteExtra::create(
			spr, this, menu_selector(AIDecoEditorUI::onAIDeco)
		);

		auto menu = CCMenu::create();
		menu->setID("ai-deco-menu"_spr);
		menu->addChild(btn);
		menu->setPosition({winSize.width - 50.f, winSize.height - 70.f});
		this->addChild(menu, 100);

		return true;
	}

	void onAIDeco(CCObject*) {
		if (auto popup = AIDecoPopup::create(this)) {
			popup->show();
		}
	}
};
