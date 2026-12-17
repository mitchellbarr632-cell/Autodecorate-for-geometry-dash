#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ad {

struct RGB {
	float r = 0, g = 0, b = 0; // 0..255
};

inline RGB hex(uint32_t c) {
	return {float((c >> 16) & 255), float((c >> 8) & 255), float(c & 255)};
}

// Shapes a layer is built from. Every motif is assembled from simple blocks/slabs,
// so nothing here depends on obscure object IDs.
enum class Motif : int {
	Stars, Orbs, Rain, Snow, Embers, Vines, Pillars, Skyline, Waves, Rings,
	Shards, Grid, Bars, Bubbles, Leaves, Gears, Crystals, Bolts, Dunes, Mist,
	Spirals, Pixels, Hexes, Beams, Mountains, Clouds, Trees, Lanterns, Constellations, MotifCount
};

// How the lighting reacts to the beat.
enum class Light : int {
	Pulse, Strobe, Breathe, Chase, Offbeat, Accent, Wash, Flicker, LightCount
};

// How a layer moves.
enum class Motion : int { Static, Parallax, Bob, Fall, Rise, MotionCount };

// Top: above the local ceiling. Back: full-height backdrop behind everything.
// Floor: grows up from the ground. Mid: around the gameplay path. Full: particles over the whole screen.
enum class Band : int { Top, Back, Floor, Full, Mid, BandCount };

struct Layer {
	Motif motif = Motif::Stars;
	Band band = Band::Top;
	Motion motion = Motion::Parallax;
	int count = 40;       // pieces per 1000 units of level at Balanced intensity
	float scale = 1.f;    // size multiplier
	float parallax = 0.5f;// 0 = world speed, 1 = fixed on screen
	float alpha = 1.f;    // 0..1
	int slot = 2;         // palette slot used for color: 0 bg, 1 accent, 2 deco1, 3 deco2, 4 light
	int z = -3;           // z-layer value (-3 = B4, -1 = B3, 1 = B2)
};

struct Preset {
	std::string id;
	std::string name;
	std::string category;
	std::array<RGB, 5> palette; // bg, bgAccent, deco1, deco2, light
	Light light = Light::Pulse;
	int lightEvery = 1;   // beats between light events
	bool shake = false;   // camera shake on accents (Full intensity only)
	bool darkBg = true;
	std::vector<Layer> layers;
};

// Built-in presets (100). Defined in Presets.cpp.
std::vector<Preset> const& builtinPresets();

Preset const* findPreset(std::string const& id);

} // namespace ad
