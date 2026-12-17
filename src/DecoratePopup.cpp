#include "DecoratePopup.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace geode::prelude;

std::vector<ad::Section>& sharedSections() {
	static std::vector<ad::Section> s;
	return s;
}

std::function<void()>& sectionsChanged() {
	static std::function<void()> f;
	return f;
}

namespace {

enum Tag {
	PresetPrev = 1, PresetNext, RandomPreset, SurprisePreset,
	IntMin, IntBal, IntFull, PalOwn, PalMatch, PalBlend, RichNorm, RichRich, RichMax,
	SeedDice, VarMinus, VarPlus,
	PalFromPrev, PalFromNext, MotifFromPrev, MotifFromNext, LightFromPrev, LightFromNext,
	HueMinus, HuePlus, DensMinus, DensPlus, ResetTransfer, SaveCustom,
	BeatToggle, FollowToggle, OpenSections, ReloadCustom, OpenFolder,
	Generate,
	Tab0 = 40, Tab1, Tab2,
	// sections popup
	SecPrevBase = 100, SecNextBase = 120, SecIntBase = 140, SecSplit2 = 160, SecSplit3, SecSplit4, SecSplit5, SecClear
};

int wrapIdx(int i, int lo, int hi) {
	int n = hi - lo + 1;
	return lo + ((i - lo) % n + n) % n;
}

std::string nameOf(int idx) {
	auto const& all = ad::allPresets();
	if (idx < 0 || idx >= int(all.size())) return "-";
	return all[size_t(idx)].name;
}

void put(Popup* p, CCNode* n, float x, float y) {
	p->m_buttonMenu->addChildAtPosition(n, Anchor::BottomLeft, ccp(x, y), false);
}

ccColor4F c4(ad::RGB c, float a = 1.f) {
	return ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, a);
}

ccColor4F portalColor(ad::PortalKind k) {
	using K = ad::PortalKind;
	switch (k) {
		case K::Cube: return ccc4f(.30f, 1.f, .42f, 1.f);
		case K::Ship: return ccc4f(1.f, .29f, .82f, 1.f);
		case K::Ball: return ccc4f(1.f, .29f, .29f, 1.f);
		case K::Ufo: return ccc4f(1.f, .63f, .16f, 1.f);
		case K::Wave: return ccc4f(.16f, .91f, 1.f, 1.f);
		case K::Robot: return ccc4f(.75f, .75f, .75f, 1.f);
		case K::Spider: return ccc4f(.63f, .29f, 1.f, 1.f);
		case K::Swing: return ccc4f(1.f, .88f, .23f, 1.f);
		case K::GravUp:
		case K::GravDown: return ccc4f(.29f, .54f, 1.f, 1.f);
		case K::Speed: return ccc4f(1.f, 1.f, 1.f, .9f);
		default: return ccc4f(.6f, .6f, .6f, .6f);
	}
}

void fillRect(CCDrawNode* d, float x0, float y0, float x1, float y1, ccColor4F col) {
	if (x1 <= x0 || y1 <= y0) return;
	CCPoint v[4] = {ccp(x0, y0), ccp(x1, y0), ccp(x1, y1), ccp(x0, y1)};
	d->drawPolygon(v, 4, col, 0.f, ccc4f(0, 0, 0, 0));
}

} // namespace

// =============================================================== scene preview

ScenePreview* ScenePreview::create(float w, float h) {
	auto* ret = new ScenePreview();
	if (ret->init(w, h)) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

bool ScenePreview::init(float w, float h) {
	if (!CCNode::init()) return false;
	m_w = w;
	m_h = h;
	this->setContentSize({w, h});
	m_draw = CCDrawNode::create();
	this->addChild(m_draw);
	m_flash = CCLayerColor::create(ccc4(255, 255, 255, 0), w, h);
	this->addChild(m_flash, 1);
	this->scheduleUpdate();
	return true;
}

void ScenePreview::setScene(ad::PreviewScene const& s) {
	m_draw->clear();
	float sx = m_w / s.w, sy = m_h / s.h;
	fillRect(m_draw, 0, 0, m_w, m_h, c4(s.bg));

	auto drawPiece = [&](ad::PreviewPiece const& p, bool outline) {
		float hw = p.w * .5f, hh = p.h * .5f;
		float th = p.rot * 0.017453292f, cs = std::cos(th), sn = std::sin(th);
		float lx[4] = {-hw, hw, hw, -hw}, ly[4] = {-hh, -hh, hh, hh};
		CCPoint v[4];
		for (int i = 0; i < 4; ++i) {
			float rx = lx[i] * cs + ly[i] * sn;
			float ry = -lx[i] * sn + ly[i] * cs;
			v[i] = ccp(std::clamp((p.x + rx) * sx, 0.f, m_w), std::clamp((p.y + ry + 30.f) * sy, 0.f, m_h));
		}
		m_draw->drawPolygon(v, 4, c4(p.c, p.a), outline ? .5f : 0.f, outline ? ccc4f(0, 0, 0, .6f) : ccc4f(0, 0, 0, 0));
	};

	for (auto const& p : s.pieces) drawPiece(p, false);
	fillRect(m_draw, 0, 0, m_w, 30.f * sy, c4(s.ground)); // ground (y -30..0)
	for (auto const& p : s.mock) drawPiece(p, true);

	CCPoint frame[4] = {ccp(0, 0), ccp(m_w, 0), ccp(m_w, m_h), ccp(0, m_h)};
	m_draw->drawPolygon(frame, 4, ccc4f(0, 0, 0, 0), 1.f, ccc4f(1.f, 1.f, 1.f, .35f));
}

void ScenePreview::setBeat(float periodSecs, ad::RGB color, ad::Light light) {
	m_period = std::max(.15f, periodSecs);
	m_flash->setColor(ccc3(GLubyte(std::clamp(color.r, 0.f, 255.f)), GLubyte(std::clamp(color.g, 0.f, 255.f)), GLubyte(std::clamp(color.b, 0.f, 255.f))));
	m_smooth = light == ad::Light::Breathe || light == ad::Light::Wash;
	m_gain = light == ad::Light::Strobe ? .55f : .3f;
}

void ScenePreview::update(float dt) {
	m_t += dt;
	float phase = std::fmod(m_t, m_period) / m_period;
	float v = m_smooth ? .5f * (1.f - std::cos(6.2831853f * phase)) : std::pow(1.f - phase, 3.f);
	m_flash->setOpacity(GLubyte(255.f * std::clamp(v * m_gain, 0.f, 1.f)));
}

// =============================================================== level map strip

MapStrip* MapStrip::create(float w, float h) {
	auto* ret = new MapStrip();
	if (ret->init(w, h)) {
		ret->autorelease();
		return ret;
	}
	delete ret;
	return nullptr;
}

bool MapStrip::init(float w, float h) {
	if (!CCNode::init()) return false;
	m_w = w;
	m_h = h;
	this->setContentSize({w, h});
	m_draw = CCDrawNode::create();
	this->addChild(m_draw);
	return true;
}

void MapStrip::set(ad::LevelMap const& m, std::vector<float> const& cuts) {
	using K = ad::PortalKind;
	m_draw->clear();
	fillRect(m_draw, 0, 0, m_w, m_h, ccc4f(.04f, .04f, .09f, 1.f));
	float sx = m_w / std::max(1.f, m.length);

	// path height (the band the gameplay occupies)
	for (size_t i = 0; i < m.lo.size(); ++i) {
		float x0 = float(i) * m.window * sx;
		if (x0 >= m_w) break;
		float x1 = std::min(m_w, x0 + m.window * sx);
		float yl = std::clamp(m.lo[i] / 450.f, 0.f, 1.f) * (m_h - 6.f) + 3.f;
		float yh = std::clamp(m.hi[i] / 450.f, 0.f, 1.f) * (m_h - 6.f) + 3.f;
		fillRect(m_draw, x0, yl - 1.f, x1, std::max(yh, yl + 2.f), ccc4f(.35f, .5f, .8f, .8f));
	}

	for (auto const& p : m.portals) {
		float x = std::clamp(p.x * sx, 0.f, m_w - 1.5f);
		float y0 = 0.f, y1 = m_h;
		if (p.kind == K::Speed) { y0 = m_h - 6.f; }
		else if (p.kind == K::GravUp || p.kind == K::GravDown) { y1 = 6.f; }
		else if (p.kind > K::Swing) { y0 = m_h * .4f; y1 = m_h * .6f; }
		fillRect(m_draw, x, y0, x + 1.5f, y1, portalColor(p.kind));
	}

	for (float cut : cuts) {
		float x = std::clamp(cut * sx, 0.f, m_w - 1.f);
		fillRect(m_draw, x, 0, x + 1.f, m_h, ccc4f(1.f, 1.f, 1.f, .9f));
	}

	CCPoint frame[4] = {ccp(0, 0), ccp(m_w, 0), ccp(m_w, m_h), ccp(0, m_h)};
	m_draw->drawPolygon(frame, 4, ccc4f(0, 0, 0, 0), 1.f, ccc4f(1.f, 1.f, 1.f, .3f));
}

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

DecoratePopup::~DecoratePopup() {
	sectionsChanged() = nullptr;
}

void DecoratePopup::reg(CCNode* n) {
	if (m_cur >= 0) m_pageNodes[m_cur].push_back(n);
}

CCLabelBMFont* DecoratePopup::addLabel(char const* text, float x, float y, float scale, bool gold, bool left) {
	auto* l = CCLabelBMFont::create(text, gold ? "goldFont.fnt" : "bigFont.fnt");
	l->setScale(scale);
	if (left) l->setAnchorPoint({0.f, .5f});
	put(this, l, x, y);
	reg(l);
	return l;
}

ButtonSprite* DecoratePopup::addButton(char const* text, float x, float y, float width, int tag, float scale) {
	auto* spr = ButtonSprite::create(text, int(width), true, "bigFont.fnt", "GJ_button_01.png", 30.f, scale);
	auto* btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecoratePopup::onAction));
	btn->setTag(tag);
	put(this, btn, x, y);
	reg(btn);
	return spr;
}

void DecoratePopup::addArrows(float xLeft, float xRight, float y, int tagPrev, int tagNext) {
	auto* l = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	l->setScale(.45f);
	auto* lb = CCMenuItemSpriteExtra::create(l, this, menu_selector(DecoratePopup::onAction));
	lb->setTag(tagPrev);
	put(this, lb, xLeft, y);
	reg(lb);

	auto* r = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	r->setScale(.45f);
	r->setFlipX(true);
	auto* rb = CCMenuItemSpriteExtra::create(r, this, menu_selector(DecoratePopup::onAction));
	rb->setTag(tagNext);
	put(this, rb, xRight, y);
	reg(rb);
}

TextInput* DecoratePopup::addInput(float x, float y, float width, char const* placeholder, CommonFilter filter) {
	auto* in = TextInput::create(width, placeholder);
	in->setFilter(getCommonFilterAllowedChars(filter));
	put(this, in, x, y);
	if (m_cur >= 0) m_pageInputs[m_cur].push_back(in);
	return in;
}

bool DecoratePopup::init(LevelEditorLayer* lel) {
	// compact popup: 380 x 264 fits comfortably inside GD's 320-unit-high screen
	if (!Popup::init(380.f, 264.f)) return false;
	m_lel = lel;
	this->setTitle("Auto Decorate", "goldFont.fnt", .6f, 14.f);

	m_map = ad::mapLevel(lel);
	m_surprise = int(std::rand() % int(ad::allPresets().size()));

	// ---------------- left column: preview, level map, preset picker
	m_preview = ScenePreview::create(170.f, 102.f);
	m_mainLayer->addChildAtPosition(m_preview, Anchor::BottomLeft, ccp(14.f, 124.f), false);
	m_mapStrip = MapStrip::create(170.f, 22.f);
	m_mainLayer->addChildAtPosition(m_mapStrip, Anchor::BottomLeft, ccp(14.f, 98.f), false);
	m_mapInfo = addLabel("", 99.f, 90.f, .24f);

	addArrows(24.f, 174.f, 70.f, PresetPrev, PresetNext);
	m_presetLabel = addLabel("", 99.f, 73.f, .45f);
	m_presetInfo = addLabel("", 99.f, 58.f, .26f);
	addButton("Random", 56.f, 40.f, 60.f, RandomPreset, .34f);
	addButton("Surprise me", 142.f, 40.f, 80.f, SurprisePreset, .34f);

	// ---------------- tabs
	m_tabBtns[0] = addButton("Basics", 232.f, 234.f, 52.f, Tab0, .36f);
	m_tabBtns[1] = addButton("Style", 288.f, 234.f, 52.f, Tab1, .36f);
	m_tabBtns[2] = addButton("Sync", 344.f, 234.f, 52.f, Tab2, .36f);

	// ---------------- page 0: basics
	m_cur = 0;
	addLabel("Intensity", 210.f, 212.f, .3f, true, true);
	m_intBtns[0] = addButton("Minimal", 238.f, 198.f, 48.f, IntMin, .32f);
	m_intBtns[1] = addButton("Balanced", 290.f, 198.f, 48.f, IntBal, .32f);
	m_intBtns[2] = addButton("Full", 342.f, 198.f, 48.f, IntFull, .32f);

	addLabel("Colors", 210.f, 178.f, .3f, true, true);
	m_palBtns[0] = addButton("Preset's own", 238.f, 164.f, 48.f, PalOwn, .28f);
	m_palBtns[1] = addButton("Match level", 290.f, 164.f, 48.f, PalMatch, .28f);
	m_palBtns[2] = addButton("Blend", 342.f, 164.f, 48.f, PalBlend, .3f);

	addLabel("Background detail", 210.f, 144.f, .3f, true, true);
	m_richBtns[0] = addButton("Normal", 238.f, 130.f, 48.f, RichNorm, .32f);
	m_richBtns[1] = addButton("Rich", 290.f, 130.f, 48.f, RichRich, .32f);
	m_richBtns[2] = addButton("Max", 342.f, 130.f, 48.f, RichMax, .32f);

	addLabel("Seed", 210.f, 110.f, .3f, true, true);
	m_seed = addInput(240.f, 96.f, 58.f, "0", CommonFilter::Int);
	addButton("Dice", 292.f, 96.f, 36.f, SeedDice, .32f);

	addLabel("Variation", 210.f, 76.f, .3f, true, true);
	addArrows(244.f, 336.f, 62.f, VarMinus, VarPlus);
	m_varLabel = addLabel("", 290.f, 62.f, .34f);

	// ---------------- page 1: style transfer
	m_cur = 1;
	auto row = [&](char const* title, float y, int tagPrev, int tagNext) {
		addLabel(title, 210.f, y + 14.f, .3f, true, true);
		addArrows(222.f, 358.f, y, tagPrev, tagNext);
		return addLabel("", 290.f, y, .34f);
	};
	m_palLabel = row("Colors from", 198.f, PalFromPrev, PalFromNext);
	m_motifLabel = row("Shapes and motion from", 164.f, MotifFromPrev, MotifFromNext);
	m_lightLabel = row("Lighting from", 130.f, LightFromPrev, LightFromNext);

	addLabel("Hue shift", 210.f, 110.f, .3f, true, true);
	addArrows(222.f, 262.f, 96.f, HueMinus, HuePlus);
	m_hueLabel = addLabel("", 242.f, 96.f, .3f);
	addLabel("Density", 290.f, 110.f, .3f, true, true);
	addArrows(302.f, 358.f, 96.f, DensMinus, DensPlus);
	m_densLabel = addLabel("", 330.f, 96.f, .3f);

	addButton("Reset", 240.f, 62.f, 56.f, ResetTransfer, .34f);
	addButton("Save as preset", 318.f, 62.f, 92.f, SaveCustom, .34f);

	// ---------------- page 2: sync and following the level
	m_cur = 2;
	addLabel("Beat sync", 210.f, 212.f, .3f, true, true);
	m_beatBtn = addButton("On", 232.f, 198.f, 36.f, BeatToggle, .34f);
	addLabel("BPM", 270.f, 198.f, .3f, false, true);
	m_bpm = addInput(326.f, 198.f, 56.f, "120", CommonFilter::UFloat);

	addLabel("Offset (ms)", 210.f, 178.f, .3f, true, true);
	m_offset = addInput(240.f, 164.f, 60.f, "0", CommonFilter::Float);

	addLabel("Follow portals and path height", 210.f, 144.f, .3f, true, true);
	m_followBtn = addButton("On", 232.f, 130.f, 36.f, FollowToggle, .34f);

	addLabel("Sections", 210.f, 110.f, .3f, true, true);
	addButton("Edit sections", 256.f, 96.f, 84.f, OpenSections, .34f);
	m_sectionLabel = addLabel("", 306.f, 96.f, .26f, false, true);

	addLabel("Custom presets", 210.f, 76.f, .3f, true, true);
	addButton("Reload", 240.f, 62.f, 52.f, ReloadCustom, .32f);
	addButton("Open folder", 308.f, 62.f, 76.f, OpenFolder, .32f);

	m_cur = -1;

	// ---------------- main action
	addButton("Decorate!", 190.f, 15.f, 128.f, Generate, .55f);

	// the preview reacts to these
	m_seed->setCallback([this](std::string const&) { this->rebuildPreview(); });
	m_bpm->setCallback([this](std::string const&) { this->rebuildPreview(); });

	sectionsChanged() = [this] { this->refresh(); };

	this->loadSaved();
	this->showPage(0);
	this->refresh();
	return true;
}

void DecoratePopup::showPage(int page) {
	m_page = page;
	for (int p = 0; p < 3; ++p) {
		bool vis = p == page;
		for (auto* n : m_pageNodes[p]) n->setVisible(vis);
		for (auto* in : m_pageInputs[p]) {
			in->setVisible(vis);
			in->setEnabled(vis);
		}
		m_tabBtns[p]->updateBGImage(vis ? "GJ_button_02.png" : "GJ_button_01.png");
	}
}

void DecoratePopup::loadSaved() {
	auto* m = Mod::get();
	m_intensity = int(m->getSavedValue<int64_t>("ui-intensity", 1));
	m_paletteMode = int(m->getSavedValue<int64_t>("ui-palette", 0));
	m_richness = int(m->getSavedValue<int64_t>("ui-richness", 1));
	m_beat = m->getSavedValue<bool>("ui-beat", true);
	m_follow = m->getSavedValue<bool>("ui-follow", true);
	m_variation = float(m->getSavedValue<double>("ui-variation", 0.5));
	m_bpm->setString(m->getSavedValue<std::string>("ui-bpm", ""));
	m_offset->setString(m->getSavedValue<std::string>("ui-offset", "0"));
	m_seed->setString(m->getSavedValue<std::string>("ui-seed", "0"));
	m_intensity = std::clamp(m_intensity, 0, 2);
	m_paletteMode = std::clamp(m_paletteMode, 0, 2);
	m_richness = std::clamp(m_richness, 0, 2);
}

void DecoratePopup::storeSaved() {
	auto* m = Mod::get();
	m->setSavedValue<int64_t>("ui-intensity", m_intensity);
	m->setSavedValue<int64_t>("ui-palette", m_paletteMode);
	m->setSavedValue<int64_t>("ui-richness", m_richness);
	m->setSavedValue<bool>("ui-beat", m_beat);
	m->setSavedValue<bool>("ui-follow", m_follow);
	m->setSavedValue<double>("ui-variation", double(m_variation));
	m->setSavedValue<std::string>("ui-bpm", m_bpm->getString());
	m->setSavedValue<std::string>("ui-offset", m_offset->getString());
	m->setSavedValue<std::string>("ui-seed", m_seed->getString());
}

std::string DecoratePopup::mapSummary() const {
	using K = ad::PortalKind;
	int c[16] = {};
	for (auto const& p : m_map.portals) c[int(p.kind)]++;
	std::string s;
	auto add = [&](char const* n, int v) {
		if (v <= 0) return;
		if (!s.empty()) s += ", ";
		s += fmt::format("{} {}", v, n);
	};
	add("ship", c[int(K::Ship)]);
	add("ufo", c[int(K::Ufo)]);
	add("wave", c[int(K::Wave)]);
	add("ball", c[int(K::Ball)]);
	add("robot", c[int(K::Robot)]);
	add("spider", c[int(K::Spider)]);
	add("swing", c[int(K::Swing)]);
	add("speed", c[int(K::Speed)]);
	add("gravity", c[int(K::GravUp)] + c[int(K::GravDown)]);
	return s.empty() ? "no portals found" : s;
}

void DecoratePopup::rebuildPreview() {
	auto const& all = ad::allPresets();
	int idx = m_preset >= 0 ? m_preset : m_surprise;
	if (idx < 0 || idx >= int(all.size())) idx = 0;
	auto idOf = [&](int i) { return i < 0 ? std::string() : all[size_t(i)].id; };

	ad::StyleMod mod;
	mod.hue = m_hue;
	mod.density = m_density;
	mod.paletteFrom = idOf(m_palFrom);
	mod.motifFrom = idOf(m_motifFrom);
	mod.lightFrom = idOf(m_lightFrom);

	ad::Preset p = ad::styled(all[size_t(idx)], mod);
	ad::adaptPreview(p, m_map, ad::PaletteMode(m_paletteMode));

	int seed = std::atoi(m_seed->getString().c_str());
	m_preview->setScene(ad::previewPreset(p, m_intensity, m_richness, seed, m_variation));

	float bpm = float(std::atof(m_bpm->getString().c_str()));
	if (bpm < 40.f) bpm = 120.f;
	m_preview->setBeat(60.f / bpm * float(std::max(1, p.lightEvery)), p.palette[4], p.light);
}

void DecoratePopup::refresh() {
	auto const& all = ad::allPresets();
	if (m_preset < 0) {
		m_presetLabel->setString("Surprise me");
		m_presetInfo->setString(fmt::format("preview: {}", nameOf(m_surprise)).c_str());
	} else {
		auto const& p = all[size_t(m_preset)];
		m_presetLabel->setString(p.name.c_str());
		m_presetInfo->setString(fmt::format("{}  {}/{}", p.category, m_preset + 1, all.size()).c_str());
	}
	m_presetLabel->limitLabelWidth(120.f, .45f, .2f);
	m_presetInfo->limitLabelWidth(150.f, .26f, .12f);

	m_mapInfo->setString(this->mapSummary().c_str());
	m_mapInfo->limitLabelWidth(168.f, .24f, .1f);

	for (int i = 0; i < 3; ++i) {
		m_intBtns[i]->updateBGImage(i == m_intensity ? "GJ_button_02.png" : "GJ_button_01.png");
		m_palBtns[i]->updateBGImage(i == m_paletteMode ? "GJ_button_02.png" : "GJ_button_01.png");
		m_richBtns[i]->updateBGImage(i == m_richness ? "GJ_button_02.png" : "GJ_button_01.png");
	}
	m_beatBtn->setString(m_beat ? "On" : "Off");
	m_beatBtn->updateBGImage(m_beat ? "GJ_button_02.png" : "GJ_button_06.png");
	m_followBtn->setString(m_follow ? "On" : "Off");
	m_followBtn->updateBGImage(m_follow ? "GJ_button_02.png" : "GJ_button_06.png");

	auto set = [](CCLabelBMFont* l, std::string const& s, float w) {
		l->setString(s.c_str());
		l->limitLabelWidth(w, .34f, .12f);
	};
	set(m_palLabel, m_palFrom < 0 ? "(keep)" : nameOf(m_palFrom), 100.f);
	set(m_motifLabel, m_motifFrom < 0 ? "(keep)" : nameOf(m_motifFrom), 100.f);
	set(m_lightLabel, m_lightFrom < 0 ? "(keep)" : nameOf(m_lightFrom), 100.f);
	m_varLabel->setString(fmt::format("{}%", int(std::lround(m_variation * 100.f))).c_str());
	m_hueLabel->setString(fmt::format("{:+}", int(m_hue)).c_str());
	m_densLabel->setString(fmt::format("{}%", int(std::lround(m_density * 100.f))).c_str());

	auto const& secs = sharedSections();
	m_sectionLabel->setString(secs.empty() ? "whole level" : fmt::format("{} sections", secs.size()).c_str());

	std::vector<float> cuts;
	for (auto const& s : secs) if (s.x0 > 0.f) cuts.push_back(s.x0);
	m_mapStrip->set(m_map, cuts);

	this->rebuildPreview();
}

void DecoratePopup::onAction(CCObject* sender) {
	int tag = static_cast<CCNode*>(sender)->getTag();
	int n = int(ad::allPresets().size());

	if (tag >= Tab0 && tag <= Tab2) {
		this->showPage(tag - Tab0);
		return;
	}

	switch (tag) {
		case PresetPrev: m_preset = wrapIdx(m_preset - 1, -1, n - 1); break;
		case PresetNext: m_preset = wrapIdx(m_preset + 1, -1, n - 1); break;
		case RandomPreset: m_preset = int(std::rand() % n); break;
		case SurprisePreset: m_preset = -1; m_surprise = int(std::rand() % n); break;
		case IntMin: m_intensity = 0; break;
		case IntBal: m_intensity = 1; break;
		case IntFull: m_intensity = 2; break;
		case PalOwn: m_paletteMode = 0; break;
		case PalMatch: m_paletteMode = 1; break;
		case PalBlend: m_paletteMode = 2; break;
		case RichNorm: m_richness = 0; break;
		case RichRich: m_richness = 1; break;
		case RichMax: m_richness = 2; break;
		case BeatToggle: m_beat = !m_beat; break;
		case FollowToggle: m_follow = !m_follow; break;
		case SeedDice: m_seed->setString(std::to_string(std::rand() % 100000)); break;
		case VarMinus: m_variation = std::max(0.f, m_variation - .25f); break;
		case VarPlus: m_variation = std::min(1.f, m_variation + .25f); break;
		case PalFromPrev: m_palFrom = wrapIdx(m_palFrom - 1, -1, n - 1); break;
		case PalFromNext: m_palFrom = wrapIdx(m_palFrom + 1, -1, n - 1); break;
		case MotifFromPrev: m_motifFrom = wrapIdx(m_motifFrom - 1, -1, n - 1); break;
		case MotifFromNext: m_motifFrom = wrapIdx(m_motifFrom + 1, -1, n - 1); break;
		case LightFromPrev: m_lightFrom = wrapIdx(m_lightFrom - 1, -1, n - 1); break;
		case LightFromNext: m_lightFrom = wrapIdx(m_lightFrom + 1, -1, n - 1); break;
		case HueMinus: m_hue = std::max(-180.f, m_hue - 15.f); break;
		case HuePlus: m_hue = std::min(180.f, m_hue + 15.f); break;
		case DensMinus: m_density = std::max(.25f, m_density - .25f); break;
		case DensPlus: m_density = std::min(2.5f, m_density + .25f); break;
		case ResetTransfer: m_palFrom = m_motifFrom = m_lightFrom = -1; m_hue = 0.f; m_density = 1.f; break;
		case OpenSections: SectionsPopup::create(m_lel)->show(); return;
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
		} return;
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
	s.richness = m_richness;
	s.followPortals = m_follow;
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
	if (!Popup::init(380.f, 250.f)) return false;
	m_lel = lel;
	this->setTitle("Sections", "goldFont.fnt", .6f, 14.f);

	auto addLbl = [&](char const* t, float x, float y, float sc, bool gold = false) {
		auto* l = CCLabelBMFont::create(t, gold ? "goldFont.fnt" : "bigFont.fnt");
		l->setScale(sc);
		put(this, l, x, y);
		return l;
	};
	auto addBtn = [&](char const* t, float x, float y, float w, int tag, float sc) {
		auto* spr = ButtonSprite::create(t, int(w), true, "bigFont.fnt", "GJ_button_01.png", 30.f, sc);
		auto* b = CCMenuItemSpriteExtra::create(spr, this, menu_selector(SectionsPopup::onAction));
		b->setTag(tag);
		put(this, b, x, y);
		return spr;
	};
	auto addArr = [&](float x, float y, bool right, int tag) {
		auto* s = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		s->setScale(.4f);
		s->setFlipX(right);
		auto* b = CCMenuItemSpriteExtra::create(s, this, menu_selector(SectionsPopup::onAction));
		b->setTag(tag);
		put(this, b, x, y);
	};

	addLbl("Give each part of the level its own preset. Start X is in editor units.", 190.f, 212.f, .26f);
	addLbl("Split evenly:", 52.f, 192.f, .3f, true);
	addBtn("2", 112.f, 192.f, 24.f, SecSplit2, .34f);
	addBtn("3", 140.f, 192.f, 24.f, SecSplit3, .34f);
	addBtn("4", 168.f, 192.f, 24.f, SecSplit4, .34f);
	addBtn("5", 196.f, 192.f, 24.f, SecSplit5, .34f);
	addBtn("Clear", 252.f, 192.f, 52.f, SecClear, .34f);

	addLbl("Start X", 52.f, 172.f, .28f);
	addLbl("Preset", 178.f, 172.f, .28f);
	addLbl("Intensity", 322.f, 172.f, .28f);

	auto& secs = sharedSections();
	auto const& all = ad::allPresets();
	char const* intNames[] = {"Auto", "Min", "Bal", "Full"};
	for (int i = 0; i < ROWS; ++i) {
		float y = 150.f - float(i) * 28.f;
		auto& r = m_rows[i];
		r.x0 = TextInput::create(60.f, "-");
		r.x0->setFilter(getCommonFilterAllowedChars(CommonFilter::UFloat));
		put(this, r.x0, 52.f, y);
		addArr(104.f, y, false, SecPrevBase + i);
		r.preset = addLbl("", 178.f, y, .34f);
		addArr(252.f, y, true, SecNextBase + i);

		if (i < int(secs.size())) {
			r.x0->setString(fmt::format("{}", int(secs[size_t(i)].x0)));
			r.intensityIdx = secs[size_t(i)].intensity;
			for (size_t k = 0; k < all.size(); ++k) if (all[k].id == secs[size_t(i)].presetId) r.presetIdx = int(k);
		}
		r.intensity = addBtn(intNames[r.intensityIdx + 1], 322.f, y, 52.f, SecIntBase + i, .32f);
		this->refreshRow(i);
	}
	return true;
}

void SectionsPopup::refreshRow(int i) {
	auto& r = m_rows[i];
	r.preset->setString(r.presetIdx < 0 ? "Surprise me" : nameOf(r.presetIdx).c_str());
	r.preset->limitLabelWidth(120.f, .34f, .12f);
}

void SectionsPopup::onAction(CCObject* sender) {
	int tag = static_cast<CCNode*>(sender)->getTag();
	int n = int(ad::allPresets().size());

	if (tag >= SecPrevBase && tag < SecPrevBase + ROWS) {
		auto& r = m_rows[tag - SecPrevBase];
		r.presetIdx = wrapIdx(r.presetIdx - 1, -1, n - 1);
		this->refreshRow(tag - SecPrevBase);
	} else if (tag >= SecNextBase && tag < SecNextBase + ROWS) {
		auto& r = m_rows[tag - SecNextBase];
		r.presetIdx = wrapIdx(r.presetIdx + 1, -1, n - 1);
		this->refreshRow(tag - SecNextBase);
	} else if (tag >= SecIntBase && tag < SecIntBase + ROWS) {
		// cycle Auto -> Min -> Bal -> Full
		auto& r = m_rows[tag - SecIntBase];
		r.intensityIdx = r.intensityIdx >= 2 ? -1 : r.intensityIdx + 1;
		char const* names[] = {"Auto", "Min", "Bal", "Full"};
		r.intensity->setString(names[r.intensityIdx + 1]);
	} else if (tag >= SecSplit2 && tag <= SecSplit5) {
		int parts = 2 + (tag - SecSplit2);
		float len = ad::levelLength(m_lel);
		for (int i = 0; i < ROWS; ++i) {
			if (i < parts) m_rows[i].x0->setString(fmt::format("{}", int(len * float(i) / float(parts))));
			else m_rows[i].x0->setString("");
		}
	} else if (tag == SecClear) {
		for (auto& r : m_rows) {
			r.x0->setString("");
			r.presetIdx = -1;
			r.intensityIdx = -1;
			r.intensity->setString("Auto");
		}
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
	if (sectionsChanged()) sectionsChanged()();
}

void SectionsPopup::onClose(CCObject* sender) {
	this->commit();
	Popup::onClose(sender);
}
