#include "Preset.hpp"

#include <unordered_map>

namespace ad {

static std::vector<Preset> build() {
	using enum Motif;
	using enum Light;
	using enum Motion;
	using enum Band;

	std::vector<Preset> v;
	v.reserve(100);

	// P(id, name, category, {bg, accent, deco1, deco2, light}, light, every, shake, darkBg, layers)
	auto P = [&](char const* id, char const* name, char const* cat, std::array<uint32_t, 5> c,
				 Light l, int every, bool shake, bool dark, std::vector<Layer> layers) {
		Preset p;
		p.id = id; p.name = name; p.category = cat;
		for (size_t i = 0; i < 5; ++i) p.palette[i] = hex(c[i]);
		p.light = l; p.lightEvery = every; p.shake = shake; p.darkBg = dark;
		p.layers = std::move(layers);
		v.push_back(std::move(p));
	};
	// L(motif, band, motion, count, scale, parallax, alpha, slot, z)
	using LL = Layer;

	// ---------------- Nature (10) ----------------
	P("enchanted_forest", "Enchanted Forest", "Nature", {0x07140f, 0x0f3b2a, 0x1f7a4d, 0x8be0a0, 0xc8ffd9}, Breathe, 2, false, true,
	  {LL{Pillars, Floor, Parallax, 14, 1.2f, .7f, .7f, 2, -3}, LL{Vines, Top, Parallax, 16, 1.f, .5f, .6f, 3, -3}, LL{Orbs, Full, Bob, 30, .5f, .3f, .9f, 4, -1}});
	P("autumn_leaves", "Autumn Leaves", "Nature", {0x1b0e08, 0x4a2410, 0xd9741f, 0xf2b134, 0xffd27a}, Offbeat, 1, false, true,
	  {LL{Leaves, Top, Fall, 40, .8f, .4f, .8f, 2, -3}, LL{Pillars, Floor, Parallax, 10, 1.4f, .75f, .5f, 1, -3}, LL{Embers, Full, Rise, 20, .4f, .2f, .7f, 3, -1}});
	P("cherry_blossom", "Cherry Blossom", "Nature", {0x1d1027, 0x4b2354, 0xff8fb8, 0xffd0e4, 0xfff0f6}, Wash, 4, false, true,
	  {LL{Leaves, Top, Fall, 55, .6f, .35f, .85f, 2, -3}, LL{Vines, Top, Parallax, 10, 1.2f, .6f, .5f, 3, -3}, LL{Mist, Back, Parallax, 6, 3.f, .85f, .25f, 1, -3}});
	P("jungle_vines", "Jungle Vines", "Nature", {0x04120a, 0x0b3a1a, 0x18a14a, 0x6fdc5a, 0xd7ff9a}, Chase, 1, false, true,
	  {LL{Vines, Top, Parallax, 26, 1.1f, .55f, .8f, 2, -3}, LL{Pillars, Floor, Parallax, 12, 1.3f, .75f, .6f, 1, -3}, LL{Bubbles, Back, Bob, 18, .6f, .4f, .5f, 3, -3}});
	P("frozen_tundra", "Frozen Tundra", "Nature", {0x06121f, 0x123552, 0x6fc3ff, 0xd5f0ff, 0xffffff}, Breathe, 2, false, true,
	  {LL{Snow, Full, Fall, 70, .45f, .3f, .9f, 3, -1}, LL{Crystals, Floor, Parallax, 14, 1.2f, .7f, .65f, 2, -3}, LL{Mist, Back, Parallax, 6, 3.f, .85f, .22f, 1, -3}});
	P("desert_dunes", "Desert Dunes", "Nature", {0x2a1405, 0x6b3a12, 0xe0a042, 0xffd98a, 0xfff2c4}, Accent, 4, false, false,
	  {LL{Dunes, Floor, Parallax, 9, 2.f, .75f, .7f, 2, -3}, LL{Dunes, Back, Parallax, 7, 3.f, .88f, .4f, 1, -3}, LL{Orbs, Top, Static, 5, 2.4f, .95f, .6f, 4, -3}});
	P("swamp_mist", "Swamp Mist", "Nature", {0x0a130e, 0x1c2e1a, 0x4f7a3a, 0xa7c46a, 0xe3ff9e}, Flicker, 1, false, true,
	  {LL{Mist, Back, Parallax, 10, 3.f, .8f, .35f, 1, -3}, LL{Vines, Top, Parallax, 18, 1.f, .5f, .6f, 2, -3}, LL{Orbs, Full, Bob, 26, .35f, .3f, .9f, 4, -1}});
	P("mushroom_grove", "Mushroom Grove", "Nature", {0x0d0a1a, 0x2a1a4a, 0xb04bff, 0x5bf0ff, 0xf0b3ff}, Chase, 1, false, true,
	  {LL{Orbs, Floor, Bob, 24, 1.1f, .6f, .8f, 2, -3}, LL{Bubbles, Full, Rise, 30, .4f, .3f, .8f, 3, -1}, LL{Pillars, Back, Parallax, 8, 1.6f, .8f, .35f, 1, -3}});
	P("sunny_meadow", "Sunny Meadow", "Nature", {0x0f2a3d, 0x2b6f8f, 0x8ed16b, 0xfff07a, 0xffffff}, Pulse, 2, false, false,
	  {LL{Dunes, Floor, Parallax, 10, 1.6f, .75f, .8f, 2, -3}, LL{Mist, Top, Parallax, 8, 2.4f, .9f, .45f, 4, -3}, LL{Leaves, Full, Fall, 16, .5f, .3f, .7f, 3, -1}});
	P("bamboo_haze", "Bamboo Haze", "Nature", {0x0b1a14, 0x1d3d2c, 0x5fae6f, 0xb7e8a8, 0xeaffe2}, Wash, 4, false, true,
	  {LL{Pillars, Back, Parallax, 22, 1.6f, .7f, .6f, 2, -3}, LL{Mist, Back, Parallax, 8, 3.f, .85f, .3f, 4, -3}, LL{Leaves, Top, Fall, 20, .5f, .35f, .7f, 3, -1}});

	// ---------------- Space (10) ----------------
	P("deep_space", "Deep Space", "Space", {0x02020c, 0x0b0b2a, 0x5a6bff, 0xaab4ff, 0xffffff}, Breathe, 2, false, true,
	  {LL{Stars, Full, Parallax, 90, .4f, .2f, .95f, 4, -3}, LL{Stars, Full, Parallax, 40, .7f, .5f, .8f, 3, -3}, LL{Orbs, Top, Parallax, 3, 3.f, .9f, .5f, 2, -3}});
	P("nebula_drift", "Nebula Drift", "Space", {0x0a0418, 0x2a0b4a, 0xd04bff, 0x4b7bff, 0xffb3ff}, Wash, 4, false, true,
	  {LL{Mist, Back, Parallax, 12, 3.4f, .85f, .4f, 1, -3}, LL{Mist, Back, Parallax, 9, 2.6f, .75f, .35f, 2, -3}, LL{Stars, Full, Parallax, 60, .4f, .3f, .9f, 4, -1}});
	P("black_hole", "Black Hole", "Space", {0x000000, 0x1a0a00, 0xff7a1a, 0xffc86b, 0xfff0d0}, Accent, 4, true, true,
	  {LL{Rings, Top, Static, 3, 3.6f, 1.f, .8f, 2, -3}, LL{Spirals, Top, Static, 2, 3.f, 1.f, .7f, 3, -3}, LL{Stars, Full, Parallax, 60, .4f, .25f, .8f, 4, -1}});
	P("alien_hive", "Alien Hive", "Space", {0x050f08, 0x12301a, 0x7bff3a, 0xd0ff7a, 0xefffb3}, Chase, 1, false, true,
	  {LL{Hexes, Back, Parallax, 20, 1.4f, .75f, .55f, 2, -3}, LL{Bubbles, Floor, Bob, 24, .8f, .6f, .75f, 3, -3}, LL{Orbs, Full, Bob, 20, .4f, .3f, .9f, 4, -1}});
	P("satellite_graveyard", "Satellite Graveyard", "Space", {0x07090f, 0x1a2133, 0x7d8aa8, 0xc5cde0, 0xff4a4a}, Offbeat, 2, false, true,
	  {LL{Shards, Full, Bob, 24, 1.1f, .5f, .7f, 2, -3}, LL{Gears, Top, Parallax, 8, 1.6f, .7f, .6f, 3, -3}, LL{Stars, Full, Parallax, 60, .4f, .25f, .8f, 4, -1}});
	P("comet_trail", "Comet Trail", "Space", {0x03061a, 0x0c1f4a, 0x4bd0ff, 0xb8f0ff, 0xffffff}, Pulse, 1, false, true,
	  {LL{Beams, Full, Fall, 20, 1.3f, .3f, .8f, 3, -3}, LL{Stars, Full, Parallax, 80, .4f, .2f, .9f, 4, -3}, LL{Orbs, Top, Parallax, 4, 2.f, .9f, .5f, 2, -3}});
	P("spiral_galaxy", "Spiral Galaxy", "Space", {0x05030f, 0x1b1040, 0xffb36b, 0xff6bb0, 0xfff0d9}, Breathe, 4, false, true,
	  {LL{Spirals, Top, Static, 3, 3.4f, 1.f, .8f, 2, -3}, LL{Spirals, Back, Parallax, 4, 2.4f, .85f, .45f, 3, -3}, LL{Stars, Full, Parallax, 80, .4f, .25f, .9f, 4, -1}});
	P("mars_colony", "Mars Colony", "Space", {0x1f0b05, 0x4a1d0d, 0xd9552a, 0xff9a5a, 0xffe0c2}, Accent, 4, false, true,
	  {LL{Skyline, Floor, Parallax, 14, 1.2f, .75f, .7f, 2, -3}, LL{Dunes, Back, Parallax, 6, 3.f, .88f, .4f, 1, -3}, LL{Stars, Top, Parallax, 40, .4f, .25f, .8f, 4, -1}});
	P("pulsar_beacon", "Pulsar Beacon", "Space", {0x02040d, 0x0a1a3a, 0x3bffd9, 0x7bb8ff, 0xe0fffa}, Strobe, 1, true, true,
	  {LL{Beams, Top, Static, 6, 2.6f, 1.f, .8f, 4, -3}, LL{Rings, Top, Static, 3, 3.f, 1.f, .7f, 2, -3}, LL{Stars, Full, Parallax, 70, .4f, .25f, .85f, 3, -1}});
	P("solar_eclipse", "Solar Eclipse", "Space", {0x050404, 0x1a0f0a, 0xff9a3a, 0xffd36b, 0xffffff}, Wash, 4, false, true,
	  {LL{Rings, Top, Static, 2, 4.f, 1.f, .8f, 2, -3}, LL{Beams, Top, Static, 10, 2.6f, 1.f, .5f, 3, -3}, LL{Stars, Full, Parallax, 40, .35f, .25f, .7f, 4, -1}});

	// ---------------- Dark (10) ----------------
	P("haunted_manor", "Haunted Manor", "Dark", {0x0a0710, 0x1f1330, 0x6b4a9c, 0xa88ad8, 0xe0d0ff}, Flicker, 1, false, true,
	  {LL{Skyline, Floor, Parallax, 12, 1.4f, .75f, .7f, 2, -3}, LL{Mist, Back, Parallax, 10, 3.f, .8f, .3f, 1, -3}, LL{Orbs, Full, Bob, 16, .5f, .3f, .85f, 4, -1}});
	P("gothic_cathedral", "Gothic Cathedral", "Dark", {0x0b0a10, 0x201a2e, 0x7a6a9a, 0xd0c0ff, 0xffe8b3}, Accent, 4, false, true,
	  {LL{Pillars, Back, Parallax, 20, 2.f, .75f, .65f, 2, -3}, LL{Beams, Top, Static, 8, 2.2f, 1.f, .45f, 4, -3}, LL{Mist, Floor, Parallax, 8, 3.f, .85f, .3f, 1, -3}});
	P("blood_moon", "Blood Moon", "Dark", {0x0d0203, 0x2a070a, 0xc2181f, 0xff5a4a, 0xffb0a0}, Accent, 4, true, true,
	  {LL{Rings, Top, Static, 1, 4.f, 1.f, .8f, 2, -3}, LL{Skyline, Floor, Parallax, 12, 1.3f, .75f, .6f, 1, -3}, LL{Embers, Full, Rise, 26, .4f, .25f, .8f, 3, -1}});
	P("graveyard_shift", "Graveyard Shift", "Dark", {0x07090d, 0x151d28, 0x4a6a7a, 0x9ac0cc, 0xd8ffff}, Breathe, 2, false, true,
	  {LL{Pillars, Floor, Parallax, 16, 1.2f, .75f, .7f, 2, -3}, LL{Mist, Floor, Parallax, 10, 3.f, .8f, .35f, 4, -3}, LL{Orbs, Full, Bob, 12, .6f, .3f, .8f, 3, -1}});
	P("the_void", "The Void", "Dark", {0x000000, 0x07070c, 0x2b2b44, 0x6a6a9a, 0xffffff}, Strobe, 4, false, true,
	  {LL{Stars, Full, Parallax, 40, .3f, .2f, .6f, 3, -3}, LL{Shards, Full, Bob, 12, 1.4f, .6f, .35f, 2, -3}, LL{Mist, Back, Parallax, 5, 3.4f, .9f, .2f, 1, -3}});
	P("nightmare_eyes", "Nightmare Eyes", "Dark", {0x0a0207, 0x240a1a, 0xff1a5a, 0x8a1a4a, 0xffd0e0}, Flicker, 1, true, true,
	  {LL{Orbs, Back, Bob, 26, 1.2f, .5f, .75f, 2, -3}, LL{Shards, Top, Parallax, 14, 1.4f, .6f, .6f, 3, -3}, LL{Mist, Floor, Parallax, 8, 3.f, .8f, .3f, 1, -3}});
	P("rainy_noir", "Rainy Noir", "Dark", {0x07090f, 0x141a26, 0x4a5a78, 0x93a4c4, 0xffd98a}, Offbeat, 2, false, true,
	  {LL{Rain, Full, Fall, 90, .6f, .3f, .7f, 3, -1}, LL{Skyline, Floor, Parallax, 16, 1.3f, .75f, .6f, 2, -3}, LL{Mist, Floor, Parallax, 8, 3.f, .8f, .3f, 4, -3}});
	P("catacombs", "Catacombs", "Dark", {0x0c0a08, 0x241d16, 0x8a7a5a, 0xd0c090, 0xffe0a0}, Flicker, 2, false, true,
	  {LL{Pillars, Back, Parallax, 18, 1.8f, .75f, .6f, 2, -3}, LL{Embers, Full, Rise, 20, .4f, .3f, .8f, 4, -1}, LL{Mist, Floor, Parallax, 8, 3.f, .8f, .3f, 1, -3}});
	P("witching_hour", "Witching Hour", "Dark", {0x0a0514, 0x211042, 0x9a3bff, 0x3bffa0, 0xe8c8ff}, Chase, 1, false, true,
	  {LL{Orbs, Full, Bob, 30, .6f, .35f, .85f, 3, -1}, LL{Spirals, Top, Static, 2, 2.6f, 1.f, .55f, 2, -3}, LL{Skyline, Floor, Parallax, 10, 1.3f, .75f, .6f, 1, -3}});
	P("abyss_below", "Abyss Below", "Dark", {0x01060c, 0x04182a, 0x1a6a8a, 0x3bd0c8, 0xb0fff5}, Breathe, 4, false, true,
	  {LL{Bubbles, Full, Rise, 50, .5f, .3f, .7f, 3, -1}, LL{Beams, Top, Static, 8, 2.8f, 1.f, .35f, 4, -3}, LL{Mist, Back, Parallax, 8, 3.4f, .85f, .3f, 2, -3}});

	// ---------------- Elemental (10) ----------------
	P("lava_cavern", "Lava Cavern", "Elemental", {0x140402, 0x3a0d05, 0xff4a0f, 0xffa31a, 0xffe08a}, Accent, 2, true, true,
	  {LL{Embers, Full, Rise, 50, .45f, .3f, .9f, 3, -1}, LL{Crystals, Floor, Parallax, 14, 1.3f, .75f, .7f, 2, -3}, LL{Mist, Floor, Parallax, 8, 3.f, .8f, .35f, 4, -3}});
	P("storm_clouds", "Storm Clouds", "Elemental", {0x0a0f1a, 0x1c2a40, 0x5a7aa8, 0xa8c0e8, 0xffffff}, Strobe, 4, true, true,
	  {LL{Mist, Top, Parallax, 14, 3.f, .7f, .55f, 2, -3}, LL{Rain, Full, Fall, 70, .6f, .3f, .7f, 3, -1}, LL{Bolts, Top, Static, 5, 1.6f, 1.f, .8f, 4, -3}});
	P("aurora_borealis", "Aurora Borealis", "Elemental", {0x030a14, 0x0a2a3a, 0x3bff9a, 0x7a5aff, 0xd0fff0}, Wash, 4, false, true,
	  {LL{Beams, Top, Bob, 14, 2.8f, .85f, .5f, 2, -3}, LL{Beams, Top, Bob, 10, 2.4f, .8f, .45f, 3, -3}, LL{Stars, Full, Parallax, 60, .35f, .25f, .8f, 4, -1}});
	P("ocean_depths", "Ocean Depths", "Elemental", {0x02101c, 0x06304a, 0x1a8ac0, 0x5adcff, 0xd8f8ff}, Breathe, 2, false, true,
	  {LL{Bubbles, Full, Rise, 55, .5f, .3f, .75f, 3, -1}, LL{Waves, Floor, Bob, 8, 1.4f, .7f, .6f, 2, -3}, LL{Beams, Top, Static, 8, 2.6f, 1.f, .35f, 4, -3}});
	P("crystal_cave", "Crystal Cave", "Elemental", {0x0a0818, 0x1d1540, 0x8a5aff, 0x5af0ff, 0xf0e0ff}, Chase, 1, false, true,
	  {LL{Crystals, Floor, Parallax, 20, 1.5f, .7f, .75f, 2, -3}, LL{Crystals, Top, Parallax, 16, 1.3f, .6f, .65f, 3, -3}, LL{Orbs, Full, Bob, 18, .4f, .3f, .9f, 4, -1}});
	P("thunder_bolt", "Thunder Bolt", "Elemental", {0x05060f, 0x141a38, 0xffe53b, 0x7ab0ff, 0xffffff}, Strobe, 2, true, true,
	  {LL{Bolts, Full, Static, 9, 1.8f, 1.f, .85f, 2, -3}, LL{Shards, Back, Bob, 14, 1.2f, .5f, .5f, 3, -3}, LL{Mist, Top, Parallax, 8, 3.f, .8f, .35f, 1, -3}});
	P("sandstorm", "Sandstorm", "Elemental", {0x24160a, 0x5a3c1a, 0xc98a3a, 0xf0c27a, 0xfff0d0}, Flicker, 2, false, false,
	  {LL{Mist, Full, Parallax, 14, 3.f, .6f, .5f, 2, -3}, LL{Pixels, Full, Fall, 70, .35f, .25f, .8f, 3, -1}, LL{Dunes, Floor, Parallax, 8, 2.2f, .75f, .6f, 1, -3}});
	P("glacier_wall", "Glacier Wall", "Elemental", {0x041423, 0x0f3a55, 0x8ad8ff, 0xe0f8ff, 0xffffff}, Accent, 4, false, true,
	  {LL{Pillars, Back, Parallax, 18, 2.f, .75f, .6f, 2, -3}, LL{Snow, Full, Fall, 40, .4f, .3f, .85f, 4, -1}, LL{Crystals, Floor, Parallax, 12, 1.3f, .7f, .7f, 3, -3}});
	P("wildfire", "Wildfire", "Elemental", {0x120502, 0x3a1005, 0xff3a0a, 0xffc21a, 0xfff2b0}, Offbeat, 1, true, true,
	  {LL{Embers, Full, Rise, 70, .5f, .3f, .9f, 3, -1}, LL{Shards, Floor, Rise, 20, 1.4f, .6f, .7f, 2, -3}, LL{Mist, Floor, Parallax, 8, 3.f, .8f, .35f, 4, -3}});
	P("whirlwind", "Whirlwind", "Elemental", {0x0a1418, 0x1c3a42, 0x6ad0c0, 0xc0fff0, 0xffffff}, Chase, 1, false, true,
	  {LL{Spirals, Top, Static, 3, 2.8f, 1.f, .6f, 2, -3}, LL{Leaves, Full, Fall, 36, .6f, .3f, .8f, 3, -1}, LL{Beams, Back, Parallax, 10, 2.4f, .8f, .35f, 1, -3}});

	// ---------------- Cyber (10) ----------------
	P("cyber_city", "Cyber City", "Cyber", {0x05030f, 0x140a30, 0xff2ad4, 0x2ad4ff, 0xffffff}, Pulse, 1, false, true,
	  {LL{Skyline, Floor, Parallax, 24, 1.5f, .75f, .75f, 2, -3}, LL{Skyline, Back, Parallax, 20, 1.2f, .85f, .45f, 3, -3}, LL{Rain, Full, Fall, 40, .5f, .3f, .7f, 4, -1}});
	P("neon_grid", "Neon Grid", "Cyber", {0x04010d, 0x14043a, 0xff2a8a, 0x2affff, 0xffe0f5}, Accent, 4, false, true,
	  {LL{Grid, Floor, Parallax, 6, 3.f, .75f, .7f, 2, -3}, LL{Grid, Back, Parallax, 5, 3.f, .85f, .4f, 3, -3}, LL{Orbs, Top, Static, 2, 3.f, 1.f, .7f, 4, -3}});
	P("hologram", "Hologram", "Cyber", {0x02101a, 0x06304a, 0x2affe0, 0x2a9aff, 0xe0ffff}, Flicker, 1, false, true,
	  {LL{Hexes, Back, Parallax, 20, 1.2f, .75f, .5f, 2, -3}, LL{Grid, Top, Parallax, 4, 3.f, .85f, .4f, 3, -3}, LL{Pixels, Full, Rise, 40, .35f, .3f, .8f, 4, -1}});
	P("glitch_signal", "Glitch Signal", "Cyber", {0x050505, 0x160a20, 0xff1a3a, 0x1affd0, 0xffffff}, Flicker, 1, true, true,
	  {LL{Bars, Full, Bob, 18, 1.3f, .5f, .6f, 2, -3}, LL{Pixels, Full, Bob, 60, .5f, .4f, .8f, 3, -1}, LL{Shards, Back, Parallax, 14, 1.4f, .7f, .45f, 1, -3}});
	P("circuit_board", "Circuit Board", "Cyber", {0x03120b, 0x0a3a1d, 0x2aff7a, 0xa0ffc0, 0xe0fff0}, Chase, 1, false, true,
	  {LL{Grid, Back, Parallax, 6, 2.6f, .8f, .5f, 2, -3}, LL{Pixels, Full, Parallax, 50, .45f, .4f, .85f, 3, -3}, LL{Bars, Floor, Parallax, 14, 1.2f, .7f, .6f, 4, -3}});
	P("data_stream", "Data Stream", "Cyber", {0x020a14, 0x07203a, 0x2a9aff, 0x2affb0, 0xe0f8ff}, Pulse, 1, false, true,
	  {LL{Pixels, Full, Fall, 90, .35f, .25f, .85f, 3, -1}, LL{Bars, Back, Parallax, 16, 1.2f, .75f, .5f, 2, -3}, LL{Grid, Floor, Parallax, 5, 3.f, .8f, .5f, 4, -3}});
	P("laser_show", "Laser Show", "Cyber", {0x04000a, 0x12003a, 0xff2aff, 0x2aff6a, 0xffffff}, Strobe, 1, true, true,
	  {LL{Beams, Top, Bob, 16, 3.f, .9f, .7f, 2, -3}, LL{Beams, Top, Bob, 12, 3.f, .85f, .6f, 3, -3}, LL{Orbs, Full, Bob, 18, .4f, .3f, .85f, 4, -1}});
	P("megacorp_tower", "Megacorp Tower", "Cyber", {0x06070f, 0x151a33, 0x5a7aff, 0xffb02a, 0xe8f0ff}, Accent, 2, false, true,
	  {LL{Skyline, Floor, Parallax, 20, 1.8f, .7f, .8f, 2, -3}, LL{Skyline, Back, Parallax, 16, 1.4f, .85f, .5f, 1, -3}, LL{Bars, Top, Static, 10, 1.4f, 1.f, .55f, 3, -3}});
	P("arcade_night", "Arcade Night", "Cyber", {0x090418, 0x240a4a, 0xff3ad0, 0xffe03a, 0xfff0ff}, Offbeat, 1, false, true,
	  {LL{Pixels, Full, Bob, 55, .6f, .4f, .85f, 2, -3}, LL{Bars, Floor, Parallax, 14, 1.3f, .7f, .65f, 3, -3}, LL{Orbs, Top, Static, 5, 1.6f, 1.f, .7f, 4, -3}});
	P("vapor_dream", "Vapor Dream", "Cyber", {0x1a0b2e, 0x4a1d6a, 0xff7ad9, 0x7affea, 0xfff0ff}, Wash, 4, false, true,
	  {LL{Rings, Top, Static, 2, 3.6f, 1.f, .7f, 2, -3}, LL{Grid, Floor, Parallax, 5, 3.f, .75f, .6f, 3, -3}, LL{Mist, Back, Parallax, 8, 3.f, .85f, .35f, 1, -3}});

	// ---------------- Retro / Pixel (10) ----------------
	P("retro_synthwave", "Retro Synthwave", "Retro", {0x12052a, 0x3a0a5a, 0xff3a9a, 0xffb02a, 0xfff0a0}, Pulse, 1, false, true,
	  {LL{Rings, Top, Static, 1, 4.f, 1.f, .85f, 3, -3}, LL{Grid, Floor, Parallax, 6, 3.f, .75f, .7f, 2, -3}, LL{Skyline, Back, Parallax, 10, 1.6f, .88f, .45f, 1, -3}});
	P("pixel_arcade", "Pixel Arcade", "Retro", {0x0a0a1f, 0x1c1c4a, 0xff4a4a, 0x4aff7a, 0xffffff}, Offbeat, 1, false, true,
	  {LL{Pixels, Full, Bob, 80, .55f, .4f, .9f, 2, -3}, LL{Bars, Floor, Parallax, 14, 1.2f, .7f, .65f, 3, -3}, LL{Stars, Top, Parallax, 40, .4f, .3f, .8f, 4, -1}});
	P("eight_bit_sky", "8-Bit Sky", "Retro", {0x3a7bd5, 0x6ab0f0, 0xffffff, 0xcfe8ff, 0xfff6a0}, Breathe, 2, false, false,
	  {LL{Mist, Top, Parallax, 12, 2.4f, .8f, .8f, 2, -3}, LL{Dunes, Floor, Parallax, 8, 1.6f, .75f, .8f, 3, -3}, LL{Pixels, Full, Bob, 20, .5f, .3f, .7f, 4, -1}});
	P("handheld_green", "Handheld Green", "Retro", {0x0f380f, 0x306230, 0x8bac0f, 0x9bbc0f, 0xc4e04a}, Accent, 4, false, true,
	  {LL{Pixels, Full, Bob, 70, .6f, .4f, .9f, 2, -3}, LL{Bars, Floor, Parallax, 14, 1.2f, .7f, .7f, 3, -3}, LL{Grid, Back, Parallax, 5, 3.f, .85f, .4f, 4, -3}});
	P("vhs_tape", "VHS Tape", "Retro", {0x0a0a14, 0x1a1a3a, 0xff3a5a, 0x3a9aff, 0xffffff}, Flicker, 1, true, true,
	  {LL{Bars, Full, Bob, 16, 1.4f, .5f, .5f, 2, -3}, LL{Pixels, Full, Bob, 50, .5f, .4f, .8f, 3, -1}, LL{Mist, Back, Parallax, 8, 3.f, .85f, .3f, 4, -3}});
	P("disco_floor", "Disco Floor", "Retro", {0x12051f, 0x3a0a4a, 0xff4ad0, 0x4aa8ff, 0xffffff}, Chase, 1, false, true,
	  {LL{Orbs, Top, Static, 3, 3.f, 1.f, .8f, 4, -3}, LL{Grid, Floor, Parallax, 7, 2.4f, .75f, .8f, 2, -3}, LL{Stars, Full, Bob, 50, .5f, .3f, .9f, 3, -1}});
	P("tron_legacy", "Tron Grid", "Retro", {0x000812, 0x00203a, 0x00e0ff, 0xff9a00, 0xe0ffff}, Accent, 2, false, true,
	  {LL{Grid, Floor, Parallax, 7, 3.f, .75f, .8f, 2, -3}, LL{Beams, Top, Static, 6, 2.6f, 1.f, .6f, 3, -3}, LL{Skyline, Back, Parallax, 14, 1.2f, .85f, .4f, 1, -3}});
	P("retro_sunset", "Retro Sunset", "Retro", {0x2a0a3a, 0x7a1a5a, 0xff6a3a, 0xffd03a, 0xfff0c0}, Wash, 4, false, true,
	  {LL{Rings, Top, Static, 1, 4.f, 1.f, .85f, 3, -3}, LL{Dunes, Floor, Parallax, 8, 2.f, .75f, .8f, 2, -3}, LL{Stars, Top, Parallax, 40, .4f, .3f, .8f, 4, -1}});
	P("cassette_deck", "Cassette Deck", "Retro", {0x1a1208, 0x3a2a14, 0xe08a3a, 0xffd08a, 0xfff0d0}, Pulse, 2, false, true,
	  {LL{Bars, Floor, Bob, 16, 1.3f, .7f, .7f, 2, -3}, LL{Rings, Top, Static, 2, 2.6f, 1.f, .6f, 3, -3}, LL{Pixels, Full, Rise, 30, .4f, .3f, .7f, 4, -1}});
	P("pixel_dungeon", "Pixel Dungeon", "Retro", {0x0a0806, 0x1f1a14, 0x8a6a4a, 0xd0a060, 0xffd070}, Flicker, 2, false, true,
	  {LL{Pillars, Back, Parallax, 16, 1.8f, .75f, .6f, 2, -3}, LL{Pixels, Full, Rise, 40, .5f, .3f, .85f, 4, -1}, LL{Grid, Floor, Parallax, 5, 3.f, .8f, .4f, 1, -3}});

	// ---------------- Abstract (10) ----------------
	P("geometric_waves", "Geometric Waves", "Abstract", {0x0a0f1f, 0x1a2a5a, 0x4a8aff, 0x8affd0, 0xe8f4ff}, Pulse, 1, false, true,
	  {LL{Waves, Back, Bob, 8, 1.6f, .7f, .6f, 2, -3}, LL{Waves, Floor, Bob, 6, 1.8f, .8f, .5f, 3, -3}, LL{Orbs, Top, Parallax, 14, .8f, .4f, .8f, 4, -1}});
	P("pulse_rings", "Pulse Rings", "Abstract", {0x07070f, 0x1a1a3a, 0xff5a8a, 0xffc05a, 0xffffff}, Pulse, 1, false, true,
	  {LL{Rings, Full, Static, 6, 2.2f, .6f, .75f, 2, -3}, LL{Rings, Back, Static, 8, 1.6f, .8f, .5f, 3, -3}, LL{Orbs, Full, Bob, 20, .4f, .3f, .85f, 4, -1}});
	P("spiral_tunnel", "Spiral Tunnel", "Abstract", {0x050510, 0x151540, 0x7a5aff, 0xff5ad0, 0xf0e8ff}, Chase, 1, false, true,
	  {LL{Spirals, Top, Static, 3, 3.f, 1.f, .8f, 2, -3}, LL{Spirals, Floor, Static, 3, 3.f, 1.f, .7f, 3, -3}, LL{Rings, Back, Parallax, 5, 2.4f, .8f, .4f, 1, -3}});
	P("equalizer", "Equalizer", "Abstract", {0x050a0f, 0x0f2a3a, 0x3affb0, 0xffe03a, 0xffffff}, Pulse, 1, false, true,
	  {LL{Bars, Floor, Bob, 24, 1.3f, .7f, .85f, 2, -3}, LL{Bars, Top, Bob, 18, 1.2f, .8f, .6f, 3, -3}, LL{Pixels, Full, Rise, 30, .4f, .3f, .7f, 4, -1}});
	P("kaleidoscope", "Kaleidoscope", "Abstract", {0x0a0518, 0x241048, 0xff4a9a, 0x4affd0, 0xfff0a0}, Chase, 1, false, true,
	  {LL{Hexes, Top, Static, 5, 2.4f, 1.f, .8f, 2, -3}, LL{Crystals, Full, Bob, 26, 1.f, .5f, .7f, 3, -3}, LL{Rings, Back, Parallax, 6, 2.f, .8f, .45f, 1, -3}});
	P("particle_storm", "Particle Storm", "Abstract", {0x04040a, 0x14143a, 0x5ad0ff, 0xff5a9a, 0xffffff}, Flicker, 1, true, true,
	  {LL{Pixels, Full, Fall, 110, .4f, .3f, .9f, 2, -1}, LL{Orbs, Full, Rise, 50, .5f, .4f, .8f, 3, -3}, LL{Stars, Back, Parallax, 40, .35f, .2f, .7f, 4, -3}});
	P("prism_beams", "Prism Beams", "Abstract", {0x050510, 0x10103a, 0xff4a4a, 0x4aff9a, 0xffffff}, Offbeat, 1, false, true,
	  {LL{Beams, Top, Bob, 18, 3.f, .9f, .6f, 2, -3}, LL{Beams, Top, Bob, 14, 3.f, .85f, .55f, 3, -3}, LL{Crystals, Floor, Parallax, 10, 1.3f, .7f, .6f, 4, -3}});
	P("shard_burst", "Shard Burst", "Abstract", {0x0a0a0f, 0x22222f, 0xff7a3a, 0x3aa8ff, 0xffffff}, Accent, 2, true, true,
	  {LL{Shards, Full, Bob, 40, 1.5f, .5f, .8f, 2, -3}, LL{Shards, Back, Parallax, 24, 1.2f, .75f, .5f, 3, -3}, LL{Pixels, Full, Rise, 30, .4f, .3f, .7f, 4, -1}});
	P("hex_hive", "Hex Hive", "Abstract", {0x0f0a05, 0x2a1d0a, 0xffb02a, 0xff7a2a, 0xfff0c0}, Chase, 1, false, true,
	  {LL{Hexes, Back, Parallax, 26, 1.4f, .75f, .6f, 2, -3}, LL{Hexes, Floor, Parallax, 14, 1.8f, .7f, .7f, 3, -3}, LL{Orbs, Full, Bob, 16, .4f, .3f, .85f, 4, -1}});
	P("ripple_pond", "Ripple Pond", "Abstract", {0x04121a, 0x0a3a4a, 0x4ad0ff, 0xa8f0ff, 0xffffff}, Breathe, 2, false, true,
	  {LL{Rings, Floor, Static, 8, 1.8f, .8f, .6f, 2, -3}, LL{Rings, Back, Static, 6, 2.4f, .85f, .4f, 3, -3}, LL{Bubbles, Full, Rise, 24, .4f, .3f, .7f, 4, -1}});

	// ---------------- Sweet (10) ----------------
	P("candy_land", "Candy Land", "Sweet", {0x2a1040, 0x6a2a7a, 0xff6ab0, 0x6af0ff, 0xfff0a0}, Pulse, 1, false, true,
	  {LL{Orbs, Full, Bob, 36, 1.f, .5f, .85f, 2, -3}, LL{Waves, Floor, Bob, 6, 1.8f, .75f, .7f, 3, -3}, LL{Pixels, Full, Fall, 30, .4f, .3f, .8f, 4, -1}});
	P("bubblegum_pop", "Bubblegum Pop", "Sweet", {0x3a1040, 0x8a2a7a, 0xff8ad0, 0xffd0f0, 0xffffff}, Offbeat, 1, false, true,
	  {LL{Bubbles, Full, Rise, 60, .8f, .4f, .85f, 2, -3}, LL{Orbs, Top, Parallax, 8, 2.f, .7f, .6f, 3, -3}, LL{Stars, Full, Bob, 24, .5f, .3f, .9f, 4, -1}});
	P("cotton_cloud", "Cotton Cloud", "Sweet", {0x1a2a5a, 0x4a6ab0, 0xffb0e0, 0xb0e0ff, 0xffffff}, Breathe, 4, false, false,
	  {LL{Mist, Top, Parallax, 14, 2.6f, .75f, .85f, 2, -3}, LL{Mist, Floor, Parallax, 10, 2.2f, .8f, .7f, 3, -3}, LL{Stars, Full, Bob, 24, .5f, .3f, .9f, 4, -1}});
	P("ice_cream_sundae", "Ice Cream", "Sweet", {0x2a1a1a, 0x6a3a3a, 0xff9ab0, 0xfff0c0, 0xffffff}, Accent, 4, false, true,
	  {LL{Orbs, Floor, Parallax, 14, 1.6f, .7f, .8f, 2, -3}, LL{Pixels, Full, Fall, 50, .4f, .3f, .85f, 3, -1}, LL{Dunes, Back, Parallax, 6, 3.f, .85f, .4f, 1, -3}});
	P("lemonade_stand", "Lemonade", "Sweet", {0x2a2a08, 0x6a6a14, 0xffe83a, 0xb0ff3a, 0xffffe0}, Pulse, 2, false, true,
	  {LL{Bubbles, Full, Rise, 46, .7f, .4f, .85f, 2, -3}, LL{Orbs, Floor, Bob, 12, 1.4f, .6f, .75f, 3, -3}, LL{Stars, Top, Bob, 22, .5f, .3f, .85f, 4, -1}});
	P("unicorn_sky", "Unicorn Sky", "Sweet", {0x2a1a5a, 0x6a4ab0, 0xff8ae0, 0x8affe8, 0xfff0ff}, Wash, 4, false, true,
	  {LL{Beams, Top, Bob, 14, 3.f, .9f, .6f, 2, -3}, LL{Stars, Full, Bob, 50, .5f, .3f, .95f, 4, -1}, LL{Mist, Back, Parallax, 8, 3.f, .85f, .4f, 3, -3}});
	P("macaron_tower", "Macarons", "Sweet", {0x2a1a24, 0x5a3a48, 0xffb0c0, 0xc0f0d0, 0xfff0f0}, Chase, 2, false, true,
	  {LL{Orbs, Floor, Parallax, 18, 1.5f, .7f, .85f, 2, -3}, LL{Orbs, Back, Parallax, 14, 1.2f, .8f, .55f, 3, -3}, LL{Pixels, Full, Fall, 30, .4f, .3f, .8f, 4, -1}});
	P("strawberry_milk", "Strawberry Milk", "Sweet", {0x3a1a2a, 0x8a3a5a, 0xffa0c0, 0xfff0f4, 0xffffff}, Breathe, 2, false, true,
	  {LL{Mist, Back, Parallax, 12, 3.f, .8f, .5f, 2, -3}, LL{Bubbles, Full, Rise, 34, .6f, .35f, .85f, 3, -1}, LL{Leaves, Top, Fall, 20, .6f, .35f, .8f, 4, -3}});
	P("jellybean_jar", "Jellybeans", "Sweet", {0x1a0f2a, 0x3a2a5a, 0xff5a5a, 0x5aff8a, 0xffe05a}, Offbeat, 1, false, true,
	  {LL{Orbs, Full, Bob, 50, .9f, .5f, .9f, 2, -3}, LL{Orbs, Full, Bob, 40, .7f, .4f, .9f, 3, -3}, LL{Stars, Top, Bob, 20, .5f, .3f, .8f, 4, -1}});
	P("honey_hive", "Honey Hive", "Sweet", {0x2a1a05, 0x6a440a, 0xffc21a, 0xffe08a, 0xfff6d0}, Chase, 2, false, true,
	  {LL{Hexes, Back, Parallax, 22, 1.4f, .75f, .65f, 2, -3}, LL{Bubbles, Floor, Rise, 22, .7f, .4f, .8f, 3, -3}, LL{Mist, Back, Parallax, 6, 3.f, .85f, .3f, 4, -3}});

	// ---------------- Industrial (10) ----------------
	P("steampunk_gears", "Steampunk Gears", "Industrial", {0x140c05, 0x3a2410, 0xc0803a, 0xe8c07a, 0xffe8b0}, Pulse, 2, false, true,
	  {LL{Gears, Back, Parallax, 14, 2.f, .75f, .6f, 2, -3}, LL{Gears, Floor, Parallax, 8, 2.6f, .7f, .7f, 3, -3}, LL{Mist, Top, Parallax, 8, 3.f, .8f, .35f, 4, -3}});
	P("factory_floor", "Factory Floor", "Industrial", {0x0c0c10, 0x24242c, 0x8a8a9a, 0xffb02a, 0xffe0a0}, Offbeat, 1, false, true,
	  {LL{Pillars, Back, Parallax, 18, 1.8f, .75f, .6f, 2, -3}, LL{Gears, Top, Parallax, 8, 1.8f, .7f, .6f, 3, -3}, LL{Embers, Floor, Rise, 24, .4f, .3f, .85f, 4, -1}});
	P("rust_belt", "Rust Belt", "Industrial", {0x140a05, 0x34190a, 0xa84a1a, 0xd08a4a, 0xffc890}, Flicker, 2, false, true,
	  {LL{Skyline, Floor, Parallax, 16, 1.5f, .75f, .7f, 2, -3}, LL{Mist, Floor, Parallax, 10, 3.f, .8f, .35f, 1, -3}, LL{Embers, Full, Rise, 16, .4f, .3f, .8f, 4, -1}});
	P("reactor_core", "Reactor Core", "Industrial", {0x02100a, 0x07301a, 0x3aff6a, 0xb0ff3a, 0xf0ffd0}, Accent, 2, true, true,
	  {LL{Rings, Top, Static, 2, 3.2f, 1.f, .8f, 2, -3}, LL{Bars, Floor, Parallax, 14, 1.3f, .7f, .7f, 3, -3}, LL{Orbs, Full, Bob, 20, .45f, .3f, .9f, 4, -1}});
	P("foundry_sparks", "Foundry Sparks", "Industrial", {0x0c0604, 0x2a140a, 0xff7a1a, 0xffc04a, 0xffe8b0}, Strobe, 2, true, true,
	  {LL{Embers, Full, Fall, 80, .4f, .3f, .95f, 3, -1}, LL{Pillars, Back, Parallax, 14, 1.8f, .75f, .6f, 2, -3}, LL{Gears, Top, Parallax, 6, 2.4f, .7f, .55f, 1, -3}});
	P("clock_tower", "Clock Tower", "Industrial", {0x0a0a14, 0x20203a, 0xc0a05a, 0xe8d49a, 0xfff0c0}, Pulse, 2, false, true,
	  {LL{Gears, Top, Static, 5, 3.f, .9f, .7f, 2, -3}, LL{Pillars, Back, Parallax, 14, 1.8f, .75f, .55f, 1, -3}, LL{Rings, Top, Static, 2, 3.f, 1.f, .6f, 3, -3}});
	P("mine_shaft", "Mine Shaft", "Industrial", {0x0a0806, 0x211a12, 0x8a6a3a, 0xc8a060, 0xffd070}, Flicker, 2, false, true,
	  {LL{Pillars, Back, Parallax, 20, 1.6f, .75f, .55f, 2, -3}, LL{Crystals, Floor, Parallax, 10, 1.2f, .7f, .7f, 3, -3}, LL{Embers, Full, Rise, 20, .4f, .3f, .85f, 4, -1}});
	P("shipyard_dusk", "Shipyard Dusk", "Industrial", {0x10162a, 0x2a3a5a, 0xff8a4a, 0x7aa8d8, 0xffd0a0}, Wash, 4, false, true,
	  {LL{Skyline, Floor, Parallax, 16, 1.6f, .75f, .75f, 2, -3}, LL{Mist, Floor, Parallax, 8, 3.f, .8f, .4f, 3, -3}, LL{Stars, Top, Parallax, 30, .4f, .3f, .8f, 4, -1}});
	P("subway_tunnel", "Subway Tunnel", "Industrial", {0x08080c, 0x1a1a24, 0x5a6a8a, 0xffd23a, 0xfff6c0}, Chase, 1, false, true,
	  {LL{Pillars, Back, Parallax, 24, 1.4f, .7f, .55f, 2, -3}, LL{Bars, Top, Parallax, 14, 1.2f, .8f, .65f, 3, -3}, LL{Pixels, Full, Fall, 24, .35f, .3f, .7f, 4, -1}});
	P("scrapyard_sunset", "Scrapyard Sunset", "Industrial", {0x1a0f1a, 0x4a2a3a, 0xff7a4a, 0xc0a0a0, 0xffd8b0}, Accent, 4, false, true,
	  {LL{Shards, Floor, Parallax, 22, 1.4f, .75f, .7f, 2, -3}, LL{Skyline, Back, Parallax, 12, 1.4f, .85f, .45f, 1, -3}, LL{Rings, Top, Static, 1, 3.6f, 1.f, .7f, 3, -3}});

	// ---------------- Fantasy / Seasonal (10) ----------------
	P("winter_wonderland", "Winter Wonderland", "Fantasy", {0x0c1a33, 0x244a7a, 0xd0ecff, 0x8ac8ff, 0xffffff}, Breathe, 2, false, true,
	  {LL{Snow, Full, Fall, 90, .45f, .3f, .9f, 2, -1}, LL{Crystals, Floor, Parallax, 12, 1.4f, .7f, .7f, 3, -3}, LL{Stars, Top, Parallax, 40, .4f, .3f, .8f, 4, -1}});
	P("halloween_night", "Halloween Night", "Fantasy", {0x0f0518, 0x2a0f3a, 0xff7a1a, 0x9a3aff, 0xffe0a0}, Flicker, 1, false, true,
	  {LL{Skyline, Floor, Parallax, 12, 1.3f, .75f, .7f, 2, -3}, LL{Rings, Top, Static, 1, 3.8f, 1.f, .8f, 3, -3}, LL{Orbs, Full, Bob, 24, .5f, .3f, .85f, 4, -1}});
	P("christmas_eve", "Christmas Eve", "Fantasy", {0x0a1a14, 0x1a3a2a, 0xff3a3a, 0x3aff7a, 0xfff0b0}, Chase, 1, false, true,
	  {LL{Snow, Full, Fall, 70, .5f, .3f, .9f, 4, -1}, LL{Orbs, Top, Bob, 20, .8f, .5f, .85f, 2, -3}, LL{Pillars, Floor, Parallax, 10, 1.4f, .75f, .6f, 3, -3}});
	P("firefly_night", "Firefly Night", "Fantasy", {0x050c10, 0x0f2a24, 0xc0ff3a, 0x3affb0, 0xf0ffb0}, Breathe, 2, false, true,
	  {LL{Orbs, Full, Bob, 60, .45f, .35f, .95f, 4, -1}, LL{Vines, Top, Parallax, 14, 1.1f, .55f, .55f, 2, -3}, LL{Mist, Floor, Parallax, 8, 3.f, .8f, .3f, 1, -3}});
	P("dragon_lair", "Dragon Lair", "Fantasy", {0x120505, 0x3a0f0a, 0xd0301a, 0xffb02a, 0xffe0a0}, Accent, 2, true, true,
	  {LL{Crystals, Floor, Parallax, 14, 1.5f, .75f, .7f, 2, -3}, LL{Embers, Full, Rise, 50, .45f, .3f, .9f, 3, -1}, LL{Pillars, Back, Parallax, 12, 1.8f, .75f, .5f, 1, -3}});
	P("fairy_glen", "Fairy Glen", "Fantasy", {0x0a1220, 0x1d3a4a, 0xff9ae0, 0x9affd8, 0xffffff}, Chase, 1, false, true,
	  {LL{Orbs, Full, Bob, 46, .5f, .35f, .95f, 4, -1}, LL{Leaves, Top, Fall, 20, .6f, .35f, .8f, 2, -3}, LL{Mist, Back, Parallax, 8, 3.f, .85f, .35f, 3, -3}});
	P("enchanted_castle", "Enchanted Castle", "Fantasy", {0x0c0a20, 0x2a2058, 0x8a7aff, 0xffd86a, 0xfff0d0}, Accent, 4, false, true,
	  {LL{Skyline, Floor, Parallax, 14, 1.8f, .75f, .75f, 2, -3}, LL{Stars, Top, Parallax, 60, .4f, .25f, .9f, 4, -1}, LL{Beams, Top, Static, 6, 2.4f, 1.f, .4f, 3, -3}});
	P("pirate_cove", "Pirate Cove", "Fantasy", {0x06141a, 0x0f3a44, 0xd0a04a, 0x4ac0c8, 0xfff0c0}, Offbeat, 2, false, true,
	  {LL{Waves, Floor, Bob, 8, 1.6f, .75f, .7f, 2, -3}, LL{Stars, Top, Parallax, 50, .4f, .25f, .85f, 4, -1}, LL{Skyline, Back, Parallax, 8, 1.6f, .85f, .45f, 1, -3}});
	P("carnival_lights", "Carnival Lights", "Fantasy", {0x14051f, 0x3a0f4a, 0xff3a3a, 0xffd83a, 0xfff0ff}, Strobe, 1, false, true,
	  {LL{Orbs, Top, Bob, 30, .9f, .5f, .9f, 2, -3}, LL{Bars, Floor, Parallax, 12, 1.3f, .7f, .7f, 3, -3}, LL{Stars, Full, Bob, 40, .5f, .3f, .9f, 4, -1}});
	P("lantern_festival", "Lantern Festival", "Fantasy", {0x120a1a, 0x3a1a3a, 0xff5a3a, 0xffc03a, 0xfff0c0}, Wash, 4, false, true,
	  {LL{Orbs, Full, Rise, 40, 1.1f, .4f, .9f, 2, -3}, LL{Mist, Back, Parallax, 8, 3.f, .85f, .3f, 1, -3}, LL{Stars, Top, Parallax, 40, .4f, .25f, .85f, 4, -1}});

	return v;
}

std::vector<Preset> const& builtinPresets() {
	static std::vector<Preset> const presets = build();
	return presets;
}

Preset const* findPreset(std::string const& id) {
	static std::unordered_map<std::string, size_t> index = [] {
		std::unordered_map<std::string, size_t> m;
		auto const& p = builtinPresets();
		for (size_t i = 0; i < p.size(); ++i) m[p[i].id] = i;
		return m;
	}();
	auto it = index.find(id);
	if (it == index.end()) return nullptr;
	return &builtinPresets()[it->second];
}

} // namespace ad
