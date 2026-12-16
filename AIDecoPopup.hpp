#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>

using namespace geode::prelude;

class AIDecoPopup : public geode::Popup {
protected:
	Ref<EditorUI> m_editor;
	TextInput* m_input = nullptr;
	CCMenuItemSpriteExtra* m_sendBtn = nullptr;
	async::TaskHolder<web::WebResponse> m_holder;
	bool m_busy = false;

	bool init(EditorUI* editor);
	void onSend(CCObject*);
	void onUndo(CCObject*);
	void onResponse(web::WebResponse res);
	void applyObjects(matjson::Value root);
	void setBusy(bool busy);

public:
	static AIDecoPopup* create(EditorUI* editor);
	// Forget the list of objects added by the last request (call when the editor opens).
	static void clearBatch();
};
