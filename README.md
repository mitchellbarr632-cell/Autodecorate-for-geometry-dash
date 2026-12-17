# Auto Decorate (Geode mod)

One-click decoration for the Geometry Dash editor: 100 built-in presets, each with background layers and beat-synced lighting.

## Using it
Open the editor and press the **Deco** button (next to the undo/redo buttons). The popup is compact (380 x 264) and split into three tabs.

**Left side (always visible)**
- **Scene preview:** a drawn picture of what the chosen preset should look like, with a little fake gameplay (player, blocks, a spike) in front so you can judge readability. The preview flashes on the preset's lighting rhythm, using your BPM.
- **Level map:** a strip showing your whole level: the blue band is the height of the gameplay path, coloured ticks are portals (green cube, pink ship, red ball, orange UFO, cyan wave, grey robot, purple spider, yellow swing, blue gravity, white speed), and white lines are your section boundaries.
- **Preset picker:** arrows, **Random**, or **Surprise me**.

**Basics tab:** intensity (Minimal / Balanced / Full), colors (the preset's own, Match level, or Blend), background detail (Normal / Rich / Max), seed + dice, and variation.

**Style tab:** style transfer. Take colors, shapes and lighting from three different presets, shift hue and density, and save the result as a custom preset.

**Sync tab:** beat sync on/off, BPM and offset, **Follow portals and path height**, the sections editor, and custom preset reload/folder.

Each generation is one editor action, so a single Undo (Ctrl+Z) removes all of it.

## Following the level instead of one line
- Decoration is placed relative to the gameplay **at that x position**: sky decoration rides above the local ceiling, "mid" decoration fills the space around the path, and ground-standing shapes grow taller where the path is elevated.
- **Backdrop layers** (mountains, clouds, skylines, nebulae and so on) fill the whole screen height behind the level and are kept dim so gameplay stays readable.
- **Portals are read from your level:**
  - Gamemode portals recolor the decoration (each mode gets its own hue shift) and flash the lights.
  - Ship, UFO, wave and swing sections are treated as tunnels, so the ceiling and floor edges get glowing trim that pulses with the beat.
  - Speed, gravity, size and dual portals give accent pulses. Speed portals are also built into the beat timing.

## More background
- 5 new shapes: mountains, clouds, trees, lanterns, constellations.
- **Background detail** adds themed layers on top of each preset: a far backdrop, a mid layer around the path and a near particle layer. Rich adds two sets, Max adds four (up to 12 extra layers).
- The object budget (default 8000, up to 60000 in settings) is shared fairly: each section gets a share by length, and each layer gets an equal slice, so one layer can't use it all. Raise the budget for long levels.

## Gameplay safety
- Every generated block has its hitbox disabled (no-touch), so decoration can never kill the player.
- The level is scanned first. Decoration is not placed within *Safety margin* blocks of existing objects (default 2). Top-band decoration goes above your highest object.
- Flash overlays sit on a back layer (B3), behind gameplay blocks.
- An **Object budget** setting (default 8000) caps objects + triggers per generation. Lighting and portal effects get a quarter of each section's share.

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
- motif: Stars Orbs Rain Snow Embers Vines Pillars Skyline Waves Rings Shards Grid Bars Bubbles Leaves Gears Crystals Bolts Dunes Mist Spirals Pixels Hexes Beams Mountains Clouds Trees Lanterns Constellations
- light: Pulse Strobe Breathe Chase Offbeat Accent Wash Flicker
- motion: Static Parallax Bob Fall Rise
- band: Top (above the local ceiling), Back (full-height backdrop), Floor (grows from the ground), Mid (around the path), Full (particles over the screen)
- slot: 0-4 palette index used for the layer's color.

## Building
1. Install the Geode CLI and SDK, and set `GEODE_SDK`.
2. `geode build` in this folder, or use the GitHub workflow in `.github/workflows/build.yml` (push to a GitHub repo and it builds Windows, macOS and Android).
3. `mod.json` pins `"geode": "6.1.0"`. Change it to match the Geode version you have installed.

## Known limits
- Written against the 2.2091 bindings. The v1.0 code compiled on Windows and Android in GitHub Actions, but it has **not been run in-game**. The engine logic was run against a fake level here (all 100 presets generate and preview with no failures), but trigger property IDs, the camera-follow parallax trick and the popup layout are the most likely things to need small fixes.
- The path profile is best-effort: trigger objects are filtered by a built-in ID list, so unusual triggers can skew it.
- Gravity and mirror portals currently only cause accent pulses; they do not flip the decoration.
- The mod uses channels 800-804 and groups from 3000 upward (changeable in settings). If your level already uses them, move the bases.
- Decoration is built from basic blocks and slabs, so it works without extra object packs, but it is geometric rather than hand-drawn.
