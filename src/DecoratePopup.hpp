#pragma once

#include "Engine.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include <functional>

// Sections shared between the main popup and the sections popup.
std::vector<ad::Section>& sharedSections();
// Called by the sections popup when the user closes it, so the main popup can refresh.
std::function<void()>& sectionsChanged();

// Drawn picture of what the chosen preset should look like, with a little fake gameplay in front of it
// and a flash that follows the preset's lighting rhythm.
class ScenePreview : public cocos2d::CCNode {
protected:
	cocos2d::CCDrawNode* m_draw = nullptr;
	cocos2d::CCLayerColor* m_flash = nullptr;
	float m_w = 0.f, m_h = 0.f, m_t = 0.f, m_period = .5f, m_gain = .3f;
	bool m_smooth = false;

	bool init(float w, float h);
	void update(float dt) override;

public:
	static ScenePreview* create(float w, float h);
	void setScene(ad::PreviewScene const& s);
	void setBeat(float periodSecs, ad::RGB color, ad::Light light);
};

// Thin map of the whole level: path height, portals (coloured by gamemode) and section boundaries.
class MapStrip : public cocos2d::CCNode {
protected:
	cocos2d::CCDrawNode* m_draw = nullptr;
	float m_w = 0.f, m_h = 0.f;

	bool init(float w, float h);

public:
	static MapStrip* create(float w, float h);
	void set(ad::LevelMap const& m, std::vector<float> const& cuts);
};

class DecoratePopup : public geode::Popup {
protected:
	LevelEditorLayer* m_lel = nullptr;
	ad::LevelMap m_map;

	int m_preset = -1;        // -1 = Surprise me
	int m_surprise = 0;       // which preset the preview shows while on Surprise me
	int m_palFrom = -1;       // style transfer sources (-1 = keep)
	int m_motifFrom = -1;
	int m_lightFrom = -1;
	int m_intensity = 1;
	int m_paletteMode = 0;
	int m_richness = 1;
	bool m_beat = true;
	bool m_follow = true;
	float m_variation = 0.5f;
	float m_hue = 0.f;
	float m_density = 1.f;
	int m_page = 0;
	int m_cur = -1;           // page that new controls are being added to (-1 = always visible)

	std::vector<cocos2d::CCNode*> m_pageNodes[3];
	std::vector<geode::TextInput*> m_pageInputs[3];

	ScenePreview* m_preview = nullptr;
	MapStrip* m_mapStrip = nullptr;
	cocos2d::CCLabelBMFont* m_presetLabel = nullptr;
	cocos2d::CCLabelBMFont* m_presetInfo = nullptr;
	cocos2d::CCLabelBMFont* m_mapInfo = nullptr;
	cocos2d::CCLabelBMFont* m_palLabel = nullptr;
	cocos2d::CCLabelBMFont* m_motifLabel = nullptr;
	cocos2d::CCLabelBMFont* m_lightLabel = nullptr;
	cocos2d::CCLabelBMFont* m_varLabel = nullptr;
	cocos2d::CCLabelBMFont* m_hueLabel = nullptr;
	cocos2d::CCLabelBMFont* m_densLabel = nullptr;
	cocos2d::CCLabelBMFont* m_sectionLabel = nullptr;
	ButtonSprite* m_tabBtns[3] = {};
	ButtonSprite* m_intBtns[3] = {};
	ButtonSprite* m_palBtns[3] = {};
	ButtonSprite* m_richBtns[3] = {};
	ButtonSprite* m_beatBtn = nullptr;
	ButtonSprite* m_followBtn = nullptr;
	geode::TextInput* m_bpm = nullptr;
	geode::TextInput* m_offset = nullptr;
	geode::TextInput* m_seed = nullptr;

	bool init(LevelEditorLayer* lel);
	void refresh();
	void rebuildPreview();
	void showPage(int page);
	void onAction(cocos2d::CCObject* sender);
	void generate();
	void saveCustom();
	void loadSaved();
	void storeSaved();
	std::string mapSummary() const;

	void reg(cocos2d::CCNode* n);
	cocos2d::CCLabelBMFont* addLabel(char const* text, float x, float y, float scale, bool gold = false, bool left = false);
	ButtonSprite* addButton(char const* text, float x, float y, float width, int tag, float scale = .4f);
	void addArrows(float xLeft, float xRight, float y, int tagPrev, int tagNext);
	geode::TextInput* addInput(float x, float y, float width, char const* placeholder, geode::CommonFilter filter);

public:
	~DecoratePopup() override;
	static DecoratePopup* create(LevelEditorLayer* lel);
};

class SectionsPopup : public geode::Popup {
protected:
	static constexpr int ROWS = 5;
	LevelEditorLayer* m_lel = nullptr;
	struct Row {
		geode::TextInput* x0 = nullptr;
		cocos2d::CCLabelBMFont* preset = nullptr;
		ButtonSprite* intensity = nullptr;
		int presetIdx = -1;    // -1 surprise
		int intensityIdx = -1; // -1 = global
	};
	Row m_rows[ROWS];

	bool init(LevelEditorLayer* lel);
	void onAction(cocos2d::CCObject* sender);
	void refreshRow(int i);
	void commit();
	void onClose(cocos2d::CCObject*) override;

public:
	static SectionsPopup* create(LevelEditorLayer* lel);
};
