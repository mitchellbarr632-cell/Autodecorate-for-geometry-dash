#pragma once

#include "Engine.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

// Sections shared between the main popup and the sections popup.
std::vector<ad::Section>& sharedSections();

class DecoratePopup : public geode::Popup {
protected:
	LevelEditorLayer* m_lel = nullptr;

	int m_preset = -1;        // -1 = Surprise me
	int m_palFrom = -1;       // style transfer: palette source (-1 = none)
	int m_motifFrom = -1;     // style transfer: shapes/motion source
	int m_lightFrom = -1;     // style transfer: lighting source
	int m_intensity = 1;
	int m_paletteMode = 0;
	bool m_beat = true;
	float m_variation = 0.5f;
	float m_hue = 0.f;
	float m_density = 1.f;

	cocos2d::CCLabelBMFont* m_presetLabel = nullptr;
	cocos2d::CCLabelBMFont* m_presetInfo = nullptr;
	cocos2d::CCLabelBMFont* m_palLabel = nullptr;
	cocos2d::CCLabelBMFont* m_motifLabel = nullptr;
	cocos2d::CCLabelBMFont* m_lightLabel = nullptr;
	cocos2d::CCLabelBMFont* m_varLabel = nullptr;
	cocos2d::CCLabelBMFont* m_hueLabel = nullptr;
	cocos2d::CCLabelBMFont* m_densLabel = nullptr;
	cocos2d::CCLabelBMFont* m_sectionLabel = nullptr;
	ButtonSprite* m_intBtns[3] = {};
	ButtonSprite* m_palBtns[3] = {};
	ButtonSprite* m_beatBtn = nullptr;
	geode::TextInput* m_bpm = nullptr;
	geode::TextInput* m_offset = nullptr;
	geode::TextInput* m_seed = nullptr;
	geode::TextInput* m_name = nullptr;

	bool init(LevelEditorLayer* lel);
	void refresh();
	void onAction(cocos2d::CCObject* sender);
	void generate();
	void saveCustom();
	void loadSaved();
	void storeSaved();

	cocos2d::CCLabelBMFont* addLabel(char const* text, float x, float y, float scale, bool gold = false);
	ButtonSprite* addButton(char const* text, float x, float y, float width, int tag, float scale = .5f);
	void addArrows(float xLeft, float xRight, float y, int tagPrev, int tagNext);

public:
	static DecoratePopup* create(LevelEditorLayer* lel);
};

class SectionsPopup : public geode::Popup {
protected:
	static constexpr int ROWS = 5;
	LevelEditorLayer* m_lel = nullptr;
	struct Row {
		geode::TextInput* x0 = nullptr;
		cocos2d::CCLabelBMFont* preset = nullptr;
		cocos2d::CCLabelBMFont* intensity = nullptr;
		int presetIdx = -1; // -1 surprise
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
