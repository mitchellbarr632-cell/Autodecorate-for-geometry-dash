#include "DecoratePopup.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <cstdlib>

using namespace geode::prelude;

std::vector<ad::Section>& sharedSections() {
	static std::vector<ad::Section> s;
	return s;
}

namespace {

enum Tag {
	PresetPrev = 1, PresetNext, IntMin, IntBal, IntFull, PalPreset, PalMatch, PalBlend, BeatToggle,
	SeedDice, VarMinus, VarPlus, PalFromPrev, PalFromNext, MotifFromPrev, MotifFromNext,
	LightFromPrev, LightFromNext, HueMinus, HuePlus, DensMinus, DensPlus,
	Generate, SaveCustom, ReloadCustom, OpenFolder, OpenSections, RandomPreset, ResetTransfer,
	// sections popup
	SecPrevBase = 100, SecNextBase = 120, SecIntBase = 140, SecSplit2 = 160, SecSplit3, SecSplit4, SecSplit5, SecClear
};

int clampIdx(int i, int lo, int hi) {
	int n = hi - lo + 1;
	return lo + ((i - lo) % n + n) % n;
}

std::string nameOf(int idx) {
	auto const& all = ad::allPresets();
	if (idx < 0 || idx >= int(all.size())) return "-";
	return all[size_t(idx)].name;
}

// Vertical offset applied to everything placed in the popup currently being built
// (lets the main popup reserve room for the big button at the bottom).
float g_dy = 0.f;

void place(Popup* p, CCNode* n, float x, float y) {
	p->m_buttonMenu->addChildAtPosition(n, Anchor::BottomLeft, ccp(x, y + g_dy), false);
}

} // namespace

// =============================================================== main popup

DecoratePopup* DecoratePopup::create(LevelEditorLayer* lel) {
	auto* ret = new DecoratePopup();
	if (ret->init(lel)) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

CCLabelBMFont* DecoratePopup::addLabel(char const* text, float x, float y, float scale, bool gold) {
	auto* l = CCLabelBMFont::create(text, gold ? "goldFont.fnt" : "bigFont.fnt");
	l->setScale(scale);
	place(this, l, x, y);
	return l;
}

ButtonSprite* DecoratePopup::addButton(char const* text, float x, float y, float width, int tag, float scale) {
	auto* spr = ButtonSprite::create(text, int(width), true, "bigFont.fnt", "GJ_button_01.png", 30.f, scale);
	auto* btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecoratePopup::onAction));
	btn->setTag(tag);
	place(this, btn, x, y);
	return spr;
}

void DecoratePopup::addArrows(float xLeft, float xRight, float y, int tagPrev, int tagNext) {
	auto* l = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	l->setScale(.55f);
	auto* lb = CCMenuItemSpriteExtra::create(l, this, menu_selector(DecoratePopup::onAction));
	lb->setTag(tagPrev);
	place(this, lb, xLeft, y);

	auto* r = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	r->setScale(.55f);
	r->setFlipX(true);
	auto* rb = CCMenuItemSpriteExtra::create(r, this, menu_selector(DecoratePopup::onAction));
	rb->setTag(tagNext);
	place(this, rb, xRight, y);
}

bool DecoratePopup::init(LevelEditorLayer* lel) {
	if (!Popup::init(460.f, 372.f)) return false;
	m_lel = lel;
	g_dy = 42.f;
	this->setTitle("Auto Decorate");

	float W = 460.f, cx = W / 2.f;

	// --- preset picker
	addLabel("Preset", 40.f, 285.f, .45f, true);
	addArrows(95.f, 365.f, 285.f, PresetPrev, PresetNext);
	m_presetLabel = addLabel("", cx - 10.f, 289.f, .5f);
	m_presetInfo = addLabel("", cx - 10.f, 272.f, .3f);
	addButton("?", 410.f, 285.f, 30.f, RandomPreset, .5f);

	// --- intensity
	addLabel("Intensity", 40.f, 245.f, .45f, true);
	m_intBtns[0] = addButton("Minimal", 130.f, 245.f, 70.f, IntMin, .45f);
	m_intBtns[1] = addButton("Balanced", 210.f, 245.f, 80.f, IntBal, .45f);
	m_intBtns[2] = addButton("Full", 285.f, 245.f, 60.f, IntFull, .45f);

	// --- palette mode
	addLabel("Colors", 40.f, 213.f, .45f, true);
	m_palBtns[0] = addButton("Preset", 130.f, 213.f, 70.f, PalPreset, .45f);
	m_palBtns[1] = addButton("Match level", 225.f, 213.f, 100.f, PalMatch, .45f);
	m_palBtns[2] = addButton("Blend", 315.f, 213.f, 70.f, PalBlend, .45f);

	// --- beat sync
	addLabel("Beat sync", 40.f, 181.f, .45f, true);
	m_beatBtn = addButton("On", 115.f, 181.f, 44.f, BeatToggle, .45f);
	addLabel("BPM", 175.f, 181.f, .4f);
	m_bpm = TextInput::create(60.f, "120");
	m_bpm->setFilter(getCommonFilterAllowedChars(CommonFilter::UFloat));
	place(this, m_bpm, 225.f, 181.f);
	addLabel("Offset ms", 295.f, 181.f, .38f);
	m_offset = TextInput::create(60.f, "0");
	m_offset->setFilter(getCommonFilterAllowedChars(CommonFilter::Float));
	place(this, m_offset, 365.f, 181.f);

	// --- seed / variation
	addLabel("Seed", 40.f, 149.f, .45f, true);
	m_seed = TextInput::create(70.f, "0");
	m_seed->setFilter(getCommonFilterAllowedChars(CommonFilter::Int));
	place(this, m_seed, 105.f, 149.f);
	addButton("Dice", 170.f, 149.f, 44.f, SeedDice, .4f);
	addLabel("Variation", 245.f, 149.f, .4f, true);
	addArrows(300.f, 360.f, 149.f, VarMinus, VarPlus);
	m_varLabel = addLabel("", 330.f, 149.f, .4f);

	// --- style transfer
	addLabel("Style transfer (bend the chosen preset)", cx, 120.f, .38f, true);
	addLabel("Colors from", 55.f, 98.f, .36f);
	addArrows(135.f, 330.f, 98.f, PalFromPrev, PalFromNext);
	m_palLabel = addLabel("", 232.f, 98.f, .38f);
	addLabel("Shapes from", 55.f, 74.f, .36f);
	addArrows(135.f, 330.f, 74.f, MotifFromPrev, MotifFromNext);
	m_motifLabel = addLabel("", 232.f, 74.f, .38f);
	addLabel("Lighting from", 55.f, 50.f, .33f);
	addArrows(135.f, 330.f, 50.f, LightFromPrev, LightFromNext);
	m_lightLabel = addLabel("", 232.f, 50.f, .38f);

	addLabel("Hue", 372.f, 98.f, .36f);
	addArrows(398.f, 440.f, 98.f, HueMinus, HuePlus);
	m_hueLabel = addLabel("", 419.f, 98.f, .3f);
	addLabel("Dens.", 372.f, 74.f, .36f);
	addArrows(398.f, 440.f, 74.f, DensMinus, DensPlus);
	m_densLabel = addLabel("", 419.f, 74.f, .3f);
	addButton("Reset", 410.f, 50.f, 50.f, ResetTransfer, .35f);

	// --- bottom row
	addButton("Sections", 70.f, 18.f, 90.f, OpenSections, .45f);
	m_sectionLabel = addLabel("", 150.f, 18.f, .28f);
	m_sectionLabel->setAnchorPoint({0.f, .5f});
	addButton("Save preset", 285.f, 18.f, 90.f, SaveCustom, .4f);
	addButton("Reload", 350.f, 18.f, 50.f, ReloadCustom, .35f);
	addButton("Folder", 400.f, 18.f, 50.f, OpenFolder, .35f);
	// the main action sits below the bottom row, centred (g_dy brings y=-20 up to y=22)
	addButton("Decorate!", cx, -20.f, 150.f, Generate, .65f);

	g_dy = 0.f;
	this->loadSaved();
	this->refresh();
	return true;
}

void DecoratePopup::loadSaved() {
	auto* m = Mod::get();
	m_intensity = int(m->getSavedValue<int64_t>("ui-intensity", 1));
	m_paletteMode = int(m->getSavedValue<int64_t>("ui-palette", 0));
	m_beat = m->getSavedValue<bool>("ui-beat", true);
	m_variation = float(m->getSavedValue<double>("ui-variation", 0.5));
	m_bpm->setString(m->getSavedValue<std::string>("ui-bpm", ""));
	m_offset->setString(m->getSavedValue<std::string>("ui-offset", "0"));
	m_seed->setString(m->getSavedValue<std::string>("ui-seed", "0"));
}

void DecoratePopup::storeSaved() {
	auto* m = Mod::get();
	m->setSavedValue<int64_t>("ui-intensity", m_intensity);
	m->setSavedValue<int64_t>("ui-palette", m_paletteMode);
	m->setSavedValue<bool>("ui-beat", m_beat);
	m->setSavedValue<double>("ui-variation", double(m_variation));
	m->setSavedValue<std::string>("ui-bpm", m_bpm->getString());
	m->setSavedValue<std::string>("ui-offset", m_offset->getString());
	m->setSavedValue<std::string>("ui-seed", m_seed->getString());
}

void DecoratePopup::refresh() {
	auto const& all = ad::allPresets();
	if (m_preset < 0) {
		m_presetLabel->setString("Surprise me");
		m_presetInfo->setString(fmt::format("{} presets, picks one that fits this level", all.size()).c_str());
	} else {
		auto const& p = all[size_t(m_preset)];
		m_presetLabel->setString(p.name.c_str());
		m_presetInfo->setString(fmt::format("{} - {}/{}", p.category, m_preset + 1, all.size()).c_str());
	}
	m_presetLabel->limitLabelWidth(200.f, .5f, .2f);
	m_presetInfo->limitLabelWidth(220.f, .3f, .15f);

	for (int i = 0; i < 3; ++i) {
		m_intBtns[i]->updateBGImage(i == m_intensity ? "GJ_button_02.png" : "GJ_button_01.png");
		m_palBtns[i]->updateBGImage(i == m_paletteMode ? "GJ_button_02.png" : "GJ_button_01.png");
	}
	m_beatBtn->setString(m_beat ? "On" : "Off");
	m_beatBtn->updateBGImage(m_beat ? "GJ_button_02.png" : "GJ_button_06.png");

	auto set = [](CCLabelBMFont* l, std::string const& s, float w) {
		l->setString(s.c_str());
		l->limitLabelWidth(w, .38f, .15f);
	};
	set(m_palLabel, m_palFrom < 0 ? "(keep)" : nameOf(m_palFrom), 150.f);
	set(m_motifLabel, m_motifFrom < 0 ? "(keep)" : nameOf(m_motifFrom), 150.f);
	set(m_lightLabel, m_lightFrom < 0 ? "(keep)" : nameOf(m_lightFrom), 150.f);
	m_varLabel->setString(fmt::format("{}%", int(std::lround(m_variation * 100.f))).c_str());
	m_hueLabel->setString(fmt::format("{:+}", int(m_hue)).c_str());
	m_densLabel->setString(fmt::format("{}%", int(std::lround(m_density * 100.f))).c_str());

	auto const& secs = sharedSections();
	m_sectionLabel->setString(secs.empty() ? "whole level" : fmt::format("{} sections", secs.size()).c_str());
}

void DecoratePopup::onAction(CCObject* sender) {
	int tag = static_cast<CCNode*>(sender)->getTag();
	int n = int(ad::allPresets().size());
	switch (tag) {
		case PresetPrev: m_preset = clampIdx(m_preset - 1, -1, n - 1); break;
		case PresetNext: m_preset = clampIdx(m_preset + 1, -1, n - 1); break;
		case RandomPreset: m_preset = int(std::rand() % n); break;
		case IntMin: m_intensity = 0; break;
		case IntBal: m_intensity = 1; break;
		case IntFull: m_intensity = 2; break;
		case PalPreset: m_paletteMode = 0; break;
		case PalMatch: m_paletteMode = 1; break;
		case PalBlend: m_paletteMode = 2; break;
		case BeatToggle: m_beat = !m_beat; break;
		case SeedDice: m_seed->setString(std::to_string(std::rand() % 100000)); break;
		case VarMinus: m_variation = std::max(0.f, m_variation - .25f); break;
		case VarPlus: m_variation = std::min(1.f, m_variation + .25f); break;
		case PalFromPrev: m_palFrom = clampIdx(m_palFrom - 1, -1, n - 1); break;
		case PalFromNext: m_palFrom = clampIdx(m_palFrom + 1, -1, n - 1); break;
		case MotifFromPrev: m_motifFrom = clampIdx(m_motifFrom - 1, -1, n - 1); break;
		case MotifFromNext: m_motifFrom = clampIdx(m_motifFrom + 1, -1, n - 1); break;
		case LightFromPrev: m_lightFrom = clampIdx(m_lightFrom - 1, -1, n - 1); break;
		case LightFromNext: m_lightFrom = clampIdx(m_lightFrom + 1, -1, n - 1); break;
		case HueMinus: m_hue = std::max(-180.f, m_hue - 15.f); break;
		case HuePlus: m_hue = std::min(180.f, m_hue + 15.f); break;
		case DensMinus: m_density = std::max(.25f, m_density - .25f); break;
		case DensPlus: m_density = std::min(2.5f, m_density + .25f); break;
		case ResetTransfer: m_palFrom = m_motifFrom = m_lightFrom = -1; m_hue = 0.f; m_density = 1.f; break;
		case OpenSections: SectionsPopup::create(m_lel)->show(); break;
		case ReloadCustom: {
			ad::reloadCustomPresets();
			m_preset = std::min(m_preset, int(ad::allPresets().size()) - 1);
			Notification::create(fmt::format("{} presets loaded ({} custom)", ad::allPresets().size(),
				ad::allPresets().size() - ad::builtinCount()), NotificationIcon::Success)->show();
		} break;
		case OpenFolder: {
			auto dir = Mod::get()->getSaveDir() / "presets";
			(void)file::createDirectoryAll(dir);
			file::openFolder(dir);
		} break;
		case SaveCustom: this->saveCustom(); break;
		case Generate: this->generate(); return;
		default: break;
	}
	this->refresh();
}

void DecoratePopup::generate() {
	if (!m_lel) return;
	this->storeSaved();

	auto const& all = ad::allPresets();
	auto idOf = [&](int i) { return i < 0 ? std::string() : all[size_t(i)].id; };

	ad::Settings s;
	s.intensity = ad::Intensity(m_intensity);
	s.palette = ad::PaletteMode(m_paletteMode);
	s.seed = std::atoi(m_seed->getString().c_str());
	s.variation = m_variation;
	s.beatSync = m_beat;
	s.bpm = float(std::atof(m_bpm->getString().c_str()));
	s.offsetMs = float(std::atof(m_offset->getString().c_str()));
	s.globalMod.hue = m_hue;
	s.globalMod.density = m_density;
	s.globalMod.paletteFrom = idOf(m_palFrom);
	s.globalMod.motifFrom = idOf(m_motifFrom);
	s.globalMod.lightFrom = idOf(m_lightFrom);

	auto* mod = Mod::get();
	s.maxObjects = int(mod->getSettingValue<int64_t>("max-objects"));
	s.safetyMargin = int(mod->getSettingValue<int64_t>("safety-margin"));
	s.groupBase = int(mod->getSettingValue<int64_t>("group-base"));
	s.channelBase = int(mod->getSettingValue<int64_t>("channel-base"));

	s.sections = sharedSections();
	if (s.sections.empty()) {
		ad::Section whole;
		whole.presetId = idOf(m_preset);
		s.sections.push_back(whole);
	} else if (m_preset >= 0) {
		// a chosen preset fills any section left on "Surprise me"
		for (auto& sec : s.sections) if (sec.presetId.empty()) sec.presetId = idOf(m_preset);
	}

	if (s.beatSync && s.bpm <= 0.f) {
		Notification::create("No BPM set, using a steady default rhythm", NotificationIcon::Warning)->show();
	}

	auto report = ad::generate(m_lel, s);
	Notification::create(report.summary, report.ok ? NotificationIcon::Success : NotificationIcon::Error)->show();
	if (report.ok) this->onClose(nullptr);
}

void DecoratePopup::saveCustom() {
	auto const& all = ad::allPresets();
	if (m_preset < 0) {
		Notification::create("Pick a specific preset first", NotificationIcon::Warning)->show();
		return;
	}
	ad::StyleMod mod;
	mod.hue = m_hue;
	mod.density = m_density;
	if (m_palFrom >= 0) mod.paletteFrom = all[size_t(m_palFrom)].id;
	if (m_motifFrom >= 0) mod.motifFrom = all[size_t(m_motifFrom)].id;
	if (m_lightFrom >= 0) mod.lightFrom = all[size_t(m_lightFrom)].id;

	auto p = ad::styled(all[size_t(m_preset)], mod);
	p.id = all[size_t(m_preset)].id + "_custom_" + std::to_string(std::rand() % 10000);
	p.name = all[size_t(m_preset)].name + " (custom)";
	p.category = "Custom";

	std::string err;
	if (!ad::saveCustomPreset(p, err)) {
		Notification::create("Could not save: " + err, NotificationIcon::Error)->show();
		return;
	}
	ad::reloadCustomPresets();
	Notification::create("Saved \"" + p.name + "\" to your presets folder", NotificationIcon::Success)->show();
	this->refresh();
}

// =============================================================== sections popup

SectionsPopup* SectionsPopup::create(LevelEditorLayer* lel) {
	auto* ret = new SectionsPopup();
	if (ret->init(lel)) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

bool SectionsPopup::init(LevelEditorLayer* lel) {
	if (!Popup::init(440.f, 300.f)) return false;
	m_lel = lel;
	g_dy = 0.f;
	this->setTitle("Sections");

	auto addLbl = [&](char const* t, float x, float y, float sc, bool gold = false) {
		auto* l = CCLabelBMFont::create(t, gold ? "goldFont.fnt" : "bigFont.fnt");
		l->setScale(sc);
		place(this, l, x, y);
		return l;
	};
	auto addBtn = [&](char const* t, float x, float y, float w, int tag, float sc) {
		auto* spr = ButtonSprite::create(t, int(w), true, "bigFont.fnt", "GJ_button_01.png", 30.f, sc);
		auto* b = CCMenuItemSpriteExtra::create(spr, this, menu_selector(SectionsPopup::onAction));
		b->setTag(tag);
		place(this, b, x, y);
	};
	auto addArr = [&](float x, float y, bool right, int tag) {
		auto* s = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		s->setScale(.5f);
		s->setFlipX(right);
		auto* b = CCMenuItemSpriteExtra::create(s, this, menu_selector(SectionsPopup::onAction));
		b->setTag(tag);
		place(this, b, x, y);
	};

	addLbl("Give each part of the level its own preset. Start X is in editor units.", 220.f, 255.f, .3f);
	addLbl("Split evenly:", 60.f, 232.f, .35f, true);
	addBtn("2", 120.f, 232.f, 26.f, SecSplit2, .4f);
	addBtn("3", 150.f, 232.f, 26.f, SecSplit3, .4f);
	addBtn("4", 180.f, 232.f, 26.f, SecSplit4, .4f);
	addBtn("5", 210.f, 232.f, 26.f, SecSplit5, .4f);
	addBtn("Clear", 275.f, 232.f, 60.f, SecClear, .4f);

	addLbl("Start X", 55.f, 205.f, .33f);
	addLbl("Preset", 215.f, 205.f, .33f);
	addLbl("Intensity", 385.f, 205.f, .33f);

	auto& secs = sharedSections();
	auto const& all = ad::allPresets();
	for (int i = 0; i < ROWS; ++i) {
		float y = 178.f - float(i) * 34.f;
		auto& r = m_rows[i];
		r.x0 = TextInput::create(70.f, "-");
		r.x0->setFilter(getCommonFilterAllowedChars(CommonFilter::UFloat));
		place(this, r.x0, 55.f, y);
		addArr(110.f, y, false, SecPrevBase + i);
		r.preset = addLbl("", 215.f, y, .38f);
		addArr(320.f, y, true, SecNextBase + i);
		addBtn("Auto", 385.f, y, 60.f, SecIntBase + i, .38f);
		r.intensity = nullptr;

		if (i < int(secs.size())) {
			r.x0->setString(fmt::format("{}", int(secs[size_t(i)].x0)));
			r.intensityIdx = secs[size_t(i)].intensity;
			r.presetIdx = -1;
			for (size_t k = 0; k < all.size(); ++k) if (all[k].id == secs[size_t(i)].presetId) r.presetIdx = int(k);
		}
		this->refreshRow(i);
	}
	return true;
}

void SectionsPopup::refreshRow(int i) {
	auto& r = m_rows[i];
	r.preset->setString(r.presetIdx < 0 ? "Surprise me" : nameOf(r.presetIdx).c_str());
	r.preset->limitLabelWidth(150.f, .38f, .15f);
}

void SectionsPopup::onAction(CCObject* sender) {
	int tag = static_cast<CCNode*>(sender)->getTag();
	int n = int(ad::allPresets().size());

	if (tag >= SecPrevBase && tag < SecPrevBase + ROWS) {
		auto& r = m_rows[tag - SecPrevBase];
		r.presetIdx = clampIdx(r.presetIdx - 1, -1, n - 1);
		this->refreshRow(tag - SecPrevBase);
	} else if (tag >= SecNextBase && tag < SecNextBase + ROWS) {
		auto& r = m_rows[tag - SecNextBase];
		r.presetIdx = clampIdx(r.presetIdx + 1, -1, n - 1);
		this->refreshRow(tag - SecNextBase);
	} else if (tag >= SecIntBase && tag < SecIntBase + ROWS) {
		// cycle Auto -> Minimal -> Balanced -> Full
		auto& r = m_rows[tag - SecIntBase];
		r.intensityIdx = r.intensityIdx >= 2 ? -1 : r.intensityIdx + 1;
		char const* names[] = {"Auto", "Min", "Bal", "Full"};
		auto* btn = static_cast<CCMenuItemSpriteExtra*>(sender);
		if (auto* spr = typeinfo_cast<ButtonSprite*>(btn->getNormalImage())) spr->setString(names[r.intensityIdx + 1]);
	} else if (tag >= SecSplit2 && tag <= SecSplit5) {
		int parts = 2 + (tag - SecSplit2);
		float len = ad::levelLength(m_lel);
		for (int i = 0; i < ROWS; ++i) {
			if (i < parts) m_rows[i].x0->setString(fmt::format("{}", int(len * float(i) / float(parts))));
			else m_rows[i].x0->setString("");
		}
	} else if (tag == SecClear) {
		for (auto& r : m_rows) { r.x0->setString(""); r.presetIdx = -1; r.intensityIdx = -1; }
		for (int i = 0; i < ROWS; ++i) this->refreshRow(i);
	}
}

void SectionsPopup::commit() {
	auto const& all = ad::allPresets();
	auto& out = sharedSections();
	out.clear();
	for (auto& r : m_rows) {
		auto str = r.x0->getString();
		if (str.empty()) continue;
		ad::Section s;
		s.x0 = float(std::atof(str.c_str()));
		s.presetId = r.presetIdx < 0 ? std::string() : all[size_t(r.presetIdx)].id;
		s.intensity = r.intensityIdx;
		out.push_back(s);
	}
	std::sort(out.begin(), out.end(), [](auto const& a, auto const& b) { return a.x0 < b.x0; });
	// a single section starting at 0 with nothing special is the same as "whole level"
	if (out.size() == 1 && out[0].x0 <= 0.f && out[0].presetId.empty() && out[0].intensity < 0) out.clear();
}

void SectionsPopup::onClose(CCObject* sender) {
	this->commit();
	Popup::onClose(sender);
}
