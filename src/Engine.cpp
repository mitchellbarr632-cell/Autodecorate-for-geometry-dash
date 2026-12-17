#include "Engine.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <bitset>
#include <cctype>
#include <cmath>
#include <map>
#include <optional>
#include <unordered_map>
#include <unordered_set>

using namespace geode::prelude;

namespace ad {
namespace {

constexpr float U = 30.f; // one block in editor units

// ---------------------------------------------------------------- RNG / hashing

struct Rng {
	uint64_t s;
	explicit Rng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) {}
	uint64_t next() {
		s += 0x9E3779B97F4A7C15ull;
		uint64_t z = s;
		z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
		z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
		return z ^ (z >> 31);
	}
	float uni() { return float(next() >> 40) / float(1 << 24); }
	float range(float a, float b) { return a + (b - a) * uni(); }
	int irange(int a, int b) { return a + int(next() % uint64_t(b - a + 1)); }
	bool chance(float p) { return uni() < p; }
};

uint64_t hashStr(std::string const& s) {
	uint64_t h = 1469598103934665603ull;
	for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; }
	return h;
}

// ---------------------------------------------------------------- colour helpers

struct HSV { float h, s, v; }; // h 0..360, s/v 0..1

HSV toHSV(RGB c) {
	float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
	float mx = std::max({r, g, b}), mn = std::min({r, g, b}), d = mx - mn;
	float h = 0.f;
	if (d > 1e-5f) {
		if (mx == r) h = 60.f * std::fmod((g - b) / d, 6.f);
		else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
		else h = 60.f * ((r - g) / d + 4.f);
		if (h < 0) h += 360.f;
	}
	return {h, mx <= 0.f ? 0.f : d / mx, mx};
}

RGB fromHSV(HSV c) {
	float h = std::fmod(std::fmod(c.h, 360.f) + 360.f, 360.f);
	float s = std::clamp(c.s, 0.f, 1.f), v = std::clamp(c.v, 0.f, 1.f);
	float ch = v * s, x = ch * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f)), m = v - ch;
	float r = 0, g = 0, b = 0;
	if (h < 60) { r = ch; g = x; }
	else if (h < 120) { r = x; g = ch; }
	else if (h < 180) { g = ch; b = x; }
	else if (h < 240) { g = x; b = ch; }
	else if (h < 300) { r = x; b = ch; }
	else { r = ch; b = x; }
	return {(r + m) * 255.f, (g + m) * 255.f, (b + m) * 255.f};
}

RGB mix(RGB a, RGB b, float t) {
	return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

RGB tweak(RGB c, float hue, float sat, float val) {
	auto h = toHSV(c);
	h.h += hue; h.s *= sat; h.v *= val;
	return fromHSV(h);
}

int ci(float v) { return int(std::lround(std::clamp(v, 0.f, 255.f))); }

// ---------------------------------------------------------------- enum names (for custom preset JSON)

constexpr char const* kMotif[] = {"Stars", "Orbs", "Rain", "Snow", "Embers", "Vines", "Pillars", "Skyline", "Waves", "Rings",
	"Shards", "Grid", "Bars", "Bubbles", "Leaves", "Gears", "Crystals", "Bolts", "Dunes", "Mist", "Spirals", "Pixels", "Hexes", "Beams", "Mountains", "Clouds", "Trees", "Lanterns", "Constellations"};
constexpr char const* kLight[] = {"Pulse", "Strobe", "Breathe", "Chase", "Offbeat", "Accent", "Wash", "Flicker"};
constexpr char const* kMotion[] = {"Static", "Parallax", "Bob", "Fall", "Rise"};
constexpr char const* kBand[] = {"Top", "Back", "Floor", "Full", "Mid"};

template <size_t N>
int indexOf(char const* const (&arr)[N], std::string const& s) {
	for (size_t i = 0; i < N; ++i) if (s == arr[i]) return int(i);
	return -1;
}

// ---------------------------------------------------------------- preset registry

std::vector<Preset>& customStore() { static std::vector<Preset> v; return v; }
std::vector<Preset>& mergedStore() { static std::vector<Preset> v; return v; }
bool g_loaded = false;

std::string hexStr(RGB c) { return fmt::format("#{:02x}{:02x}{:02x}", ci(c.r), ci(c.g), ci(c.b)); }

bool parseHex(std::string s, RGB& out) {
	if (!s.empty() && s[0] == '#') s.erase(0, 1);
	if (s.size() != 6) return false;
	for (char c : s) if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
	out = hex(uint32_t(std::stoul(s, nullptr, 16)));
	return true;
}

std::optional<Preset> presetFromJson(matjson::Value const& j) {
	if (!j.isObject()) return std::nullopt;
	Preset p;
	p.id = j["id"].asString().unwrapOr("");
	p.name = j["name"].asString().unwrapOr(p.id);
	p.category = j["category"].asString().unwrapOr("Custom");
	if (p.id.empty()) return std::nullopt;
	auto pal = j["palette"].asArray();
	if (!pal || pal.unwrap().size() != 5) return std::nullopt;
	for (size_t i = 0; i < 5; ++i) {
		RGB c;
		if (!parseHex(pal.unwrap()[i].asString().unwrapOr(""), c)) return std::nullopt;
		p.palette[i] = c;
	}
	int li = indexOf(kLight, j["light"].asString().unwrapOr("Pulse"));
	p.light = Light(li < 0 ? 0 : li);
	p.lightEvery = std::clamp(int(j["lightEvery"].asInt().unwrapOr(1)), 1, 16);
	p.shake = j["shake"].asBool().unwrapOr(false);
	p.darkBg = j["darkBg"].asBool().unwrapOr(true);
	auto layers = j["layers"].asArray();
	if (!layers) return std::nullopt;
	for (auto const& lj : layers.unwrap()) {
		Layer l;
		int m = indexOf(kMotif, lj["motif"].asString().unwrapOr(""));
		if (m < 0) continue;
		l.motif = Motif(m);
		int b = indexOf(kBand, lj["band"].asString().unwrapOr("Top"));
		l.band = Band(b < 0 ? 0 : b);
		int mo = indexOf(kMotion, lj["motion"].asString().unwrapOr("Parallax"));
		l.motion = Motion(mo < 0 ? 1 : mo);
		l.count = std::clamp(int(lj["count"].asInt().unwrapOr(30)), 1, 400);
		l.scale = float(std::clamp(lj["scale"].asDouble().unwrapOr(1.0), 0.1, 8.0));
		l.parallax = float(std::clamp(lj["parallax"].asDouble().unwrapOr(0.5), 0.0, 1.0));
		l.alpha = float(std::clamp(lj["alpha"].asDouble().unwrapOr(1.0), 0.05, 1.0));
		l.slot = std::clamp(int(lj["slot"].asInt().unwrapOr(2)), 0, 4);
		l.z = int(lj["z"].asInt().unwrapOr(-3));
		p.layers.push_back(l);
	}
	if (p.layers.empty()) return std::nullopt;
	return p;
}

void rebuildMerged() {
	auto& m = mergedStore();
	m = builtinPresets();
	for (auto const& c : customStore()) {
		// custom presets may not shadow built-ins
		if (findPreset(c.id)) continue;
		m.push_back(c);
	}
}

asp::fs::Path presetDir() { return Mod::get()->getSaveDir() / "presets"; }

} // namespace

// ---------------------------------------------------------------- public registry API

void reloadCustomPresets() {
	customStore().clear();
	auto dir = presetDir();
	(void)file::createDirectoryAll(dir);
	if (auto files = file::readDirectory(dir)) {
		for (auto const& f : files.unwrap()) {
			auto name = f.string();
			if (name.size() < 5 || name.substr(name.size() - 5) != ".json") continue;
			auto j = file::readJson(f);
			if (!j) { log::warn("Custom preset {} is not valid JSON", name); continue; }
			if (auto p = presetFromJson(j.unwrap())) customStore().push_back(std::move(*p));
			else log::warn("Custom preset {} is missing fields or has no valid layers", name);
		}
	}
	rebuildMerged();
	g_loaded = true;
}

std::vector<Preset> const& allPresets() {
	if (!g_loaded) reloadCustomPresets();
	return mergedStore();
}

Preset const* find(std::string const& id) {
	for (auto const& p : allPresets()) if (p.id == id) return &p;
	return nullptr;
}

size_t builtinCount() { return builtinPresets().size(); }

std::string presetToJson(Preset const& p) {
	matjson::Value j;
	j["id"] = p.id;
	j["name"] = p.name;
	j["category"] = p.category;
	std::vector<matjson::Value> pal;
	for (auto const& c : p.palette) pal.push_back(matjson::Value(hexStr(c)));
	j["palette"] = pal;
	j["light"] = std::string(kLight[int(p.light)]);
	j["lightEvery"] = p.lightEvery;
	j["shake"] = p.shake;
	j["darkBg"] = p.darkBg;
	std::vector<matjson::Value> layers;
	for (auto const& l : p.layers) {
		matjson::Value lj;
		lj["motif"] = std::string(kMotif[int(l.motif)]);
		lj["band"] = std::string(kBand[int(l.band)]);
		lj["motion"] = std::string(kMotion[int(l.motion)]);
		lj["count"] = l.count;
		lj["scale"] = double(l.scale);
		lj["parallax"] = double(l.parallax);
		lj["alpha"] = double(l.alpha);
		lj["slot"] = l.slot;
		lj["z"] = l.z;
		layers.push_back(lj);
	}
	j["layers"] = layers;
	return j.dump();
}

bool saveCustomPreset(Preset const& p, std::string& err) {
	std::string safe;
	for (char c : p.id) safe += (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') ? c : '_';
	if (safe.empty()) { err = "Preset id is empty"; return false; }
	if (findPreset(safe)) { err = "That id belongs to a built-in preset"; return false; }
	auto dir = presetDir();
	(void)file::createDirectoryAll(dir);
	auto r = file::writeString(dir / (safe + ".json"), presetToJson(p));
	if (!r) { err = "Could not write file"; return false; }
	return true;
}

// ================================================================ generation

namespace {

// ---------------------------------------------------------------- level analysis

struct LevelInfo {
	float endX = 0.f, minY = 1e9f, maxY = -1e9f;
	int startSpeed = 0;
	std::vector<std::pair<float, int>> speeds; // (x, speedIndex) sorted
	std::unordered_map<int, std::bitset<160>> occ; // column -> blocked cells (inflated)
	bool hasBg = false, hasGround = false;
	RGB bg{}, ground{};
	int objectCount = 0;
	std::vector<float> winLo, winHi; // gameplay extents per window
	std::vector<PortalMark> portals;
};

std::vector<std::string> split(std::string const& s, char d) {
	std::vector<std::string> out;
	size_t i = 0;
	while (i <= s.size()) {
		auto j = s.find(d, i);
		if (j == std::string::npos) j = s.size();
		out.push_back(s.substr(i, j - i));
		i = j + 1;
	}
	return out;
}

bool toF(std::string const& s, float& out) {
	char* e = nullptr;
	out = std::strtof(s.c_str(), &e);
	return e && e != s.c_str();
}

// speed index: 0 = 1x, 1 = 0.5x, 2 = 2x, 3 = 3x, 4 = 4x
float speedUnitsPerSec(int idx) {
	switch (idx) {
		case 1: return 251.16f;
		case 2: return 387.42f;
		case 3: return 468.0f;
		case 4: return 576.0f;
		default: return 311.58f;
	}
}

constexpr float WIN = 240.f; // window used for the path-height profile (8 blocks)

// Best-effort list of trigger IDs, so triggers parked far above/below the level don't distort the profile.
bool isTriggerId(int id) {
	static std::unordered_set<int> const t = {
		29, 30, 104, 105, 221, 717, 718, 743, 899, 900, 901, 915, 1006, 1007, 1049, 1268, 1346, 1347, 1520, 1585,
		1595, 1611, 1612, 1616, 1811, 1812, 1815, 1817, 1818, 1819, 1912, 1913, 1914, 1915, 1916, 1917, 1932, 1934,
		1935, 2015, 2016, 2062, 2063, 2064, 2065, 2066, 2067, 2068, 2899, 2900, 2901, 2902, 2903, 2904, 2905, 2907,
		2909, 2910, 2911, 2912, 2913, 2914, 2915, 2916, 2917, 2919, 2920, 2921, 2922, 2923, 2924, 3006, 3007, 3008,
		3009, 3010, 3011, 3012, 3013, 3014, 3015, 3016, 3017, 3018, 3019, 3020, 3021, 3022, 3023, 3024, 3029, 3030,
		3031, 3032, 3033, 3600, 3602, 3604, 3607, 3608, 3609, 3612, 3613, 3614, 3615, 3617, 3618, 3619, 3620, 3641,
		3642, 3643, 3660, 3661};
	return t.count(id) > 0;
}

void classifyPortal(int id, float x, LevelInfo& L) {
	PortalKind k;
	switch (id) {
		case 12: k = PortalKind::Cube; break;
		case 13: k = PortalKind::Ship; break;
		case 47: k = PortalKind::Ball; break;
		case 111: k = PortalKind::Ufo; break;
		case 660: k = PortalKind::Wave; break;
		case 745: k = PortalKind::Robot; break;
		case 1331: k = PortalKind::Spider; break;
		case 1933: k = PortalKind::Swing; break;
		case 10: k = PortalKind::GravDown; break;
		case 11: k = PortalKind::GravUp; break;
		case 99: k = PortalKind::Normal; break;
		case 101: k = PortalKind::Mini; break;
		case 286: k = PortalKind::Dual; break;
		case 287: k = PortalKind::Single; break;
		case 200: case 201: case 202: case 203: case 1334: k = PortalKind::Speed; break;
		default: return;
	}
	L.portals.push_back({x, k});
}

LevelInfo analyse(std::string const& level, int marginBlocks) {
	LevelInfo L;
	auto segs = split(level, ';');
	if (segs.empty()) return L;

	// header
	{
		auto kv = split(segs[0], ',');
		for (size_t i = 0; i + 1 < kv.size(); i += 2) {
			if (kv[i] == "kA4") L.startSpeed = std::atoi(kv[i + 1].c_str());
			if (kv[i] == "kS38") {
				for (auto const& ch : split(kv[i + 1], '|')) {
					auto p = split(ch, '_');
					std::map<int, std::string> m;
					for (size_t k = 0; k + 1 < p.size(); k += 2) m[std::atoi(p[k].c_str())] = p[k + 1];
					if (!m.count(6)) continue;
					int id = std::atoi(m[6].c_str());
					RGB c{float(std::atoi(m[1].c_str())), float(std::atoi(m[2].c_str())), float(std::atoi(m[3].c_str()))};
					if (id == 1000) { L.bg = c; L.hasBg = true; }
					if (id == 1001) { L.ground = c; L.hasGround = true; }
				}
			}
		}
	}

	std::vector<std::pair<float, float>> pts;
	for (size_t s = 1; s < segs.size(); ++s) {
		if (segs[s].empty()) continue;
		auto kv = split(segs[s], ',');
		std::map<int, std::string> m;
		for (size_t i = 0; i + 1 < kv.size(); i += 2) m[std::atoi(kv[i].c_str())] = kv[i + 1];
		if (!m.count(1) || !m.count(2) || !m.count(3)) continue;
		int id = std::atoi(m[1].c_str());
		float x, y;
		if (!toF(m[2], x) || !toF(m[3], y)) continue;
		++L.objectCount;
		L.endX = std::max(L.endX, x);
		if (id == 200) L.speeds.push_back({x, 1});
		else if (id == 201) L.speeds.push_back({x, 0});
		else if (id == 202) L.speeds.push_back({x, 2});
		else if (id == 203) L.speeds.push_back({x, 3});
		else if (id == 1334) L.speeds.push_back({x, 4});
		pts.push_back({x, y});
		classifyPortal(id, x, L);
		if (!isTriggerId(id) && y > -30.f && y < 900.f) {
			size_t w = size_t(std::max(0.f, x) / WIN);
			if (L.winLo.size() <= w) { L.winLo.resize(w + 1, 1e9f); L.winHi.resize(w + 1, -1e9f); }
			L.winLo[w] = std::min(L.winLo[w], y);
			L.winHi[w] = std::max(L.winHi[w], y);
		}
	}
	std::sort(L.speeds.begin(), L.speeds.end());
	std::sort(L.portals.begin(), L.portals.end(), [](PortalMark const& a, PortalMark const& b) { return a.x < b.x; });

	// Protect everything that's already in the level (gameplay AND earlier decoration).
	for (auto [x, y] : pts) {
		L.minY = std::min(L.minY, y);
		L.maxY = std::max(L.maxY, y);
		int cx = int(std::floor(x / U)), cy = int(std::floor(y / U));
		for (int dx = -marginBlocks; dx <= marginBlocks; ++dx) {
			auto& col = L.occ[cx + dx];
			for (int dy = -marginBlocks; dy <= marginBlocks; ++dy) {
				int yy = cy + dy;
				if (yy >= 0 && yy < 160) col.set(size_t(yy));
			}
		}
	}
	if (pts.empty()) { L.minY = 15.f; L.maxY = 15.f; }
	return L;
}

bool blocked(LevelInfo const& L, float x, float y, float halfW, float halfH) {
	int cx0 = int(std::floor((x - halfW) / U)), cx1 = int(std::floor((x + halfW) / U));
	int cy0 = int(std::floor((y - halfH) / U)), cy1 = int(std::floor((y + halfH) / U));
	for (int cx = cx0; cx <= cx1; ++cx) {
		auto it = L.occ.find(cx);
		if (it == L.occ.end()) continue;
		for (int cy = std::max(cy0, 0); cy <= std::min(cy1, 159); ++cy)
			if (it->second.test(size_t(cy))) return true;
	}
	return false;
}

float profileLo(LevelInfo const& L, float x) {
	size_t w = size_t(std::max(0.f, x) / WIN);
	if (w >= L.winLo.size() || L.winLo[w] > 1e8f) return 15.f;
	return L.winLo[w];
}
float profileHi(LevelInfo const& L, float x) {
	size_t w = size_t(std::max(0.f, x) / WIN);
	if (w >= L.winHi.size() || L.winHi[w] < -1e8f) return 105.f;
	return L.winHi[w];
}

// Vertical extent of each band at one spot of the level. `top` is the lowest y decoration may use above
// the gameplay there. topY is where hanging shapes attach (just above the camera's top edge).
void bandRange(Band b, float top, float localLo, float localHi, float& lo, float& hi, float& topY) {
	topY = std::max(top + 120.f, 330.f);
	switch (b) {
		case Band::Top: lo = top; hi = top + 330.f; break;
		case Band::Back: lo = 45.f; hi = std::max(top, 330.f) + 150.f; break;
		case Band::Floor: lo = 45.f; hi = 45.f + 270.f; break;
		case Band::Mid: lo = std::max(45.f, localLo - 60.f); hi = std::max(localHi + 150.f, lo + 120.f); break;
		default: lo = 45.f; hi = std::max(top, 330.f) + 330.f; break;
	}
}

// ---------------------------------------------------------------- beat timeline (time <-> x)

struct Timeline {
	struct Seg { float x, t, v; };
	std::vector<Seg> segs;

	explicit Timeline(LevelInfo const& L) {
		float t = 0.f, x = 0.f, v = speedUnitsPerSec(L.startSpeed);
		segs.push_back({0.f, 0.f, v});
		for (auto [sx, idx] : L.speeds) {
			if (sx <= x) { v = speedUnitsPerSec(idx); segs.back().v = v; continue; }
			t += (sx - x) / v;
			x = sx;
			v = speedUnitsPerSec(idx);
			segs.push_back({x, t, v});
		}
	}
	float speedAt(float x) const {
		float v = segs.front().v;
		for (auto const& s : segs) { if (s.x <= x) v = s.v; else break; }
		return v;
	}
	float xAtTime(float t) const {
		for (size_t i = segs.size(); i-- > 0;) {
			if (t >= segs[i].t) return segs[i].x + (t - segs[i].t) * segs[i].v;
		}
		return segs.front().v * t;
	}
	float timeAtX(float x) const {
		for (size_t i = segs.size(); i-- > 0;) {
			if (x >= segs[i].x) return segs[i].t + (x - segs[i].x) / segs[i].v;
		}
		return 0.f;
	}
};

// ---------------------------------------------------------------- output builder

struct Out {
	std::string s;
	int objects = 0, triggers = 0, budget = 0, dropped = 0;
	bool room(int n = 1) const { return objects + triggers + n <= budget; }

	void trigger(int id, float x, float y, std::string const& props) {
		s += fmt::format("1,{},2,{:.2f},3,{:.2f},20,5,{};", id, x, y, props);
		++triggers;
	}
	void deco(float x, float y, float sx, float sy, float rot, int block, int channel, int z, int zOrder, int group) {
		s += fmt::format("1,{},2,{:.2f},3,{:.2f},6,{:.1f},128,{:.3f},129,{:.3f},21,{},24,{},25,{},20,4,57,{},121,1;",
			block, x, y, rot, sx, sy, channel, z, zOrder, group);
		++objects;
	}
};

// Trigger helpers --------------------------------------------------------

void colorTrigger(Out& o, float x, float y, int channel, RGB c, float dur, float opacity = 1.f) {
	o.trigger(899, x, y, fmt::format("7,{},8,{},9,{},10,{:.2f},23,{},35,{:.2f}", ci(c.r), ci(c.g), ci(c.b), dur, channel, opacity));
}
void pulseChannel(Out& o, float x, float y, int channel, RGB c, float fi, float hold, float fo) {
	o.trigger(1006, x, y, fmt::format("7,{},8,{},9,{},45,{:.2f},46,{:.2f},47,{:.2f},48,0,52,0,51,{}", ci(c.r), ci(c.g), ci(c.b), fi, hold, fo, channel));
}
void alphaTrigger(Out& o, float x, float y, int group, float opacity, float dur) {
	o.trigger(1007, x, y, fmt::format("35,{:.2f},10,{:.2f},51,{}", opacity, dur, group));
}
void moveTrigger(Out& o, float x, float y, int group, float dx, float dy, float dur, int easing = 0) {
	o.trigger(901, x, y, fmt::format("51,{},28,{:.1f},29,{:.1f},10,{:.2f},30,{},85,2", group, dx, dy, dur, easing));
}
void cameraFollow(Out& o, float x, float y, int group, float mod, float dur) {
	// move trigger locked to camera X; "mod" scales how much of the camera's travel the group copies
	o.trigger(901, x, y, fmt::format("51,{},10,{:.2f},141,1,143,{:.3f},144,0,28,0,29,0", group, dur, mod));
}
void shakeTrigger(Out& o, float x, float y, float strength, float dur) {
	o.trigger(1520, x, y, fmt::format("75,{:.1f},84,0.03,10,{:.2f}", strength, dur));
}

// ---------------------------------------------------------------- shape clusters

struct Piece { float dx, dy, sx, sy, rot; int block; }; // sizes in blocks, offsets in blocks (y up)

struct Cluster {
	std::vector<Piece> pieces;
	float halfW = 0.5f, halfH = 0.5f; // in blocks, for placement rejection
	bool anchorBottom = false;        // dy grows upward from the placement y
	bool anchorTop = false;           // dy grows downward from the placement y
};

constexpr int BLOCK = 1, SLAB = 40;

Cluster makeCluster(Motif m, float sc, Rng& r) {
	Cluster c;
	auto add = [&](float dx, float dy, float sx, float sy, float rot = 0.f, int b = BLOCK) {
		c.pieces.push_back({dx, dy, sx * sc, sy * sc, rot, b});
	};
	// like add(), but offsets scale with the cluster too (used by the larger motifs)
	auto addS = [&](float dx, float dy, float sx, float sy, float rot = 0.f, int b = BLOCK) {
		add(dx * sc, dy * sc, sx, sy, rot, b);
	};
	auto bounds = [&] {
		float w = 0.2f, h = 0.2f;
		for (auto const& p : c.pieces) {
			w = std::max(w, std::fabs(p.dx) + p.sx * 0.5f);
			h = std::max(h, std::fabs(p.dy) + p.sy * 0.5f);
		}
		c.halfW = w; c.halfH = h;
	};

	switch (m) {
		case Motif::Stars: add(0, 0, r.range(.1f, .3f), r.range(.1f, .3f), 45.f); break;
		case Motif::Orbs: { float s = r.range(.3f, .8f); add(0, 0, s, s, 45.f); } break;
		case Motif::Rain: add(0, 0, .05f, r.range(.6f, 1.1f), 12.f); break;
		case Motif::Snow: { float s = r.range(.1f, .22f); add(0, 0, s, s, 0.f); } break;
		case Motif::Embers: { float s = r.range(.08f, .2f); add(0, 0, s, s, 45.f); } break;
		case Motif::Vines: {
			int n = r.irange(4, 9);
			float dx = 0.f;
			for (int i = 0; i < n; ++i) { dx += r.range(-.12f, .12f); add(dx, -float(i) * .5f, .22f, .55f, dx * 20.f); }
			c.anchorTop = true;
		} break;
		case Motif::Pillars: add(0, 0, r.range(.6f, 1.2f), r.range(3.f, 9.f)); c.anchorBottom = true; break;
		case Motif::Skyline: {
			float x = 0.f;
			for (int i = 0; i < 3; ++i) {
				float w = r.range(1.f, 2.2f), h = r.range(2.f, 9.f);
				add(x + w * .5f, h * .5f, w, h);
				if (r.chance(.5f)) add(x + w * .5f, h + .35f, .12f, .7f); // antenna
				x += w + .1f;
			}
			c.anchorBottom = true;
		} break;
		case Motif::Waves: for (int i = 0; i < 10; ++i) add(float(i) * .5f, std::sin(float(i) * .8f) * .6f, .4f, .4f, 45.f); break;
		case Motif::Rings: {
			float R = r.range(1.5f, 3.f);
			for (int i = 0; i < 12; ++i) {
				float a = float(i) / 12.f * 6.2831853f;
				add(std::cos(a) * R, std::sin(a) * R, .22f, .22f, a * 57.29f + 45.f);
			}
		} break;
		case Motif::Shards: add(0, 0, .2f, r.range(1.f, 2.2f), r.range(-45.f, 45.f)); break;
		case Motif::Grid: {
			for (int i = 0; i <= 5; ++i) add(float(i) * .8f, 1.2f, .04f, 2.4f);
			for (int j = 0; j <= 3; ++j) add(2.f, float(j) * .8f, 4.f, .04f);
			c.halfW = 2.2f; c.halfH = 1.4f;
		} break;
		case Motif::Bars:
			for (int i = 0; i < 5; ++i) {
				float h = r.range(1.f, 4.f);
				add(float(i) * .45f, h * .5f, .3f, h);
			}
			c.anchorBottom = true;
			break;
		case Motif::Bubbles: { float s = r.range(.2f, .5f); add(0, 0, s, s, 45.f); } break;
		case Motif::Leaves: add(0, 0, r.range(.25f, .45f), .16f, r.range(0.f, 180.f)); break;
		case Motif::Gears: {
			float R = r.range(.8f, 1.6f);
			for (int i = 0; i < 10; ++i) {
				float a = float(i) / 10.f * 6.2831853f;
				add(std::cos(a) * R, std::sin(a) * R, .3f, .16f, a * 57.29f + 90.f);
			}
			add(0, 0, .35f, .35f, 45.f);
		} break;
		case Motif::Crystals: {
			float h = r.range(1.f, 2.4f);
			add(0, h * .5f, .35f, h, 0.f);
			add(-.35f, h * .35f, .28f, h * .7f, 18.f);
			add(.35f, h * .35f, .28f, h * .7f, -18.f);
			c.anchorBottom = true;
		} break;
		case Motif::Bolts: {
			float y = 0.f, x = 0.f;
			for (int i = 0; i < 5; ++i) {
				float dir = (i % 2 ? 1.f : -1.f);
				add(x, y - .5f, .08f, 1.1f, dir * 24.f);
				x += dir * .35f; y -= 1.f;
			}
			c.anchorTop = true;
		} break;
		case Motif::Dunes: add(0, 0, r.range(4.f, 8.f), r.range(.5f, 1.5f), 0.f, SLAB); c.anchorBottom = true; break;
		case Motif::Mist: add(0, 0, r.range(6.f, 12.f), r.range(1.f, 3.f)); break;
		case Motif::Spirals: {
			for (int i = 0; i < 20; ++i) {
				float t = float(i) / 20.f, a = t * 6.2831853f * 2.5f, R = .3f + t * 3.f;
				add(std::cos(a) * R, std::sin(a) * R, .2f, .2f, a * 57.29f);
			}
		} break;
		case Motif::Pixels: { float s = r.range(.12f, .3f); add(0, 0, s, s, 0.f); } break;
		case Motif::Hexes: {
			for (int i = 0; i < 6; ++i) {
				float a = float(i) / 6.f * 6.2831853f;
				add(std::cos(a) * .8f, std::sin(a) * .8f, .3f, .3f, a * 57.29f + 30.f);
			}
			add(0, 0, .3f, .3f, 30.f);
		} break;
		case Motif::Beams: add(0, 0, .25f, 12.f, r.range(8.f, 28.f) * (r.chance(.5f) ? 1.f : -1.f)); c.anchorTop = true; break;
		case Motif::Mountains: {
			float w = r.range(6.f, 12.f), h = r.range(3.f, 7.f);
			int steps = 8;
			for (int i = 0; i < steps; ++i) {
				float t = float(i) / float(steps), sh = h / float(steps);
				addS(0, sh * (float(i) + .5f), w * (1.f - t), sh);
			}
			c.anchorBottom = true;
		} break;
		case Motif::Clouds: {
			float w = r.range(2.f, 3.4f);
			addS(0, 0, w, .9f);
			addS(-w * .3f, .45f, w * .55f, .8f);
			addS(w * .15f, .6f, w * .6f, .9f);
		} break;
		case Motif::Trees: {
			float h = r.range(1.5f, 3.5f);
			addS(0, h * .5f, .3f, h);
			addS(0, h + .2f, 1.8f, .55f);
			addS(0, h + .7f, 1.3f, .55f);
			addS(0, h + 1.2f, .8f, .55f);
			c.anchorBottom = true;
		} break;
		case Motif::Lanterns: {
			float len = r.range(1.f, 3.f);
			addS(0, -len * .5f, .04f, len);
			addS(0, -len - .35f, .5f, .7f);
			addS(0, -len - .75f, .3f, .15f);
			c.anchorTop = true;
		} break;
		case Motif::Constellations: {
			int n = r.irange(4, 7);
			float px = 0.f, py = 0.f;
			for (int i = 0; i < n; ++i) {
				float nx = px + r.range(.8f, 2.f), ny = py + r.range(-1.2f, 1.2f);
				addS(nx, ny, .22f, .22f, 45.f);
				if (i > 0) {
					float dx = nx - px, dy = ny - py;
					float len = std::sqrt(dx * dx + dy * dy);
					addS((nx + px) * .5f, (ny + py) * .5f, len, .03f, -std::atan2(dy, dx) * 57.29578f);
				}
				px = nx; py = ny;
			}
		} break;
		default: add(0, 0, .3f, .3f); break;
	}
	if (m != Motif::Grid) bounds();
	return c;
}

// ---------------------------------------------------------------- preparing a section's preset

Preset applyMod(Preset p, StyleMod const& m) {
	if (!m.lightFrom.empty()) if (auto* o = find(m.lightFrom)) { p.light = o->light; p.lightEvery = o->lightEvery; p.shake = o->shake; }
	if (!m.motifFrom.empty()) if (auto* o = find(m.motifFrom)) p.layers = o->layers;
	if (!m.paletteFrom.empty()) if (auto* o = find(m.paletteFrom)) { p.palette = o->palette; p.darkBg = o->darkBg; }
	for (auto& c : p.palette) c = tweak(c, m.hue, m.sat, m.val);
	for (auto& l : p.layers) l.count = std::max(1, int(std::lround(float(l.count) * m.density)));
	return p;
}

void adaptPalette(Preset& p, LevelInfo const& L, PaletteMode mode) {
	if (mode == PaletteMode::Preset) return;
	RGB src{};
	bool have = false;
	if (L.hasBg && toHSV(L.bg).s > 0.12f && toHSV(L.bg).v > 0.1f) { src = L.bg; have = true; }
	else if (L.hasGround && toHSV(L.ground).s > 0.12f) { src = L.ground; have = true; }
	if (!have) return; // level is basically grey/default: keep the preset's own palette
	float targetHue = toHSV(src).h;
	float presetHue = toHSV(p.palette[2]).h;
	float shift = targetHue - presetHue;
	// shortest way round the hue wheel
	while (shift > 180.f) shift -= 360.f;
	while (shift < -180.f) shift += 360.f;
	float amount = (mode == PaletteMode::MatchLevel) ? 1.f : 0.45f;
	for (auto& c : p.palette) c = tweak(c, shift * amount, 1.f, 1.f);
	if (mode == PaletteMode::Blend) {
		p.palette[0] = mix(p.palette[0], src, 0.25f);
	}
}

// Seeded variation so the same preset looks different from level to level.
void vary(Preset& p, float var, Rng& r) {
	if (var <= 0.f) return;
	float hue = r.range(-14.f, 14.f) * var;
	for (auto& c : p.palette) c = tweak(c, hue, 1.f, 1.f);
	if (r.chance(.5f * var)) std::swap(p.palette[2], p.palette[3]);
	for (auto& l : p.layers) {
		l.count = std::max(1, int(std::lround(float(l.count) * r.range(1.f - .25f * var, 1.f + .25f * var))));
		l.scale *= r.range(1.f - .2f * var, 1.f + .2f * var);
	}
	if (!p.layers.empty() && r.chance(.3f * var)) {
		auto& l = p.layers[size_t(r.irange(0, int(p.layers.size()) - 1))];
		l.motif = Motif(r.irange(0, int(Motif::MotifCount) - 1));
	}
	if (r.chance(.25f * var)) p.light = Light(r.irange(0, int(Light::LightCount) - 1));
	if (r.chance(.3f * var)) p.lightEvery = std::clamp(p.lightEvery + (r.chance(.5f) ? 1 : -1), 1, 8);
}

// ---------------------------------------------------------------- recent presets (alternate between levels)

std::vector<std::string> loadRecent() {
	std::vector<std::string> out;
	auto s = Mod::get()->getSavedValue<std::string>("recent", "");
	for (auto const& id : split(s, ',')) if (!id.empty()) out.push_back(id);
	return out;
}
void pushRecent(std::vector<std::string> recent, std::string const& id) {
	recent.erase(std::remove(recent.begin(), recent.end(), id), recent.end());
	recent.push_back(id);
	while (recent.size() > 20) recent.erase(recent.begin());
	std::string s;
	for (auto const& r : recent) { if (!s.empty()) s += ','; s += r; }
	Mod::get()->setSavedValue<std::string>("recent", s);
}

Preset const* pickSurprise(Rng& r, std::vector<std::string> const& avoid) {
	auto const& all = allPresets();
	std::vector<Preset const*> pool;
	for (auto const& p : all) if (std::find(avoid.begin(), avoid.end(), p.id) == avoid.end()) pool.push_back(&p);
	if (pool.empty()) for (auto const& p : all) pool.push_back(&p);
	return pool[size_t(r.irange(0, int(pool.size()) - 1))];
}

// ---------------------------------------------------------------- one section

struct Ctx {
	Out& o;
	LevelInfo const& L;
	Timeline const& T;
	Settings const& S;
	int& nextGroup;
	int channel(int slot) const { return S.channelBase + slot; }
	int rejected = 0;
};

float intensityDensity(int i) { return i == 0 ? 0.5f : (i == 2 ? 2.2f : 1.3f); }

bool isGrounded(Motif m) {
	return m == Motif::Skyline || m == Motif::Crystals || m == Motif::Mountains || m == Motif::Trees;
}
bool hangs(Motif m) {
	return m == Motif::Vines || m == Motif::Bolts || m == Motif::Beams || m == Motif::Lanterns;
}
bool tiny(Motif m) {
	return m == Motif::Stars || m == Motif::Orbs || m == Motif::Rain || m == Motif::Snow || m == Motif::Embers
		|| m == Motif::Bubbles || m == Motif::Leaves || m == Motif::Pixels;
}

void buildLayer(Ctx& c, Preset const& P, Layer const& Ly, int layerIdx, float x0, float x1, int intensity, float speedMul, Rng& r) {
	auto& o = c.o;
	float len = std::max(x1 - x0, 300.f);
	bool screenLocked = Ly.parallax >= 0.95f && Ly.motion != Motion::Parallax;
	float dens = intensityDensity(intensity);

	// how many clusters
	int clusters = screenLocked ? std::max(1, int(std::lround(float(Ly.count) * dens * 0.5f)))
	                            : std::max(1, int(std::lround(float(Ly.count) * dens * len / 1000.f)));
	clusters = std::min(clusters, 500);

	int group = c.nextGroup++;
	int chan = c.channel(Ly.slot);
	// Back layers are a backdrop and may sit behind gameplay (kept dim so the level stays readable);
	// everything else keeps clear of existing objects.
	bool checkGameplay = Ly.band == Band::Floor || Ly.band == Band::Full || Ly.band == Band::Mid;
	float alpha = Ly.band == Band::Back ? std::min(Ly.alpha, 0.6f) : Ly.alpha;
	float p = std::clamp(Ly.parallax, 0.f, 0.94f);
	int margin = c.S.safetyMargin;
	int placed = 0;

	for (int i = 0; i < clusters; ++i) {
		if (!o.room(8)) { ++o.dropped; continue; }
		auto cl = makeCluster(Ly.motif, Ly.scale, r);

		float xt = screenLocked ? x0 + r.range(0.f, 420.f) : r.range(x0, x0 + len);

		// follow the path: decoration is placed relative to the gameplay at THIS x, not a fixed line
		float localLo = c.S.followPortals ? profileLo(c.L, xt) : 15.f;
		float localHi = c.S.followPortals ? profileHi(c.L, xt) : c.L.maxY;
		float top = std::max(localHi + float(margin) * U, 150.f);
		float lo, hi, topY;
		bandRange(Ly.band, top, localLo, localHi, lo, hi, topY);

		float y = r.range(lo, hi);
		if (cl.anchorBottom || isGrounded(Ly.motif)) y = 45.f;
		if (cl.anchorTop) y = topY;

		// elevated paths: ground-standing shapes grow tall enough to reach up toward the path
		if (c.S.followPortals && Ly.band == Band::Floor && (cl.anchorBottom || isGrounded(Ly.motif)) && localLo > 120.f) {
			float room = localLo - float(margin) * U - 45.f;
			float h = std::max(cl.halfH * 2.f * U, 30.f);
			float sv = std::clamp(room / h, 1.f, 4.f);
			if (sv > 1.01f) {
				for (auto& pc : cl.pieces) { pc.dy *= sv; pc.sy *= sv; }
				cl.halfH *= sv;
			}
		}

		// world x after compensating the camera-follow parallax
		float xw = (Ly.motion == Motion::Parallax || (!screenLocked && Ly.motion != Motion::Static)) && p > 0.f
		           ? x0 + (xt - x0) * (1.f - p) : xt;
		if (screenLocked) xw = xt;

		if (checkGameplay && !screenLocked) {
			float pad = (p > 0.f) ? 1.5f : 0.f;
			float cy = y + (cl.anchorBottom ? cl.halfH * U : 0.f) - (cl.anchorTop ? cl.halfH * U : 0.f);
			if (blocked(c.L, xt, cy, (cl.halfW + pad) * U, (cl.halfH + pad) * U)) { ++c.rejected; continue; }
		}

		for (auto const& pc : cl.pieces) {
			if (!o.room()) { ++o.dropped; continue; }
			float py = y + pc.dy * U;
			float px = xw + pc.dx * U;
			if (py < 20.f) continue;
			o.deco(px, py, pc.sx, pc.sy, pc.rot, pc.block, chan, Ly.z, layerIdx - 6, group);
		}
		++placed;
	}
	if (placed == 0) return;

	// --- group-level triggers: opacity, parallax follow, motion
	float xs = std::max(0.f, x0 - 60.f);
	float secs = std::max(1.f, c.T.timeAtX(x1) - c.T.timeAtX(x0));
	float beat = c.S.bpm > 0.f ? 60.f / c.S.bpm : 0.5f;
	float yT = 0.f;

	if (alpha < 0.99f && o.room()) alphaTrigger(o, xs, yT, group, alpha, 0.f);

	bool follows = screenLocked || ((Ly.motion != Motion::Static) && p > 0.f);
	if (follows && o.room()) cameraFollow(o, x0, yT, group, screenLocked ? 1.f : p, secs + 2.f);

	// Motion loops. Trigger count per layer is capped so a long level can't blow the budget.
	int cap = intensity == 0 ? 20 : (intensity == 2 ? 70 : 40);
	float spd = std::max(0.2f, speedMul);
	switch (Ly.motion) {
		case Motion::Bob: {
			float period = std::max(beat * 2.f, 0.8f) / spd;
			int n = std::min(int(secs / period) + 1, cap);
			float amp = 10.f + 8.f * Ly.scale;
			for (int k = 0; k < n && o.room(2); ++k) {
				float xk = c.T.xAtTime(c.T.timeAtX(x0) + float(k) * period);
				if (xk > x1) break;
				moveTrigger(o, xk, yT, group, 0.f, (k % 2 ? -amp : amp), period, 1);
			}
		} break;
		case Motion::Fall:
		case Motion::Rise: {
			float dir = Ly.motion == Motion::Fall ? -1.f : 1.f;
			float period = (Ly.motif == Motif::Rain ? 0.9f : 3.5f) / spd;
			float amp = Ly.motif == Motif::Rain ? 330.f : 120.f;
			int n = std::min(int(secs / period) + 1, cap / 2);
			for (int k = 0; k < n && o.room(3); ++k) {
				float tk = c.T.timeAtX(x0) + float(k) * period;
				float xk = c.T.xAtTime(tk);
				if (xk > x1) break;
				moveTrigger(o, xk, yT, group, 0.f, dir * amp, period, 0);
				moveTrigger(o, c.T.xAtTime(tk + period), yT, group, 0.f, -dir * amp, 0.f, 0); // snap back
			}
		} break;
		default: break;
	}
}

// ---------------------------------------------------------------- portals

// Gamemode portals recolour the decoration (each mode gets its own hue shift) and flash the lights;
// speed, gravity, size and dual portals give a short accent pulse.
void buildPortalFX(Ctx& c, Preset const& P, float x0, float x1, int intensity) {
	if (!c.S.followPortals) return;
	auto& o = c.o;
	int ch2 = c.channel(2), ch3 = c.channel(3), ch4 = c.channel(4);
	for (auto const& pm : c.L.portals) {
		if (pm.x < x0 || pm.x >= x1) continue;
		if (!o.room(6)) break;
		float hue = 0.f;
		bool mode = true;
		switch (pm.kind) {
			case PortalKind::Cube: hue = 0.f; break;
			case PortalKind::Ship: hue = 25.f; break;
			case PortalKind::Ball: hue = 60.f; break;
			case PortalKind::Ufo: hue = -35.f; break;
			case PortalKind::Wave: hue = 120.f; break;
			case PortalKind::Robot: hue = -70.f; break;
			case PortalKind::Spider: hue = 170.f; break;
			case PortalKind::Swing: hue = -120.f; break;
			default: mode = false; break;
		}
		if (mode) {
			colorTrigger(o, pm.x, 0, ch2, tweak(P.palette[2], hue, 1.f, 1.f), 0.6f);
			colorTrigger(o, pm.x, 0, ch3, tweak(P.palette[3], hue, 1.f, 1.f), 0.6f);
			pulseChannel(o, pm.x, 0, ch4, P.palette[4], 0.02f, 0.1f, 0.5f);
		} else {
			pulseChannel(o, pm.x, 0, ch4, P.palette[4], 0.02f, 0.05f, 0.3f);
			if (P.shake && intensity == 2 && pm.kind == PortalKind::Speed) shakeTrigger(o, pm.x, 0, 1.5f, 0.15f);
		}
	}
}

bool isFlying(PortalKind k) {
	return k == PortalKind::Ship || k == PortalKind::Ufo || k == PortalKind::Wave || k == PortalKind::Swing;
}

// Ship / UFO / wave / swing sections are tunnels: trim the ceiling and floor edges with glowing strips
// that pulse with the lights.
void buildEdges(Ctx& c, Preset const& P, float x0, float x1, int intensity) {
	if (!c.S.followPortals || intensity == 0) return;
	(void)P;
	auto& o = c.o;
	std::vector<std::pair<float, float>> segs;
	float start = -1.f;
	for (auto const& pm : c.L.portals) {
		if (pm.kind > PortalKind::Swing) continue; // not a gamemode portal
		if (start >= 0.f) { segs.push_back({start, pm.x}); start = -1.f; }
		if (isFlying(pm.kind)) start = pm.x;
	}
	if (start >= 0.f) segs.push_back({start, x1});

	int group = -1;
	int ch4 = c.channel(4);
	float step = intensity == 2 ? 60.f : 120.f;
	int pieces = 0;
	for (auto [sa, sb] : segs) {
		float a = std::max(sa, x0), b = std::min(sb, x1);
		for (float x = a; x < b && pieces < 400 && o.room(4); x += step) {
			if (group < 0) group = c.nextGroup++;
			float hi = profileHi(c.L, x), lo = profileLo(c.L, x);
			o.deco(x, hi + 0.7f * U, step / U + 0.2f, 0.35f, 0.f, SLAB, ch4, -1, 8, group);
			++pieces;
			if (lo > 75.f) {
				o.deco(x, lo - 0.7f * U, step / U + 0.2f, 0.35f, 0.f, SLAB, ch4, -1, 8, group);
				++pieces;
			}
		}
	}
	if (group >= 0 && o.room()) alphaTrigger(o, std::max(0.f, x0 - 60.f), 0.f, group, 0.7f, 0.f);
}

// ---------------------------------------------------------------- extra background layers ("richness")

struct Pool { std::vector<Motif> farSet, midSet, nearSet; };

Pool poolFor(std::string const& cat) {
	using enum Motif;
	if (cat == "Nature") return {{Mountains, Clouds, Mist}, {Trees, Pillars, Vines}, {Leaves, Orbs, Bubbles}};
	if (cat == "Space") return {{Stars, Mist, Spirals}, {Orbs, Rings, Constellations}, {Stars, Pixels, Embers}};
	if (cat == "Dark") return {{Skyline, Mist, Mountains}, {Pillars, Shards, Trees}, {Embers, Orbs, Rain}};
	if (cat == "Elemental") return {{Mountains, Mist, Clouds}, {Crystals, Bolts, Shards}, {Embers, Snow, Rain}};
	if (cat == "Cyber") return {{Skyline, Grid, Beams}, {Bars, Hexes, Gears}, {Pixels, Rain, Stars}};
	if (cat == "Retro") return {{Mountains, Rings, Grid}, {Bars, Skyline, Dunes}, {Pixels, Stars, Orbs}};
	if (cat == "Abstract") return {{Rings, Waves, Spirals}, {Hexes, Shards, Crystals}, {Orbs, Pixels, Bubbles}};
	if (cat == "Sweet") return {{Clouds, Mist, Dunes}, {Orbs, Bubbles, Trees}, {Pixels, Stars, Leaves}};
	if (cat == "Industrial") return {{Skyline, Gears, Mist}, {Pillars, Bars, Gears}, {Embers, Pixels, Rain}};
	if (cat == "Fantasy") return {{Mountains, Constellations, Clouds}, {Trees, Skyline, Lanterns}, {Orbs, Leaves, Snow}};
	return {{Mist, Mountains, Skyline}, {Shards, Orbs, Hexes}, {Pixels, Orbs, Stars}};
}

// Adds a far backdrop layer, a mid layer around the path and a near particle layer, themed to the preset's
// category. richness 1 = two sets of three layers, richness 2 = four sets.
void enrich(Preset& p, int richness, Rng& r) {
	if (richness <= 0) return;
	auto pool = poolFor(p.category);
	auto pick = [&](std::vector<Motif> const& v) { return v[size_t(r.irange(0, int(v.size()) - 1))]; };
	int rounds = richness >= 2 ? 4 : 2;
	for (int k = 0; k < rounds; ++k) {
		float kf = float(k);

		Layer farL;
		farL.motif = pick(pool.farSet);
		farL.band = hangs(farL.motif) ? Band::Top : Band::Back;
		farL.motion = Motion::Parallax;
		farL.count = r.irange(5, 9) * (tiny(farL.motif) ? 8 : 1);
		farL.scale = r.range(1.6f, 2.6f) * (tiny(farL.motif) ? 0.35f : 1.f);
		farL.parallax = r.range(.86f, .93f) - .05f * kf;
		farL.alpha = r.range(.22f, .38f) + .08f * kf;
		farL.slot = r.chance(.5f) ? 1 : 2;
		farL.z = -3;
		p.layers.push_back(farL);

		Layer mid;
		mid.motif = pick(pool.midSet);
		mid.band = hangs(mid.motif) ? Band::Top : Band::Mid;
		mid.motion = r.chance(.35f) ? Motion::Bob : Motion::Parallax;
		mid.count = r.irange(7, 13) * (tiny(mid.motif) ? 3 : 1);
		mid.scale = r.range(1.f, 1.5f) * (tiny(mid.motif) ? 0.6f : 1.f);
		mid.parallax = r.range(.55f, .75f);
		mid.alpha = r.range(.5f, .7f);
		mid.slot = r.chance(.5f) ? 2 : 3;
		mid.z = -1;
		p.layers.push_back(mid);

		Layer nearL;
		nearL.motif = pick(pool.nearSet);
		nearL.band = Band::Full;
		int mo = r.irange(0, 2);
		nearL.motion = mo == 0 ? Motion::Fall : (mo == 1 ? Motion::Rise : Motion::Bob);
		nearL.count = int(float(r.irange(16, 30)) * (tiny(nearL.motif) ? 1.5f : 1.f));
		nearL.scale = r.range(.5f, .9f);
		nearL.parallax = r.range(.25f, .4f);
		nearL.alpha = r.range(.6f, .9f);
		nearL.slot = r.chance(.5f) ? 3 : 4;
		nearL.z = -1;
		p.layers.push_back(nearL);
	}
}

// ---------------------------------------------------------------- lighting

void buildLighting(Ctx& c, Preset const& P, float x0, float x1, int intensity, Rng& r) {
	auto& o = c.o;
	float t0 = c.T.timeAtX(x0), t1 = c.T.timeAtX(x1);
	float beat = (c.S.beatSync && c.S.bpm > 0.f) ? 60.f / c.S.bpm : 0.5f;
	float off = c.S.beatSync ? c.S.offsetMs / 1000.f : 0.f;

	int every = std::max(1, P.lightEvery);
	if (intensity == 0) every *= 2;
	// keep the number of lighting events sane on long sections
	int maxEvents = intensity == 0 ? 120 : (intensity == 2 ? 450 : 260);
	float span = t1 - t0;
	while (span / (beat * float(every)) > float(maxEvents)) ++every;

	// first beat inside the section
	float firstBeat = std::ceil((t0 - off) / beat) * beat + off;
	int idx = 0;
	RGB light = P.palette[4], accent = P.palette[1];
	int ch[5];
	for (int i = 0; i < 5; ++i) ch[i] = c.channel(i);

	// wash group for Strobe/Flicker/Wash: a big screen-locked quad that flashes
	int washGroup = -1;
	if ((P.light == Light::Strobe || P.light == Light::Flicker) && o.room(40)) {
		washGroup = c.nextGroup++;
		// sits on B3, i.e. behind gameplay blocks, so a flash never hides the player's path
		o.deco(x0 + 200.f, 170.f, 24.f, 14.f, 0.f, BLOCK, ch[4], -1, -20, washGroup);
		alphaTrigger(o, std::max(0.f, x0 - 60.f), 0.f, washGroup, 0.f, 0.f);
		cameraFollow(o, x0, 0.f, washGroup, 1.f, span + 2.f);
	}

	for (float t = firstBeat; t < t1 && o.room(4); t += beat * float(every), ++idx) {
		float x = c.T.xAtTime(t);
		if (x < x0 || x >= x1) continue;
		bool downbeat = (idx % 4 == 0);
		float fo = std::min(0.35f, beat * float(every) * 0.8f);

		switch (P.light) {
			case Light::Pulse:
				pulseChannel(o, x, 0, ch[4], light, 0.02f, 0.04f, fo);
				if (intensity >= 1) pulseChannel(o, x, 0, 1000, accent, 0.02f, 0.02f, fo * .8f);
				if (downbeat && intensity == 2) pulseChannel(o, x, 0, ch[2], light, 0.02f, 0.05f, fo);
				break;
			case Light::Breathe: {
				float d = beat * float(every) * 0.5f;
				pulseChannel(o, x, 0, ch[4], light, d, 0.f, d);
				pulseChannel(o, x, 0, ch[2], mix(P.palette[2], light, .6f), d, 0.f, d);
			} break;
			case Light::Chase: {
				int order[4] = {2, 3, 4, 1};
				pulseChannel(o, x, 0, ch[order[idx % 4]], light, 0.02f, 0.04f, fo + .1f);
				if (intensity == 2) pulseChannel(o, x, 0, ch[order[(idx + 2) % 4]], mix(light, P.palette[3], .5f), 0.02f, 0.02f, fo);
			} break;
			case Light::Offbeat: {
				float xo = c.T.xAtTime(t + beat * 0.5f * float(every));
				if (xo < x1) {
					pulseChannel(o, xo, 0, ch[4], light, 0.02f, 0.04f, fo);
					if (intensity >= 1) pulseChannel(o, xo, 0, ch[3], light, 0.02f, 0.02f, fo);
				}
				if (downbeat) pulseChannel(o, x, 0, ch[2], mix(P.palette[2], light, .5f), 0.02f, 0.02f, fo * .7f);
			} break;
			case Light::Accent:
				if (downbeat) {
					pulseChannel(o, x, 0, ch[4], light, 0.02f, 0.08f, fo + .25f);
					pulseChannel(o, x, 0, 1000, accent, 0.02f, 0.05f, fo + .2f);
					pulseChannel(o, x, 0, ch[2], light, 0.02f, 0.05f, fo + .15f);
					if (P.shake && intensity == 2) shakeTrigger(o, x, 0, 2.0f, 0.25f);
				} else if (intensity >= 1) {
					pulseChannel(o, x, 0, ch[3], mix(P.palette[3], light, .35f), 0.02f, 0.02f, fo * .6f);
				}
				break;
			case Light::Wash: {
				float d = beat * float(every);
				float hue = (idx % 2 ? 14.f : -14.f);
				colorTrigger(o, x, 0, 1000, tweak(P.palette[0], hue, 1.f, idx % 2 ? 1.25f : 1.f), d);
				colorTrigger(o, x, 0, ch[1], tweak(P.palette[1], hue, 1.f, 1.1f), d);
				if (downbeat) pulseChannel(o, x, 0, ch[4], light, d * .3f, 0.f, d * .6f);
			} break;
			case Light::Strobe:
				if (washGroup >= 0) {
					alphaTrigger(o, x, 0, washGroup, intensity == 2 ? 0.5f : 0.32f, 0.02f);
					alphaTrigger(o, c.T.xAtTime(t + 0.04f), 0, washGroup, 0.f, fo);
				}
				if (P.shake && intensity == 2 && downbeat) shakeTrigger(o, x, 0, 2.5f, 0.2f);
				break;
			case Light::Flicker: {
				// a few 16th-note hits around the beat, picked from the seed
				if (washGroup >= 0) {
					int hits = r.irange(1, intensity == 2 ? 3 : 2);
					for (int h = 0; h < hits && o.room(2); ++h) {
						float tt = t + beat * 0.25f * float(r.irange(0, 3));
						float xx = c.T.xAtTime(tt);
						if (xx >= x1) continue;
						alphaTrigger(o, xx, 0, washGroup, r.range(.15f, .4f), 0.01f);
						alphaTrigger(o, c.T.xAtTime(tt + 0.05f), 0, washGroup, 0.f, 0.12f);
					}
				}
				pulseChannel(o, x, 0, ch[4], light, 0.02f, 0.02f, fo);
			} break;
			default: break;
		}
		if (P.shake && intensity == 2 && P.light != Light::Accent && P.light != Light::Strobe && downbeat && idx % 8 == 0)
			shakeTrigger(o, x, 0, 1.5f, 0.18f);
	}
}

// ---------------------------------------------------------------- palette setup / transitions

void setPalette(Ctx& c, Preset const& P, float x, float fadeSecs) {
	auto& o = c.o;
	auto const& pal = P.palette;
	colorTrigger(o, x, 0, 1000, pal[0], fadeSecs);
	colorTrigger(o, x, 0, 1001, mix(pal[0], pal[1], 0.6f), fadeSecs);
	for (int i = 0; i < 5; ++i) colorTrigger(o, x, 0, c.channel(i), pal[size_t(i)], fadeSecs);
}

} // namespace

// ================================================================ entry point

Preset styled(Preset const& base, StyleMod const& mod) { return applyMod(base, mod); }

float levelLength(LevelEditorLayer* lel) {
	if (!lel) return 0.f;
	auto L = analyse(lel->getLevelString(), 0);
	return std::max(L.endX + 240.f, 900.f);
}

Report generate(LevelEditorLayer* lel, Settings const& S) {
	Report R;
	if (!lel) { R.summary = "No editor open."; return R; }

	std::string levelStr = lel->getLevelString();
	LevelInfo L = analyse(levelStr, S.safetyMargin);
	Timeline T(L);

	float endX = std::max(L.endX + 240.f, 900.f);

	// sections: ordered, with end positions filled in
	std::vector<Section> secs = S.sections;
	if (secs.empty()) secs.push_back(Section{});
	std::sort(secs.begin(), secs.end(), [](Section const& a, Section const& b) { return a.x0 < b.x0; });
	for (size_t i = 0; i < secs.size(); ++i) {
		float next = (i + 1 < secs.size()) ? secs[i + 1].x0 : endX;
		if (secs[i].x1 < 0.f || secs[i].x1 > next) secs[i].x1 = next;
		if (secs[i].x1 <= secs[i].x0) secs[i].x1 = secs[i].x0 + 300.f;
	}

	std::string levelName = (lel->m_level) ? std::string(lel->m_level->m_levelName) : std::string("level");
	uint64_t seed = hashStr(levelName) ^ (uint64_t(uint32_t(S.seed)) * 0x9E3779B97F4A7C15ull);
	Rng master(seed);

	Out out;
	out.budget = S.maxObjects;
	int nextGroup = S.groupBase;
	Ctx c{out, L, T, S, nextGroup};

	std::vector<std::string> avoid = loadRecent();
	std::vector<std::string> usedIds;

	for (size_t si = 0; si < secs.size(); ++si) {
		auto const& sec = secs[si];
		Rng r(master.next());

		Preset const* base = nullptr;
		if (!sec.presetId.empty()) base = find(sec.presetId);
		if (!base) base = pickSurprise(r, avoid);
		avoid.push_back(base->id);
		usedIds.push_back(base->id);

		Preset p = *base;
		p = applyMod(p, S.globalMod);
		if (sec.useMod) p = applyMod(p, sec.mod);
		adaptPalette(p, L, S.palette);
		vary(p, S.variation, r);
		enrich(p, S.richness, r);

		int intensity = sec.intensity >= 0 ? sec.intensity : int(S.intensity);
		float speedMul = S.globalMod.speed * (sec.useMod ? sec.mod.speed : 1.f);

		R.presetsUsed.push_back(base->name);

		out.budget = S.maxObjects;
		// palette: first section sets it immediately, later ones fade in just before the boundary
		float px = si == 0 ? 0.f : std::max(0.f, sec.x0 - T.speedAt(sec.x0) * 1.0f);
		if (out.room(10)) setPalette(c, p, px, si == 0 ? 0.f : 1.0f);
		if (si > 0 && out.room(2)) pulseChannel(out, sec.x0, 0, c.channel(4), p.palette[4], 0.03f, 0.1f, 0.6f);

		// Budget: every section gets a share proportional to its length (unused budget carries forward),
		// a quarter of it goes to portal effects / lighting / edge trim, and the layers split the rest evenly
		// so one layer can't starve the others.
		int secStart = out.objects + out.triggers;
		float remLen = std::max(1.f, secs.back().x1 - sec.x0);
		int share = int(float(std::max(0, S.maxObjects - secStart)) * std::min(1.f, (sec.x1 - sec.x0) / remLen));
		int secEnd = secStart + share;
		out.budget = secStart + share / 4;
		buildPortalFX(c, p, sec.x0, sec.x1, intensity);
		buildLighting(c, p, sec.x0, sec.x1, intensity, r);
		buildEdges(c, p, sec.x0, sec.x1, intensity);
		for (size_t li = 0; li < p.layers.size(); ++li) {
			int used = out.objects + out.triggers;
			int left = int(p.layers.size() - li);
			out.budget = used + std::max(0, secEnd - used) / left;
			buildLayer(c, p, p.layers[li], int(li), sec.x0, sec.x1, intensity, speedMul, r);
		}
		out.budget = S.maxObjects;
	}

	R.objects = out.objects;
	R.triggers = out.triggers;
	R.dropped = out.dropped;
	R.rejected = c.rejected;

	if (out.s.empty()) { R.summary = "Nothing was generated."; return R; }

	// Create everything. noUndo=false so the editor records it as one undoable step;
	// noLimit=false keeps the game's own object limit in force.
	auto* created = lel->createObjectsFromString(out.s, false, false);
	if (created) {
		// belt and braces: make sure no decoration piece can ever kill the player
		// (the level string already sets the no-touch flag, this just double-checks the live objects)
		for (auto* node : CCArrayExt<GameObject*>(created)) {
			if (!node) continue;
			if (node->m_objectID == BLOCK || node->m_objectID == SLAB) node->m_isNoTouch = true;
		}
	}

	// remember what was used so "Surprise me" rotates through the library across levels
	auto rec = loadRecent();
	for (auto const& id : usedIds) {
		pushRecent(rec, id);
		rec = loadRecent();
	}

	std::vector<std::string> used;
	for (auto const& n : R.presetsUsed) if (std::find(used.begin(), used.end(), n) == used.end()) used.push_back(n);
	std::string names;
	for (size_t i = 0; i < used.size(); ++i) { if (i) names += ", "; names += used[i]; }

	R.ok = true;
	R.summary = fmt::format("{} objects + {} triggers ({}). {}{}",
		R.objects, R.triggers, names,
		R.dropped > 0 ? fmt::format("Budget reached, {} pieces skipped. ", R.dropped) : std::string(),
		R.rejected > 0 ? fmt::format("{} placements skipped to keep gameplay clear.", R.rejected) : std::string());
	return R;
}

// ================================================================ preview / map (used by the popup)

LevelMap mapLevel(LevelEditorLayer* lel) {
	LevelMap M;
	if (!lel) return M;
	auto L = analyse(lel->getLevelString(), 0);
	M.length = std::max(L.endX + 240.f, 900.f);
	M.window = WIN;
	M.portals = L.portals;
	size_t n = size_t(M.length / WIN) + 1;
	for (size_t i = 0; i < n; ++i) {
		float x = float(i) * WIN + 1.f;
		M.lo.push_back(profileLo(L, x));
		M.hi.push_back(profileHi(L, x));
	}
	M.hasBg = L.hasBg; M.bg = L.bg;
	M.hasGround = L.hasGround; M.ground = L.ground;
	return M;
}

void adaptPreview(Preset& p, LevelMap const& m, PaletteMode mode) {
	LevelInfo L;
	L.hasBg = m.hasBg; L.bg = m.bg;
	L.hasGround = m.hasGround; L.ground = m.ground;
	adaptPalette(p, L, mode);
}

PreviewScene previewPreset(Preset p, int intensity, int richness, int seed, float variation) {
	Rng r(uint64_t(uint32_t(seed)) * 7919ull + 13ull);
	vary(p, variation, r);
	enrich(p, richness, r);

	PreviewScene S;
	S.bg = p.palette[0];
	S.ground = mix(p.palette[0], p.palette[1], 0.6f);
	S.light = p.palette[4];
	float dens = intensityDensity(intensity);

	// far layers first so near ones draw on top
	std::vector<size_t> order(p.layers.size());
	for (size_t i = 0; i < order.size(); ++i) order[i] = i;
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return p.layers[a].parallax > p.layers[b].parallax; });

	for (size_t oi : order) {
		auto const& Ly = p.layers[oi];
		if (S.pieces.size() > 1400) break;
		bool locked = Ly.parallax >= 0.95f && Ly.motion != Motion::Parallax;
		int n = locked ? std::max(1, int(float(Ly.count) * dens * 0.5f))
		               : std::max(1, int(std::lround(float(Ly.count) * dens * S.w / 1000.f)));
		n = std::min(n, 90);
		float alpha = Ly.band == Band::Back ? std::min(Ly.alpha, 0.6f) : Ly.alpha;
		for (int i = 0; i < n; ++i) {
			auto cl = makeCluster(Ly.motif, Ly.scale, r);
			float lo, hi, topY;
			bandRange(Ly.band, 180.f, 15.f, 120.f, lo, hi, topY);
			float y = r.range(lo, hi);
			if (cl.anchorBottom || isGrounded(Ly.motif)) y = 45.f;
			if (cl.anchorTop) y = topY;
			float x = r.range(0.f, S.w);
			for (auto const& pc : cl.pieces)
				S.pieces.push_back({x + pc.dx * U, y + pc.dy * U, pc.sx * U, pc.sy * U, pc.rot, p.palette[size_t(Ly.slot)], alpha});
		}
	}

	// a little fake gameplay so you can judge how readable the result will be
	RGB blk{232.f, 232.f, 245.f}, spike{255.f, 96.f, 96.f}, plr{90.f, 255.f, 130.f};
	auto M = [&](float x, float y, float w, float h, float rot, RGB c) { S.mock.push_back({x, y, w, h, rot, c, 1.f}); };
	M(110.f, 15.f, 28.f, 28.f, 0.f, plr);
	M(250.f, 15.f, U, U, 0.f, blk);
	M(280.f, 15.f, U, U, 0.f, blk);
	M(280.f, 45.f, U, U, 0.f, blk);
	M(310.f, 15.f, U, U, 0.f, blk);
	M(310.f, 45.f, U, U, 0.f, blk);
	M(310.f, 75.f, U, U, 0.f, blk);
	M(380.f, 15.f, 20.f, 20.f, 45.f, spike);
	for (int i = 0; i < 4; ++i) M(450.f + float(i) * U, 105.f, U, U, 0.f, blk);
	return S;
}

} // namespace ad
