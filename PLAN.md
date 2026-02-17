# Storm Courier - Completion Plan for Sonnet

## Current State Summary

**18 headers** exist with clean APIs. **8 source files** exist. However, there are **critical API mismatches** between the headers (what main.c calls) and several implementations (what the .c files actually export). These must be fixed alongside creating the missing files.

---

## PHASE 1: Fix API Mismatches (MUST DO FIRST)

The agents that wrote the `.c` files diverged from the header contracts. main.c calls specific function signatures that don't match.

### Agent 1A: Fix mission_system.c (rewrite)

The existing `src/game/systems/mission_system.c` has a completely different internal API than what `include/game/systems/mission_system.h` and `main.c` expect.

**Header declares (what main.c calls):**
```c
void InitMissions(MissionState *state);
void GenerateMissions(MissionState *state, int reputation);
bool StartMission(MissionState *state, int index);
void CompleteMission(MissionState *state);
void FailMission(MissionState *state);
const Mission *GetCurrentMission(const MissionState *state);
int CalculatePayout(const MissionState *state, float time, float condition, float exposure);
```

**Current .c file implements:**
```c
void InitMissions(void);                    // WRONG: no MissionState* param
void GenerateMissions(int reputation);       // WRONG: no MissionState* param
void StartMission(int index);               // WRONG: no MissionState* param
void CompleteMission(void);                 // WRONG: no MissionState* param
void FailMission(void);                     // WRONG: no MissionState* param
const Mission *GetActiveMission(void);       // WRONG: wrong name, wrong sig
// Also has internal MissionState/MissionTemplate types that conflict with header
```

**Fix:** Rewrite mission_system.c to match the header exactly. The MissionState struct is defined in the header. Functions take `MissionState*`. The Mission struct in the header has these fields: type (MissionType), difficulty (MissionDifficulty), package_type (PackageType), storm_level, time_limit, base_payout, risk_multiplier, description[256], pickup_point, delivery_point, completed.

Remove the internal MissionDifficulty redefinition (it's already in the header as DIFF_MILD, DIFF_SEVERE, DIFF_CATASTROPHIC). Remove the internal MissionState redefinition. Remove MissionTemplate - just use Mission directly.

Keep the mission generation logic but adapt it to use the header's types and MissionState struct. Keep the delivery_locations array. Keep RandRange/RandFloat helpers.

The MissionState in the header has: available_missions[8], available_count, current_mission (Mission*), mission_timer, total_exposure_time, distance_traveled, reputation, currency.

### Agent 1B: Fix progression_system.c (rewrite)

The existing `src/game/systems/progression_system.c` has a completely different API than what `include/game/systems/progression_system.h` and `main.c` expect.

**Header declares (what main.c calls):**
```c
void InitProgression(ProgressionState *state);
SuitUpgrade GetSuitUpgrade(int level);
AnchorUpgrade GetAnchorUpgrade(int level);
bool PurchaseSuitUpgrade(ProgressionState *state);
bool PurchaseAnchorUpgrade(ProgressionState *state);
bool PurchaseTool(ProgressionState *state, ToolType tool);
bool CanAfford(const ProgressionState *state, int cost);
CurrentBonuses GetCurrentBonuses(const ProgressionState *state);
```

**Current .c file implements:**
```c
void InitProgression(void);                          // WRONG: no ProgressionState* param
static bool PurchaseSuitUpgrade(void);               // WRONG: static, no param
static bool PurchaseAnchorUpgrade(void);             // WRONG: static, no param
static bool PurchaseTool(ToolType tool);             // WRONG: static, no state param
bool PurchaseUpgrade(UpgradeSlot slot);              // WRONG: not in header
void GetCurrentBonuses(float*, float*, float*, float*); // WRONG: different signature
// Also redefines ToolType (already in header), internal InternalProgression struct
```

**Fix:** Rewrite progression_system.c to match the header exactly. The ProgressionState struct is in the header: suit_level (0-4), anchor_level (0-4), tools_owned[4] (bool), currency, reputation. SuitUpgrade/AnchorUpgrade/ToolType/CurrentBonuses are all in the header.

Keep the upgrade tier data tables (suit_upgrades[5] and anchor_upgrades[5]) but use the header's SuitUpgrade and AnchorUpgrade types. Keep tool costs (WIND_SHIELD=300, TEMP_COVER=250, WIND_METER=150, STORM_RADAR=500).

GetCurrentBonuses must return a `CurrentBonuses` struct (not void with out-params). The CurrentBonuses struct has: wind_resistance, waterproof, shock_absorption, grip, deploy_speed, tether_length, max_anchors, retract_speed, has_wind_shield, has_temp_cover, has_wind_meter, has_storm_radar.

main.c calls it like: `CurrentBonuses bonuses = GetCurrentBonuses(ctx->progression);`

### Agent 1C: Fix anchor_system.c (minor fix)

The existing anchor_system.c declares `extern GameMap *g_current_map;` — this global must be defined somewhere. main.c doesn't define it.

**Fix:** Add to main.c (or a new globals file):
```c
GameMap *g_current_map = NULL;
```
And set it when loading a map: `g_current_map = &map;` in HandleMenuAction after LoadMap.

Also, player.c declares the same extern. So both need this single global defined once.

---

## PHASE 2: Create Missing Source Files

These files have headers but no implementation .c files.

### Agent 2A: Create src/engine/core.c

Implement the Engine lifecycle matching `include/engine/core.h`.

```c
Engine EngineInit(int width, int height, const char *title);
void EngineShutdown(Engine *engine);
void EngineUpdate(Engine *engine);
void EngineDraw(Engine *engine);
```

**EngineInit:** Call InitWindow(width, height, title), SetTargetFPS(60), create framebuffer via LoadRenderTexture(width, height), set screen dimensions, init total_time/delta_time to 0, should_close = false. Return the Engine struct.

**EngineShutdown:** UnloadRenderTexture, CloseWindow.

**EngineUpdate:** delta_time = GetFrameTime(), total_time += delta_time. Check if window was resized and update screen_width/screen_height. Check WindowShouldClose -> should_close.

**EngineDraw:** (Mostly a no-op since drawing is driven by main.c, but could flush/present if needed.)

### Agent 2B: Create src/engine/input_manager.c

Implement input polling matching `include/engine/input_manager.h`.

```c
void InputPoll(InputState *state);
void InputReset(InputState *state);
```

**InputPoll:**
- move_direction: W/S for Y (-1/+1), A/D for X (-1/+1). Normalize if length > 1.
- look_direction: GetMouseDelta() * sensitivity (0.3). X = horizontal, Y = vertical.
- jump: IsKeyPressed(KEY_SPACE)
- sprint: IsKeyPressed(KEY_LEFT_SHIFT)
- sprint_held: IsKeyDown(KEY_LEFT_SHIFT)
- crouch: IsKeyPressed(KEY_LEFT_CONTROL) or IsKeyPressed(KEY_C)
- crouch_held: IsKeyDown(KEY_LEFT_CONTROL) or IsKeyDown(KEY_C)
- anchor_shoot: IsKeyPressed(KEY_Q) or IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
- anchor_retract: IsKeyPressed(KEY_R)
- interact: IsKeyPressed(KEY_E)
- pause: IsKeyPressed(KEY_ESCAPE)

Also disable/hide cursor for gameplay: DisableCursor() when playing, EnableCursor() when in menu.

**InputReset:** memset to 0.

### Agent 2C: Create src/engine/camera_system.c

Implement third-person camera matching `include/engine/camera_system.h`.

```c
CameraState CameraInit(void);
void CameraUpdate(CameraState *state, Vector3 player_pos, Vector3 wind_vector, Vector2 look_input, float delta_time, Camera3D *out_camera);
Vector3 CameraGetSwayOffset(const CameraState *state);
```

**CameraInit:** yaw=0, pitch=-20, distance=8, target_offset={0, 2.5, 0}, pitch_min=-60, pitch_max=10, distance_min=3, distance_max=15, follow_smoothness=0.1, rotation_smoothness=0.15, sway_intensity=0.3.

**CameraUpdate:**
- Apply look_input to yaw (horizontal) and pitch (vertical) with sensitivity
- Clamp pitch to [pitch_min, pitch_max]
- Smooth target toward player_pos + target_offset using Lerp
- Calculate camera position: spherical coords from yaw/pitch/distance behind player
- Wind sway: accumulate sway_time, compute sway offset using sin/cos * wind magnitude * sway_intensity. Apply to camera position.
- Write Camera3D: position, target (smoothed_target), up={0,1,0}, fovy=65, projection=CAMERA_PERSPECTIVE

### Agent 2D: Create src/engine/renderer.c

Implement rendering matching `include/engine/renderer.h`.

```c
Renderer RendererInit(int screen_width, int screen_height);
void RendererShutdown(Renderer *renderer);
void RendererBeginGameRender(Renderer *renderer);
void RendererEndGameRender(Renderer *renderer);
void RendererDrawSkybox(Renderer *renderer, Camera3D camera);
void RendererDrawParticles(ParticleSystem *system, float delta_time, Camera3D camera);
void RendererDrawPostProcess(Renderer *renderer);
ParticleSystem ParticleSystemCreate(int max_count, Vector3 origin, Color color);
void ParticleSystemEmit(ParticleSystem *system, float delta_time);
void ParticleSystemUpdate(ParticleSystem *system, float delta_time);
void ParticleSystemReset(ParticleSystem *system);
```

**RendererInit:** Create render target (LoadRenderTexture). No actual shaders needed - we'll do post-processing with simple drawing. Set initialized=true.

**BeginGameRender/EndGameRender:** BeginTextureMode(target) / EndTextureMode().

**DrawSkybox:** Draw a gradient background using DrawRectangleGradientV from dark grey-blue (top) to dark navy (bottom). Inside Mode3D this can be done by drawing a large back-plane or just clearing before Mode3D with the gradient.

**DrawParticles:** For each active particle, draw DrawBillboard or DrawSphere at particle position with particle color * alpha (alpha = lifetime/max_lifetime). Update position += velocity * dt, lifetime -= dt, deactivate when lifetime <= 0.

**DrawPostProcess:** Draw the render target texture to screen. Apply simple effects: if wind_distortion > 0, offset UV slightly. If rain_overlay_alpha > 0, draw translucent blue-white streaks. If vignette_strength > 0, draw darkened corners. These can be done with DrawTexturePro + overlay rectangles (no shader needed).

**ParticleSystem functions:** Standard pool-based particle emitter/updater.

### Agent 2E: Create src/engine/audio_manager.c

Implement audio matching `include/engine/audio_manager.h`.

```c
AudioManager AudioInit(void);
void AudioUpdate(AudioManager *audio, float delta_time);
void AudioPlaySfx(AudioManager *audio, Sound sfx);
void AudioSetWindIntensity(AudioManager *audio, float intensity);
void AudioSetRainIntensity(AudioManager *audio, float intensity);
void AudioShutdown(AudioManager *audio);
```

**AudioInit:** Call InitAudioDevice(). Generate procedural sounds using raylib's wave generation:
- Wind loop: Generate white noise Wave, low-pass filter approximation (average adjacent samples), LoadMusicStreamFromMemory or LoadSoundFromWave. Actually simpler: generate a Wave with GenWaveNoise(), LoadSoundFromWave.
- Rain loop: Similar noise but at different frequency
- UI sounds: GenWaveSine() for click/confirm
- Other sounds: Generate short noise bursts for impacts, thunder (low freq noise), etc.
- Set default volumes

**AudioUpdate:** If wind/rain Music streams are playing, UpdateMusicStream. Adjust wind volume based on wind_intensity, rain volume based on rain_intensity.

**AudioPlaySfx:** PlaySound with slight random pitch variation (SetSoundPitch with 0.9-1.1 range).

**AudioShutdown:** Unload all sounds/music, CloseAudioDevice().

### Agent 2F: Create src/game/systems/package_system.c

Implement package physics matching `include/game/systems/package_system.h`.

```c
void InitPackage(Package *pkg, PackageType type);
void UpdatePackage(Package *pkg, float dt, Vector3 wind, Vector3 player_pos);
void DamagePackage(Package *pkg, float amount);
void SecurePackage(Package *pkg);
void ReleasePackage(Package *pkg);
float GetPackageCondition(const Package *pkg);
bool IsPackageLost(const Package *pkg);
```

**InitPackage:** Set type-specific defaults:
- STANDARD: weight=5, drag=0.3, fragility=0.3, waterproof=0.5
- FRAGILE: weight=3, drag=0.3, fragility=0.9, waterproof=0.3
- HEAVY: weight=15, drag=0.1, fragility=0.1, waterproof=0.7
- HAZARDOUS: weight=8, drag=0.2, fragility=0.7, waterproof=0.9
- OVERSIZED: weight=20, drag=0.8, fragility=0.4, waterproof=0.4
- MEDICAL: weight=4, drag=0.2, fragility=0.6, waterproof=0.8
- condition = 100, secured = false

**UpdatePackage:** If secured, position = player_pos + offset (0, height+0.3, 0). If not secured, apply wind force (wind * drag / weight), apply gravity, track impact damage from velocity changes.

**DamagePackage:** condition -= amount * fragility. Clamp to 0.

**IsPackageLost:** condition <= 0 or distance from player > 50.

### Agent 2G: Create src/game/systems/stamina_system.c

Implement stamina matching `include/game/systems/stamina_system.h`.

```c
void InitStamina(void);
void UpdateStamina(float dt, bool sprinting, bool fighting_wind, bool climbing, float wind_strength, float carry_weight);
void DrainStamina(float amount);
void DrainStability(float amount);
float GetStamina(void);
float GetStability(void);
bool IsExhausted(void);
bool IsStumbling(void);
```

Uses static StaminaState internally. InitStamina: stamina=100, max=100, regen=8/s, stability=100, max=100, stability_regen=5/s.

UpdateStamina: Drain from sprinting (-15/s), fighting_wind (-10/s * wind_strength/100), climbing (-20/s). Regen +8/s when not draining (halved if carry_weight > 10). Exhaustion at 0 stamina, clear at 20. Stability: drain from wind > 40, drain from weight > 10. Regen +5/s in cover (wind < 20). Stumble at stability <= 0, is_stumbling when < 15.

### Agent 2H: Create src/game/world/map.c

Implement procedural map matching `include/game/world/map.h`.

```c
void InitMap(void);
void LoadMap(GameMap *map, int mission_id);
Vector3 GetNearestDeliveryPoint(const GameMap *map, Vector3 pos);
bool CheckMapCollision(const GameMap *map, Vector3 pos, Vector3 size);
float GetGroundHeight(const GameMap *map, Vector2 xz_pos);
void UnloadMap(GameMap *map);
```

**LoadMap:** Generate procedural urban layout seeded by mission_id:
- Use srand(mission_id * 12345) for deterministic generation
- Create a grid of blocks (12x12, each 24 units)
- Place buildings with varied types and sizes
- Create alley wind zones between buildings
- Place 4-8 ziplines between tall buildings
- Set 4-6 delivery points spread across the map
- Place props (dumpsters, cars, barriers) at street level
- Set spawn_point at one edge
- Set map_bounds

**CheckMapCollision:** AABB test against all buildings. Create bounding box from pos +/- size, check overlap with each building's bounding box.

**GetGroundHeight:** Return 0.0 for streets. If inside a building footprint with rooftop_access, could return building height. Simple: just return 0.0 for ground level.

### Agent 2I: Create src/game/world/weather.c

Implement weather matching `include/game/world/weather.h`.

```c
void InitWeather(void);
void UpdateWeather(WeatherState *weather, float storm_intensity, float dt);
float GetFogDensity(const WeatherState *weather);
float GetRainIntensity(const WeatherState *weather);
Color GetAmbientLight(const WeatherState *weather);
void TriggerLightningFlash(WeatherState *weather);
```

Note: InitWeather takes no params (the header says `void InitWeather(void)`). main.c creates a WeatherState and calls InitWeather(), then later passes &weather to UpdateWeather.

Looking at main.c line 118: `InitWeather();` — no argument. Then line 449: `UpdateWeather(weather, storm_intensity, dt);` with WeatherState*.

So InitWeather is a global init (perhaps sets some defaults), while UpdateWeather takes the state pointer. This is consistent with the header.

**InitWeather:** No-op or set global defaults. The actual WeatherState is created in main.c and zeroed with memset.

**UpdateWeather:** Lerp rain_intensity toward storm_intensity. Fog_density scales with intensity. Sky_darkness proportional. Decay lightning_flash toward 0. Set ambient_light (bright at 0, dim at 1).

### Agent 2J: Create src/game/ui/hud.c

Implement HUD matching `include/game/ui/hud.h`.

```c
void InitHud(HudState *hud);
void UpdateHud(HudState *hud, float dt);
void DrawHud(const HudState *hud);
void ShowNotification(HudState *hud, const char *text, float duration);
void SetHudVisible(HudState *hud, bool visible);
```

**InitHud:** show_hud=true, zero everything else, clear notification.

**DrawHud:** If !show_hud return. Draw:
- Bottom-left: Stamina bar (orange, 200px wide, 8px tall), Stability bar (blue) below it
- Bottom-right: Anchor count as triangles/numbers
- Top-right: Package condition bar (green-yellow-red gradient)
- Top-center: Compass line with N/S/E/W based on compass_angle
- Top-left: Timer (if > 0, show mm:ss countdown), distance to target
- Center-bottom: Payout multiplier "x1.0"
- Center: Notification text (fades with notification_timer)
- Storm phase indicator: colored dot top-right (green/yellow/orange/red/purple for phases 0-4)

All drawn with DrawRectangleRounded, DrawText, DrawTriangle, translucent backgrounds.

### Agent 2K: Create src/game/ui/menu.c

Implement menu matching `include/game/ui/menu.h`.

```c
void InitMenu(MenuState *menu);
void UpdateMenu(MenuState *menu, InputState *input);
void DrawMenu(const MenuState *menu);
void SetMenuScreen(MenuState *menu, MenuScreen screen);
int GetSelectedMission(const MenuState *menu);
int GetMenuAction(const MenuState *menu);
```

Note: GetMenuAction needs to return action codes that main.c checks:
- ACTION_NONE = 0
- ACTION_START_MISSION = 1
- ACTION_RESUME = 2
- ACTION_RESTART = 3
- ACTION_UPGRADE_SHOP = 4
- ACTION_MAIN_MENU = 5
- ACTION_QUIT = 6

The MenuState needs an internal `last_action` field or the action is determined by what item was selected on confirm. Since the MenuState struct is in the header and doesn't have a last_action field, use a static int in the .c file.

**SetMenuScreen:** Build menu items based on screen:
- MENU_MAIN: "New Game", "Continue", "Quit"
- MENU_MISSION_SELECT: Items named "Mission 1", "Mission 2", etc. (plus "Back")
- MENU_LOADOUT: "Deploy", "Back"
- MENU_UPGRADE_SHOP: "Suit Upgrade", "Anchor Upgrade", "Wind Shield", "Temp Cover", "Wind Meter", "Storm Radar", "Back"
- MENU_PAUSE: "Resume", "Restart", "Upgrade Shop", "Quit to Menu"
- MENU_RESULTS: "Continue", "Main Menu"

**UpdateMenu:** Navigate with W/S/Up/Down, confirm with Enter/E, back with Escape. Set the static action code on confirm.

**DrawMenu:** Dark overlay, centered panel, title, items with highlight.

---

## PHASE 3: Fix main.c Integration Issues

### Agent 3A: Fix main.c

After all .c files are written, main.c needs a few fixes:

1. **Add `GameMap *g_current_map = NULL;`** as a global variable at file scope (before GameMain). Both player.c and anchor_system.c reference this extern.

2. **Set g_current_map** in HandleMenuAction: after `LoadMap(ctx->map, mid);`, add `g_current_map = ctx->map;`

3. **Cursor management:** Add `DisableCursor()` when entering PLAYING state, `EnableCursor()` when entering MENU/PAUSED/etc.

4. **InitWeather call:** Line 118 calls `InitWeather()` with no args - that's fine, it's a global init. But then the WeatherState is used later. Make sure weather is initialized properly (memset is already done on line 143).

5. **The DrawPlayState PAUSED issue:** Lines 247-255 call BeginDrawing/EndDrawing after DrawPlayState already called them. This double-call will cause issues. Fix: DrawPlayState should not call BeginDrawing/EndDrawing when paused, OR the pause overlay should be drawn within the same Begin/EndDrawing block. Simplest fix: modify the PAUSED case to only call BeginDrawing once with everything inside it.

6. **Generate initial missions:** After InitMissions, call `GenerateMissions(&missions, 0)` so the mission select screen has missions to show.

---

## PHASE 4: Build, Test, Fix Compilation Errors

### Agent 4A: CMake Build

Run:
```
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

Fix any compilation errors. Common issues will be:
- Missing includes
- Type mismatches between headers and implementations
- Undeclared functions (if implementations don't match headers)
- Linker errors for undefined symbols

### Agent 4B: Runtime Testing

Run the built .exe. Verify:
- Window opens at 1280x720
- Main menu displays with navigable items
- Can start a mission (map generates, player spawns)
- WASD movement works with mouse look
- Wind affects player movement
- Package is visible on player
- HUD displays stamina, stability, anchors, compass
- Storm phases progress
- Can deliver package to delivery point
- Results screen shows and payout is calculated
- Upgrade shop works
- Escape pauses the game
- Quit exits cleanly

---

## PHASE 5: Desktop Shortcut and Polish

### Agent 5A: Create Desktop Shortcut

After successful build:
1. Copy StormCourier.exe from build/Release to project root or a "dist" folder
2. Create a Windows shortcut (.lnk) on the desktop pointing to the exe
3. Set working directory so assets folder is found

---

## Agent Distribution Summary

Recommend **5 parallel agents** for Phase 2 (the bulk of the work):

**Agent A (Engine Core):** Write core.c, input_manager.c, camera_system.c
- These are tightly coupled engine files, one agent handles all 3
- Input: Headers for core.h, input_manager.h, camera_system.h (provided above)

**Agent B (Renderer + Audio):** Write renderer.c, audio_manager.c
- Both are engine presentation layer
- Input: Headers for renderer.h, audio_manager.h (provided above)

**Agent C (Game Systems - Rewrite):** Rewrite mission_system.c, rewrite progression_system.c, write package_system.c, write stamina_system.c
- These 4 files all need to match their headers exactly
- mission_system.c and progression_system.c need full rewrites
- package_system.c and stamina_system.c are new
- Input: All system headers + the header signatures detailed above

**Agent D (World + Weather):** Write map.c, weather.c
- Both are world-layer files
- map.c is the most complex (procedural generation)
- Input: map.h, weather.h headers (provided above)

**Agent E (UI):** Write hud.c, menu.c
- Both are UI overlay files
- menu.c needs to produce the correct action codes
- Input: hud.h, menu.h headers + action code definitions from main.c

Then **1 agent for Phase 3** to fix main.c (add global, cursor management, fix pause double-draw, add initial mission generation).

Then **1 agent for Phase 4** to build and fix compilation errors.

Then **1 agent for Phase 5** to create the desktop shortcut.

---

## File Checklist

### Existing files (keep, some need rewrite):
- [x] CMakeLists.txt
- [x] .gitignore
- [x] include/engine/core.h
- [x] include/engine/input_manager.h
- [x] include/engine/audio_manager.h
- [x] include/engine/renderer.h
- [x] include/engine/camera_system.h
- [x] include/game/systems/wind_system.h
- [x] include/game/systems/storm_system.h
- [x] include/game/systems/anchor_system.h
- [x] include/game/systems/package_system.h
- [x] include/game/systems/stamina_system.h
- [x] include/game/systems/hazard_system.h
- [x] include/game/systems/mission_system.h
- [x] include/game/systems/progression_system.h
- [x] include/game/entities/player.h
- [x] include/game/world/map.h
- [x] include/game/world/weather.h
- [x] include/game/ui/hud.h
- [x] include/game/ui/menu.h
- [x] src/main.c (needs fixes in Phase 3)
- [x] src/game/systems/wind_system.c (DONE, keep as-is)
- [x] src/game/systems/storm_system.c (DONE, keep as-is)
- [x] src/game/systems/anchor_system.c (DONE, keep as-is, needs g_current_map global)
- [x] src/game/systems/hazard_system.c (DONE, keep as-is)
- [x] src/game/entities/player.c (DONE, keep as-is, needs g_current_map global)

### Files to REWRITE (exist but wrong API):
- [ ] src/game/systems/mission_system.c (REWRITE to match header)
- [ ] src/game/systems/progression_system.c (REWRITE to match header)

### Files to CREATE (don't exist):
- [ ] src/engine/core.c
- [ ] src/engine/input_manager.c
- [ ] src/engine/camera_system.c
- [ ] src/engine/renderer.c
- [ ] src/engine/audio_manager.c
- [ ] src/game/systems/package_system.c
- [ ] src/game/systems/stamina_system.c
- [ ] src/game/world/map.c
- [ ] src/game/world/weather.c
- [ ] src/game/ui/hud.c
- [ ] src/game/ui/menu.c

### Total: 13 files to write/rewrite
