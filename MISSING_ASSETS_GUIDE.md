# Missing Assets & External Props Guide

The project runs **100% out of the box** without external files: missing textures automatically generate themed 64×64 mipmapped procedural textures (`TextureManager`), and missing audio files log a warning and continue silently (`AudioManager`).

Drop optional real assets into the folders below to upgrade the visuals and sound immediately.

---

## Quick-Start Guide

1. **Create asset folders** beside the `.vcxproj` (or in your runtime working directory):
   - `assets/textures/` — `.png` or `.jpg` images (**activate automatically**, no code edits required).
   - `assets/audio/` — `.wav` (SFX & loops) or `.mp3` (ambient music via `mciSendStringA`) (**activate automatically**, no code edits required).
   - `assets/models/` — Wavefront `.obj` files (**small decorative props only**).
2. **To enable an optional `.obj` prop:**
   - Save the `.obj` file to its target path from Table 1.
   - Search `src/` for the matching `[EXTERNAL MODEL SLOT: ...]` tag.
   - Uncomment the member variable in the `.h` file, the `ObjModelLoader::loadModel(...)` call in `init()`, and the `ObjModelLoader::renderModel(...)` call in `renderOpaque()`.
   - Rebuild.

> **University Course Compliance Rule:** All main buildings, rooms, interiors, walls, terrain, dock, submarine hull, and structures are built **manually in OpenGL 2.1 code**. External `.obj` models are strictly reserved for **small decorative props** (chairs, lamps, fish, burgers, crates, steering helm).

---

## Table 1 — Optional Small Decorative 3D Props (`.obj`)

| Slot Tag | Description | Target Path | Free Download Sites & Search Keywords | Exact `.cpp` File & Function |
|---|---|---|---|---|
| `Z1_ARMCHAIR_PROP` | Small living-room armchair prop | `assets/models/armchair.obj` | Sketchfab / Poly Pizza / Free3D — `"low poly armchair obj"` | `src/Zones/Zone1_Houses/HousesZone.cpp` (`init`, `renderOpaque`) |
| `Z1_LAMP_PROP` | Small bedside table lamp prop | `assets/models/lamp.obj` | Sketchfab / Poly Pizza / Free3D — `"table lamp low poly obj"` | `src/Zones/Zone1_Houses/HousesZone.cpp` (`init`, `renderOpaque`) |
| `Z2_KRABBY_PATTY_PROP` | Burger / Krabby Patty prop for counter | `assets/models/krabby_patty.obj` | Sketchfab / Free3D — `"hamburger low poly obj"` | `src/Zones/Zone2_KrustyKrab/KrustyKrabZone.cpp` (`init`, `renderOpaque`) |
| `Z2_BARREL_CHAIR_PROP` | Wooden barrel stool / chair prop | `assets/models/barrel_chair.obj` | Poly Pizza / Free3D — `"wooden barrel stool obj"` | `src/Zones/Zone2_KrustyKrab/KrustyKrabZone.cpp` (`init`, `renderOpaque`) |
| `Z3_CORAL_PROP` | Decorative small reef coral cluster | `assets/models/coral_prop.obj` | Sketchfab / Free3D — `"coral reef low poly obj"` | `src/Zones/Zone3_JellyfishPark/ParkZone.cpp` (`init`, `renderOpaque`) |
| `Z3_FISH_PROP` | Small animated swimming fish prop | `assets/models/fish_prop.obj` | Sketchfab / Poly Pizza — `"cartoon fish low poly obj"` | `src/Zones/Zone3_JellyfishPark/ParkZone.cpp` (`init`, `renderOpaque`) |
| `Z4_CRATE_PROP` | Wooden harbor cargo crate prop | `assets/models/crate.obj` | Poly Pizza / OpenGameArt — `"wooden crate low poly obj"` | `src/Zones/Zone4_Harbor/HarborZone.cpp` (`init`, `renderOpaque`) |
| `Z4_HELM_PROP` | Ship / submarine steering wheel prop | `assets/models/helm_wheel.obj` | Sketchfab / Free3D — `"ship steering wheel helm obj"` | `src/Zones/Zone4_Harbor/HarborZone.cpp` (`init`, `renderOpaque`) |

---

## Table 2 — Textures (`.png` / `.jpg`, Activate Automatically)

| Name | Target Path | Resolution / Tiling Style | Free Download Sites & Search Keywords | Used In |
|---|---|---|---|---|
| Sandy Seabed | `assets/textures/sand.png` | 512×512 seamless tileable | Poly Haven / ambientCG / OpenGameArt — `"sand seamless texture"` | `Terrain` |
| Pineapple Skin | `assets/textures/pineapple.png` | 512×512 seamless tileable | OpenGameArt / Pixabay — `"pineapple skin texture"` | `Zone1_Houses` |
| Interior Wallpaper | `assets/textures/interior_wall.png` | 512×512 seamless tileable | ambientCG / OpenGameArt — `"light blue wall texture seamless"` | `Zone1_Houses`, `Zone3_JellyfishPark` |
| Wood Planks | `assets/textures/wood.png` | 512×512 seamless tileable | Poly Haven / ambientCG — `"wood planks seamless"` | `Zone1_Houses`, `Zone2_KrustyKrab`, `Zone3_JellyfishPark`, `Zone4_Harbor` |
| Krusty Krab Siding | `assets/textures/krusty_krab_exterior.png` | 512×512 seamless tileable | ambientCG / OpenGameArt — `"red brown weathered wood planks"` | `Zone2_KrustyKrab` |
| Kitchen Tile | `assets/textures/kitchen_tile.png` | 512×512 seamless tileable | Poly Haven / ambientCG — `"checkerboard ceramic tile seamless"` | `Zone2_KrustyKrab` |
| Rock / Stone | `assets/textures/rock.png` | 512×512 seamless tileable | Poly Haven / ambientCG — `"grey stone rock seamless"` | `Terrain` paths, `Zone1_Houses`, `Zone3_JellyfishPark` |
| Coral Surface | `assets/textures/coral.png` | 512×512 seamless tileable | Pixabay / OpenGameArt — `"pink coral texture seamless"` | `Zone3_JellyfishPark` |
| Jellyfish Bell | `assets/textures/jellyfish.png` | 512×512 radial / soft glow | OpenGameArt / Pixabay — `"pink translucent jellyfish glow"` | `Zone3_JellyfishPark` |
| Metal Rivets | `assets/textures/metal.png` | 512×512 seamless tileable | ambientCG / Poly Haven — `"riveted steel plate seamless"` | `Zone1_Houses`, `Zone2_KrustyKrab`, `Zone3_JellyfishPark`, `Zone4_Harbor` |
| Submarine Hull | `assets/textures/submarine_hull.png` | 512×512 seamless tileable | ambientCG / OpenGameArt — `"yellow painted metal rivets"` | `Zone4_Harbor` |
| Rocket Body | `assets/textures/rocket.png` | 512×512 seamless tileable | ambientCG / OpenGameArt — `"white brushed metal panel"` | `SineRocket` |

---

## Table 3 — Audio Files (`.wav` / `.mp3`, Activate Automatically)

`AudioManager` plays looping music via `mciSendStringA` and short one-shot SFX via `PlaySoundA(..., SND_ASYNC)` so SFX never interrupt the ambient music loop.

| Name | Target Path | Channel | Free Download Sites & Search Keywords | Used In & Trigger Event |
|---|---|---|---|---|
| Global Ambient Underwater | `assets/audio/ambient_underwater.mp3` *(or `.wav`)* | MCI Loop | Freesound.org / Pixabay Audio — `"underwater ambience bubbles loop"` | `WorldManager::init()` (starts at launch) |
| Rocket Launch SFX | `assets/audio/rocket_launch.wav` | PlaySound SFX | Freesound.org / Mixkit — `"rocket launch whoosh sfx wav"` | `SineRocket::launch()` (press `'R'`) |
| Door / Hatch SFX | `assets/audio/door_open.wav` | PlaySound SFX | Freesound.org / Mixkit — `"metal hatch door open sfx wav"` | Zones 1–4 doors & submarine hatch (press `'E'`) |
| Zone 1 Interior Ambience | `assets/audio/zone1_interior.wav` | MCI Loop | Freesound.org — `"cozy room underwater hum loop"` | `HousesZone` (when door opened / inside house) |
| Zone 2 Kitchen Sizzling | `assets/audio/zone2_cooking.wav` | MCI Loop | Freesound.org — `"grill sizzling frying loop wav"` | `KrustyKrabZone` (when kitchen door open / nearby) |
| Zone 3 Jellyfish Buzz | `assets/audio/zone3_jellyfish.wav` | MCI Loop | Freesound.org — `"electric hum buzz loop wav"` | `ParkZone` (proximity volume near jellyfish) |
| Zone 4 Submarine Engine | `assets/audio/zone4_submarine.wav` | MCI Loop | Freesound.org — `"submarine engine sonar hum loop"` | `HarborZone` (while seated inside submarine) |
