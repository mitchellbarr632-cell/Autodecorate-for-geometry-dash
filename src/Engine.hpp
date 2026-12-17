#pragma once
#include "Preset.hpp"

#include <string>
#include <vector>

class LevelEditorLayer;

namespace ad {

enum class Intensity : int { Minimal = 0, Balanced = 1, Full = 2 };
enum class PaletteMode : int { Preset = 0, MatchLevel = 1, Blend = 2 };

// Style transfer: take a preset and bend it. Empty "From" strings mean "keep".
struct StyleMod {
	float hue = 0.f;      // degrees
	float sat = 1.f;
	float val = 1.f;
	float density = 1.f;
	float speed = 1.f;    // motion speed multiplier
	std::string paletteFrom; // take palette from this preset
	std::string motifFrom;   // take layers (shapes/motion) from this preset
	std::string lightFrom;   // take lighting behaviour from this preset
};

struct Section {
	float x0 = 0.f;
	float x1 = -1.f;           // <0 = until next section / end of level
	std::string presetId;      // empty = surprise me
	int intensity = -1;        // -1 = use global
	bool useMod = false;
	StyleMod mod;
};

struct Settings {
	std::vector<Section> sections; // empty = whole level, surprise preset
	Intensity intensity = Intensity::Balanced;
	PaletteMode palette = PaletteMode::Preset;
	int seed = 0;
	float variation = 0.5f;    // 0 = preset exactly as written, 1 = heavy jitter
	bool beatSync = true;
	float bpm = 0.f;           // 0 = unknown -> falls back to a fixed rhythm
	float offsetMs = 0.f;
	StyleMod globalMod;
	int maxObjects = 3000;
	int safetyMargin = 2;      // blocks
	int groupBase = 3000;
	int channelBase = 800;
};

struct Report {
	bool ok = false;
	int objects = 0;
	int triggers = 0;
	int dropped = 0;           // pieces skipped because of the budget
	int rejected = 0;          // placements skipped to protect gameplay
	std::string summary;
	std::vector<std::string> presetsUsed;
};

// Built-in presets followed by any custom presets loaded from disk.
std::vector<Preset> const& allPresets();
void reloadCustomPresets();
Preset const* find(std::string const& id);
size_t builtinCount();

// Custom preset files live in <save dir>/presets/*.json
std::string presetToJson(Preset const& p);
bool saveCustomPreset(Preset const& p, std::string& err);

// A preset with a StyleMod baked in (used to save a tweaked preset as a custom one).
Preset styled(Preset const& base, StyleMod const& mod);

// Approximate length of the current level in editor units (used for "split into sections").
float levelLength(LevelEditorLayer* lel);

// Decorates the open level. "Surprise me" sections avoid recently used presets so
// consecutive levels don't end up looking the same.
Report generate(LevelEditorLayer* lel, Settings const& s);

} // namespace ad
