# Auto Decorate (Geode mod)

One-click decoration for the Geometry Dash editor: 100 built-in presets, each with background layers and beat-synced lighting.

## Using it
Open the editor and press the **Deco** button (next to the undo/redo buttons).

| Control | What it does |
|---|---|
| Preset | Pick one of 100 presets, or **Surprise me**. Surprise me avoids the last 20 presets you used, so different levels get different looks. |
| Intensity | Minimal / Balanced / Full: object density, how often lights fire, and whether camera shake is allowed (Full only). |
| Colors | **Preset** uses the preset's palette. **Match level** rotates the palette toward your level's existing background/ground hue. **Blend** does about half of that. |
| Beat sync | Enter the song's BPM (and an offset in ms if the first beat isn't at 0). Light events land on the beat and follow speed portals. With no BPM it falls back to a steady 120 BPM rhythm. |
| Seed / Variation | Same seed = same result. Variation jitters hue, density, shapes and lighting so one preset never looks identical twice. |
| Style transfer | Take **colors**, **shapes/motion** and **lighting** from three different presets, then shift hue and density. |
| Sections | Up to 5 sections, each with its own preset and intensity. Palette fades into the next section about a second before the boundary. |
| Save preset | Saves the current (style-transferred) preset as JSON in the mod's `presets` folder. |
| Reload / Folder | Reload custom presets, or open the folder. |

Each generation is one editor action, so a single Undo (Ctrl+Z) removes all of it.

## Gameplay safety
- Every generated block has its hitbox disabled (no-touch), so decoration can never kill the player.
- The level is scanned first. Decoration is not placed within *Safety margin* blocks of existing objects (default 2). Top-band decoration goes above your highest object.
- Flash overlays sit on a back layer (B3), behind gameplay blocks.
- An **Object budget** setting (default 3000) caps objects + triggers per generation, with lighting built first so it keeps priority.

## Custom presets
Drop `.json` files in the `presets` folder (use the Folder button). Format:

```json
{
  "id": "my_preset", "name": "My Preset", "category": "Custom",
  "palette": ["#0a0a14", "#1a1a3a", "#ff3a5a", "#3a9aff", "#ffffff"],
  "light": "Pulse", "lightEvery": 1, "shake": false, "darkBg": true,
  "layers": [
    {"motif": "Stars", "band": "Full", "motion": "Parallax", "count": 60,
     "scale": 0.5, "parallax": 0.3, "alpha": 0.9, "slot": 4, "z": -3}
  ]
}
```
Palette order: background, accent, deco 1, deco 2, light.
- motif: Stars Orbs Rain Snow Embers Vines Pillars Skyline Waves Rings Shards Grid Bars Bubbles Leaves Gears Crystals Bolts Dunes Mist Spirals Pixels Hexes Beams
- light: Pulse Strobe Breathe Chase Offbeat Accent Wash Flicker
- motion: Static Parallax Bob Fall Rise
- band: Top Back Floor Full
- slot: 0-4 palette index used for the layer's color.

## Building
1. Install the Geode CLI and SDK, and set `GEODE_SDK`.
2. `geode build` in this folder, or use the GitHub workflow in `.github/workflows/build.yml` (push to a GitHub repo and it builds Windows, macOS and Android).
3. `mod.json` pins `"geode": "6.1.0"`. Change it to match the Geode version you have installed.

## Known limits
- Written against the 2.2091 bindings, and **not yet run in-game**. Trigger property IDs and the camera-follow parallax trick are the most likely things to need small fixes.
- The mod uses channels 800-804 and groups from 3000 upward (changeable in settings). If your level already uses them, move the bases.
- Decoration is built from basic blocks and slabs, so it works without extra object packs, but it is geometric rather than hand-drawn.
