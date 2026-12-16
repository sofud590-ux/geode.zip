#include "AIDecoPopup.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <sstream>

namespace {
	// Objects added by the most recent request, so the Undo button can remove them.
	std::vector<Ref<GameObject>> s_batch;

	constexpr int MAX_OBJECT_ID = 3500;

	char const* SYSTEM_PROMPT =
		"You are a Geometry Dash level decorator. The user describes the decoration style they want. "
		"You receive the objects already in the level, one per line as: id x y rotation. "
		"1 block = 30 units. X grows to the right, Y grows upward.\n"
		"Reply with ONLY a JSON object, no explanation, no markdown fences, in this exact shape:\n"
		"{\"objects\":[{\"id\":123,\"x\":300,\"y\":45,\"rot\":0,\"scale\":1.0}]}\n"
		"Rules:\n"
		"- Only add purely decorative objects. Never add hazards, portals, triggers, pads or orbs.\n"
		"- Place decoration near or around the given objects, not far away from them.\n"
		"- Do not place objects exactly on top of the player path in a way that hides it.\n"
		"- Use the allowed ID list if one is given. Otherwise only use object IDs you are sure exist.\n"
		"- Never exceed the maximum number of new objects you are told.";

	std::string trim(std::string s) {
		auto notSpace = [](unsigned char c) { return !std::isspace(c); };
		s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
		s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
		return s;
	}

	std::set<int> parseIds(std::string const& text) {
		std::set<int> ids;
		std::stringstream ss(text);
		std::string part;
		while (std::getline(ss, part, ',')) {
			part = trim(part);
			if (part.empty()) continue;
			try {
				int v = std::stoi(part);
				if (v > 0) ids.insert(v);
			} catch (...) {}
		}
		return ids;
	}

	// Describe level objects (or only the selected ones) as compact text lines.
	std::string describeObjects(EditorUI* ui, int maxObjects, bool& usedSelection) {
		std::vector<GameObject*> all;

		auto selected = ui->getSelectedObjects();
		usedSelection = selected && selected->count() > 0;

		CCArray* source = usedSelection ? selected : ui->m_editorLayer->m_objects;
		if (source) {
			for (auto obj : CCArrayExt<GameObject*>(source)) {
				if (obj) all.push_back(obj);
			}
		}

		size_t stride = 1;
		if (all.size() > static_cast<size_t>(maxObjects)) {
			stride = (all.size() + maxObjects - 1) / maxObjects;
		}

		std::ostringstream out;
		for (size_t i = 0; i < all.size(); i += stride) {
			auto obj = all[i];
			auto pos = obj->getPosition();
			out << obj->m_objectID << ' '
				<< static_cast<int>(std::lround(pos.x)) << ' '
				<< static_cast<int>(std::lround(pos.y)) << ' '
				<< static_cast<int>(std::lround(obj->getRotation())) << '\n';
		}
		return out.str();
	}

	// Pull the first {...} block out of the model's reply (it may add stray text or fences).
	std::string extractJson(std::string const& text) {
		auto first = text.find('{');
		auto last = text.rfind('}');
		if (first == std::string::npos || last == std::string::npos || last < first) return "";
		return text.substr(first, last - first + 1);
	}
}

AIDecoPopup* AIDecoPopup::create(EditorUI* editor) {
	auto ret = new AIDecoPopup();
	if (ret->init(editor)) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

void AIDecoPopup::clearBatch() {
	s_batch.clear();
}

bool AIDecoPopup::init(EditorUI* editor) {
	if (!Popup::init(360.f, 210.f)) return false;

	m_editor = editor;
	this->setTitle("AI Auto Deco");

	// Note: GD fonts have no Vietnamese accents, so all in-game text is English.
	auto hint = CCLabelBMFont::create(
		"Select objects first to decorate only them.", "chatFont.fnt"
	);
	hint->setScale(0.7f);
	m_mainLayer->addChildAtPosition(hint, Anchor::Center, {0.f, 55.f});

	m_input = TextInput::create(320.f, "e.g. purple neon style, glow around blocks", "chatFont.fnt");
	m_input->setCommonFilter(CommonFilter::Text);
	m_input->setMaxCharCount(200);
	m_mainLayer->addChildAtPosition(m_input, Anchor::Center, {0.f, 20.f});

	auto sendSpr = ButtonSprite::create("Decorate");
	m_sendBtn = CCMenuItemSpriteExtra::create(sendSpr, this, menu_selector(AIDecoPopup::onSend));
	m_buttonMenu->addChildAtPosition(m_sendBtn, Anchor::Center, {-70.f, -40.f});

	auto undoSpr = ButtonSprite::create("Undo last");
	auto undoBtn = CCMenuItemSpriteExtra::create(undoSpr, this, menu_selector(AIDecoPopup::onUndo));
	m_buttonMenu->addChildAtPosition(undoBtn, Anchor::Center, {80.f, -40.f});

	return true;
}

void AIDecoPopup::setBusy(bool busy) {
	m_busy = busy;
	if (m_sendBtn) {
		m_sendBtn->setEnabled(!busy);
		m_sendBtn->setOpacity(busy ? 120 : 255);
	}
}

void AIDecoPopup::onSend(CCObject*) {
	if (m_busy) return;

	auto mod = Mod::get();
	auto apiKey = trim(mod->getSettingValue<std::string>("api-key"));
	if (apiKey.empty()) {
		Notification::create("Set your API key in the mod settings first.", NotificationIcon::Error)->show();
		return;
	}

	auto request = trim(m_input->getString());
	if (request.empty()) {
		Notification::create("Type what style you want first.", NotificationIcon::Warning)->show();
		return;
	}

	int maxRead = static_cast<int>(mod->getSettingValue<int64_t>("max-read-objects"));
	int maxNew = static_cast<int>(mod->getSettingValue<int64_t>("max-new-objects"));
	auto allowed = parseIds(mod->getSettingValue<std::string>("deco-ids"));

	bool usedSelection = false;
	auto levelText = describeObjects(m_editor, maxRead, usedSelection);

	std::ostringstream user;
	user << "Decoration request: " << request << "\n";
	user << "Maximum number of new objects: " << maxNew << "\n";
	if (!allowed.empty()) {
		user << "Allowed object IDs: ";
		bool firstId = true;
		for (int id : allowed) {
			if (!firstId) user << ',';
			user << id;
			firstId = false;
		}
		user << "\n";
	}
	user << (usedSelection ? "Selected objects" : "Level objects") << " (id x y rotation):\n";
	user << (levelText.empty() ? "(level is empty)\n" : levelText);

	matjson::Value message = matjson::Value::object();
	message["role"] = "user";
	message["content"] = user.str();

	matjson::Value messages = matjson::Value::array();
	messages.push(message);

	matjson::Value payload = matjson::Value::object();
	payload["model"] = mod->getSettingValue<std::string>("model");
	payload["max_tokens"] = 8000;
	payload["system"] = std::string(SYSTEM_PROMPT);
	payload["messages"] = messages;

	web::WebRequest req;
	req.header("x-api-key", apiKey);
	req.header("anthropic-version", "2023-06-01");
	req.header("content-type", "application/json");
	req.timeout(std::chrono::seconds(120));
	req.bodyJSON(payload);

	this->setBusy(true);
	Notification::create("Asking the AI...", NotificationIcon::Loading, 2.f)->show();

	m_holder.spawn(
		req.post("https://api.anthropic.com/v1/messages"),
		[this](web::WebResponse res) {
			this->onResponse(std::move(res));
		}
	);
}

void AIDecoPopup::onResponse(web::WebResponse res) {
	this->setBusy(false);

	if (!res.ok()) {
		log::warn("AI request failed: {} {}", res.code(), res.string().unwrapOr(""));
		Notification::create(
			fmt::format("AI request failed (code {}). Check key/model.", res.code()),
			NotificationIcon::Error
		)->show();
		return;
	}

	auto jsonRes = res.json();
	if (!jsonRes) {
		Notification::create("Could not read the AI reply.", NotificationIcon::Error)->show();
		return;
	}
	auto root = jsonRes.unwrap();

	// The reply text lives in content[].text
	std::string text;
	auto content = root["content"];
	if (auto arr = content.asArray()) {
		for (auto& block : arr.unwrap()) {
			if (block["type"].asString().unwrapOr("") == "text") {
				text += block["text"].asString().unwrapOr("");
			}
		}
	}

	auto jsonText = extractJson(text);
	if (jsonText.empty()) {
		log::warn("AI reply had no JSON: {}", text);
		Notification::create("AI reply had no usable JSON. Try again.", NotificationIcon::Error)->show();
		return;
	}

	auto parsed = matjson::parse(jsonText);
	if (!parsed) {
		log::warn("AI JSON parse failed: {}", jsonText);
		Notification::create("AI reply was not valid JSON. Try again.", NotificationIcon::Error)->show();
		return;
	}

	this->applyObjects(parsed.unwrap());
}

void AIDecoPopup::applyObjects(matjson::Value root) {
	auto layer = m_editor->m_editorLayer;
	auto mod = Mod::get();
	int maxNew = static_cast<int>(mod->getSettingValue<int64_t>("max-new-objects"));
	auto allowed = parseIds(mod->getSettingValue<std::string>("deco-ids"));

	auto objectsValue = root["objects"];
	auto arr = objectsValue.asArray();
	if (!arr) {
		Notification::create("AI reply had no objects list.", NotificationIcon::Error)->show();
		return;
	}

	// A new request replaces the "undo last" target.
	s_batch.clear();

	int added = 0;
	int skipped = 0;
	for (auto& item : arr.unwrap()) {
		if (added >= maxNew) break;

		int id = static_cast<int>(item["id"].asInt().unwrapOr(0));
		double x = item["x"].asDouble().unwrapOr(0.0);
		double y = item["y"].asDouble().unwrapOr(0.0);
		double rot = item["rot"].asDouble().unwrapOr(0.0);
		double scale = item["scale"].asDouble().unwrapOr(1.0);

		if (id <= 0 || id > MAX_OBJECT_ID) { skipped++; continue; }
		if (!allowed.empty() && !allowed.contains(id)) { skipped++; continue; }
		scale = std::clamp(scale, 0.1, 5.0);

		auto obj = layer->createObject(id, CCPoint{static_cast<float>(x), static_cast<float>(y)}, false);
		if (!obj) { skipped++; continue; }

		// Safety net: only keep objects the game classifies as plain decoration.
		if (obj->m_objectType != GameObjectType::Decoration) {
			layer->removeObject(obj, true);
			skipped++;
			continue;
		}

		obj->setRotation(static_cast<float>(rot));
		obj->setScale(static_cast<float>(scale));
		s_batch.push_back(obj);
		added++;
	}

	Notification::create(
		fmt::format("Added {} objects ({} skipped).", added, skipped),
		added > 0 ? NotificationIcon::Success : NotificationIcon::Warning
	)->show();
}

void AIDecoPopup::onUndo(CCObject*) {
	auto layer = m_editor->m_editorLayer;
	int removed = 0;
	for (auto& obj : s_batch) {
		// Skip objects the user already deleted by hand.
		if (obj && obj->getParent()) {
			layer->removeObject(obj, true);
			removed++;
		}
	}
	s_batch.clear();
	Notification::create(fmt::format("Removed {} objects.", removed), NotificationIcon::Success)->show();
}
