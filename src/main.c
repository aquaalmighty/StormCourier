/**
 * main.c - Entry point and game loop for Storm Courier
 *
 * Initialises all engine and game subsystems, runs the main loop
 * dispatching on the current GameState, and shuts everything down
 * on exit.
 *
 * Build as WIN32 (WinMain) for release; falls back to standard
 * main() when the subsystem is CONSOLE (debug builds).
 */

#include "engine/core.h"
#include "engine/input_manager.h"
#include "engine/audio_manager.h"
#include "engine/renderer.h"
#include "engine/camera_system.h"
#include "game/systems/wind_system.h"
#include "game/systems/storm_system.h"
#include "game/systems/anchor_system.h"
#include "game/systems/package_system.h"
#include "game/systems/stamina_system.h"
#include "game/systems/hazard_system.h"
#include "game/systems/mission_system.h"
#include "game/systems/progression_system.h"
#include "game/entities/player.h"
#include "game/world/map.h"
#include "game/world/weather.h"
#include "game/ui/hud.h"
#include "game/ui/menu.h"

#include "raylib.h"
#include "raymath.h"
#include <string.h>
#include <math.h>

/*---------------------------------------------------------------------------
 * Menu-action codes returned by GetMenuAction() (matches menu.h contract)
 *---------------------------------------------------------------------------*/

#define ACTION_NONE            0
#define ACTION_START_MISSION   1
#define ACTION_RESUME          2
#define ACTION_RESTART         3
#define ACTION_UPGRADE_SHOP    4
#define ACTION_MAIN_MENU       5
#define ACTION_QUIT            6

/*---------------------------------------------------------------------------
 * Delivery proximity threshold
 *---------------------------------------------------------------------------*/

#define DELIVERY_RADIUS 3.0f

/*---------------------------------------------------------------------------
 * Screen dimensions
 *---------------------------------------------------------------------------*/

#define WINDOW_WIDTH   1280
#define WINDOW_HEIGHT  720

/*---------------------------------------------------------------------------
 * Aggregate game context passed to helpers
 *---------------------------------------------------------------------------*/

typedef struct GameContext {
    Engine            *engine;
    Renderer          *renderer;
    AudioManager      *audio;
    CameraState       *cam_state;
    InputState        *input;
    Player            *player;
    GameMap           *map;
    Package           *pkg;
    WeatherState      *weather;
    HudState          *hud;
    MenuState         *menu;
    MissionState      *missions;
    ProgressionState  *progression;
    GameState         *game_state;
} GameContext;

/*---------------------------------------------------------------------------
 * Forward declarations for helper routines
 *---------------------------------------------------------------------------*/

static void HandleMenuAction(int action, GameContext *ctx);
static void UpdatePlayState(GameContext *ctx, float dt);
static void DrawPlayState(GameContext *ctx);
static void DrawGameWorld(Renderer *renderer, Camera3D camera,
                          Player *player, GameMap *map, Package *pkg,
                          WeatherState *weather);

/*---------------------------------------------------------------------------
 * Game entry point
 *---------------------------------------------------------------------------*/

static int GameMain(void)
{
    /* ------ Engine & window ------------------------------------------- */
    Engine engine = EngineInit(WINDOW_WIDTH, WINDOW_HEIGHT, "Storm Courier");

    GameState game_state = GAME_STATE_MENU;
    engine.game_state = &game_state;

    /* ------ Subsystems ------------------------------------------------ */
    Renderer     renderer  = RendererInit(WINDOW_WIDTH, WINDOW_HEIGHT);
    AudioManager audio     = AudioInit();
    CameraState  cam_state = CameraInit();
    InputState   input;
    InputReset(&input);

    /* ------ Game systems ---------------------------------------------- */
    InitWind();
    InitStorm();
    InitAnchors();
    InitStamina();
    InitHazards();
    InitWeather();
    InitMap();

    MissionState     missions;
    InitMissions(&missions);

    ProgressionState progression;
    InitProgression(&progression);

    /* ------ Entities & world ------------------------------------------ */
    Player  player = InitPlayer();
    GameMap map;
    memset(&map, 0, sizeof(map));

    Package pkg;
    InitPackage(&pkg, PACKAGE_STANDARD);

    /* ------ UI -------------------------------------------------------- */
    HudState  hud;
    InitHud(&hud);

    MenuState menu;
    InitMenu(&menu);

    WeatherState weather;
    memset(&weather, 0, sizeof(weather));

    /* ------ Convenience context --------------------------------------- */
    GameContext ctx = {
        .engine      = &engine,
        .renderer    = &renderer,
        .audio       = &audio,
        .cam_state   = &cam_state,
        .input       = &input,
        .player      = &player,
        .map         = &map,
        .pkg         = &pkg,
        .weather     = &weather,
        .hud         = &hud,
        .menu        = &menu,
        .missions    = &missions,
        .progression = &progression,
        .game_state  = &game_state,
    };

    /* ------ Main loop ------------------------------------------------- */
    while (!WindowShouldClose() && !engine.should_close) {
        /* Per-frame engine bookkeeping (delta time, resize, etc.) */
        EngineUpdate(&engine);
        float dt = engine.delta_time;

        /* Poll raw input into our abstraction layer */
        InputPoll(&input);

        /* Update audio streams regardless of game state */
        AudioUpdate(&audio, dt);

        /* ------ State dispatch ---------------------------------------- */
        switch (game_state) {

        /* ============================================================= */
        case GAME_STATE_MENU: {
            UpdateMenu(&menu, &input);
            int action = GetMenuAction(&menu);
            HandleMenuAction(action, &ctx);

            BeginDrawing();
                ClearBackground(BLACK);
                DrawMenu(&menu);
            EndDrawing();
        } break;

        /* ============================================================= */
        case GAME_STATE_PLAYING: {
            /* Handle pause toggle */
            if (input.pause) {
                game_state = GAME_STATE_PAUSED;
                SetMenuScreen(&menu, MENU_PAUSE);
                break;
            }

            UpdatePlayState(&ctx, dt);

            /* Check mission failure / completion */
            const Mission *mission = GetCurrentMission(&missions);
            if (mission) {
                if (IsPackageLost(&pkg)) {
                    FailMission(&missions);
                    game_state = GAME_STATE_GAME_OVER;
                    SetMenuScreen(&menu, MENU_RESULTS);
                    menu.result_time      = missions.mission_timer;
                    menu.result_condition  = GetPackageCondition(&pkg) / 100.0f;
                    menu.result_payout     = 0;
                } else if (mission->time_limit > 0.0f &&
                           missions.mission_timer >= mission->time_limit) {
                    /* Time expired */
                    FailMission(&missions);
                    game_state = GAME_STATE_GAME_OVER;
                    SetMenuScreen(&menu, MENU_RESULTS);
                    menu.result_time      = missions.mission_timer;
                    menu.result_condition  = GetPackageCondition(&pkg) / 100.0f;
                    menu.result_payout     = 0;
                } else if (mission->completed) {
                    int payout = CalculatePayout(&missions,
                        missions.mission_timer,
                        GetPackageCondition(&pkg) / 100.0f,
                        missions.total_exposure_time);
                    progression.currency += payout;
                    progression.reputation += 1;

                    game_state = GAME_STATE_MISSION_COMPLETE;
                    SetMenuScreen(&menu, MENU_RESULTS);
                    menu.result_time      = missions.mission_timer;
                    menu.result_condition  = GetPackageCondition(&pkg) / 100.0f;
                    menu.result_payout     = payout;
                }
            }

            /* Draw */
            DrawPlayState(&ctx);
        } break;

        /* ============================================================= */
        case GAME_STATE_PAUSED: {
            UpdateMenu(&menu, &input);
            int action = GetMenuAction(&menu);
            HandleMenuAction(action, &ctx);

            /* Draw the game world dimmed, then the pause overlay */
            DrawPlayState(&ctx);

            /* Overlay dim + pause menu (separate BeginDrawing pass) */
            BeginDrawing();
                DrawRectangle(0, 0, engine.screen_width,
                              engine.screen_height,
                              (Color){0, 0, 0, 150});
                DrawMenu(&menu);
            EndDrawing();
        } break;

        /* ============================================================= */
        case GAME_STATE_MISSION_COMPLETE: {
            UpdateMenu(&menu, &input);
            int action = GetMenuAction(&menu);
            HandleMenuAction(action, &ctx);

            BeginDrawing();
                ClearBackground((Color){10, 15, 25, 255});

                /* Header */
                const char *complete_text = "MISSION COMPLETE";
                int tw = MeasureText(complete_text, 40);
                DrawText(complete_text,
                         engine.screen_width / 2 - tw / 2, 60,
                         40, GREEN);

                /* Result details */
                DrawText(TextFormat("Time: %.1f s", menu.result_time),
                         engine.screen_width / 2 - 100, 130, 24, WHITE);
                DrawText(TextFormat("Condition: %.0f%%",
                         menu.result_condition * 100.0f),
                         engine.screen_width / 2 - 100, 160, 24, WHITE);
                DrawText(TextFormat("Payout: %d credits",
                         menu.result_payout),
                         engine.screen_width / 2 - 100, 190, 24, GOLD);

                DrawMenu(&menu);
            EndDrawing();
        } break;

        /* ============================================================= */
        case GAME_STATE_GAME_OVER: {
            UpdateMenu(&menu, &input);
            int action = GetMenuAction(&menu);
            HandleMenuAction(action, &ctx);

            BeginDrawing();
                ClearBackground((Color){15, 5, 5, 255});

                const char *over_text = "DELIVERY FAILED";
                int tw = MeasureText(over_text, 40);
                DrawText(over_text,
                         engine.screen_width / 2 - tw / 2, 60,
                         40, RED);

                DrawMenu(&menu);
            EndDrawing();
        } break;

        /* ============================================================= */
        case GAME_STATE_UPGRADE_SHOP: {
            UpdateMenu(&menu, &input);
            int action = GetMenuAction(&menu);
            HandleMenuAction(action, &ctx);

            BeginDrawing();
                ClearBackground((Color){8, 12, 20, 255});

                /* Show player currency */
                DrawText(TextFormat("Credits: %d", progression.currency),
                         20, 20, 24, GOLD);
                DrawText(TextFormat("Reputation: %d", progression.reputation),
                         20, 50, 24, WHITE);

                DrawMenu(&menu);
            EndDrawing();
        } break;

        } /* end switch */
    }

    /* ------ Shutdown -------------------------------------------------- */
    RendererShutdown(&renderer);
    AudioShutdown(&audio);
    UnloadMap(&map);
    EngineShutdown(&engine);

    return 0;
}

/*---------------------------------------------------------------------------
 * Handle a numeric menu action and transition game state
 *---------------------------------------------------------------------------*/

static void HandleMenuAction(int action, GameContext *ctx)
{
    switch (action) {

    case ACTION_START_MISSION: {
        int mid = GetSelectedMission(ctx->menu);
        LoadMap(ctx->map, mid);
        StartMission(ctx->missions, mid);
        *ctx->player = InitPlayer();
        ctx->player->position = ctx->map->spawn_point;

        /* Determine package type from mission */
        const Mission *m = GetCurrentMission(ctx->missions);
        PackageType pt = m ? m->package_type : PACKAGE_STANDARD;
        InitPackage(ctx->pkg, pt);
        SecurePackage(ctx->pkg);

        /* Anchor count from progression */
        CurrentBonuses bonuses = GetCurrentBonuses(ctx->progression);
        ResetAnchors(3 + (int)bonuses.max_anchors);

        /* Apply suit upgrades to player */
        SetPlayerUpgrades(ctx->player,
                          bonuses.wind_resistance,
                          bonuses.waterproof,
                          bonuses.shock_absorption,
                          bonuses.grip);

        InitHud(ctx->hud);
        SetStormDifficulty(m ? m->storm_level : 1);
        *ctx->game_state = GAME_STATE_PLAYING;
    } break;

    case ACTION_RESUME:
        *ctx->game_state = GAME_STATE_PLAYING;
        break;

    case ACTION_RESTART: {
        int mid = GetSelectedMission(ctx->menu);
        LoadMap(ctx->map, mid);
        StartMission(ctx->missions, mid);
        *ctx->player = InitPlayer();
        ctx->player->position = ctx->map->spawn_point;

        const Mission *m = GetCurrentMission(ctx->missions);
        PackageType pt = m ? m->package_type : PACKAGE_STANDARD;
        InitPackage(ctx->pkg, pt);
        SecurePackage(ctx->pkg);

        CurrentBonuses bonuses = GetCurrentBonuses(ctx->progression);
        ResetAnchors(3 + (int)bonuses.max_anchors);
        SetPlayerUpgrades(ctx->player,
                          bonuses.wind_resistance,
                          bonuses.waterproof,
                          bonuses.shock_absorption,
                          bonuses.grip);

        InitHud(ctx->hud);
        SetStormDifficulty(m ? m->storm_level : 1);
        *ctx->game_state = GAME_STATE_PLAYING;
    } break;

    case ACTION_UPGRADE_SHOP:
        SetMenuScreen(ctx->menu, MENU_UPGRADE_SHOP);
        *ctx->game_state = GAME_STATE_UPGRADE_SHOP;
        break;

    case ACTION_MAIN_MENU:
        GenerateMissions(ctx->missions, ctx->progression->reputation);
        SetMenuScreen(ctx->menu, MENU_MAIN);
        *ctx->game_state = GAME_STATE_MENU;
        break;

    case ACTION_QUIT:
        ctx->engine->should_close = true;
        break;

    default:
        break;
    }
}

/*---------------------------------------------------------------------------
 * Update all gameplay systems for one frame
 *---------------------------------------------------------------------------*/

static void UpdatePlayState(GameContext *ctx, float dt)
{
    Engine       *engine    = ctx->engine;
    InputState   *input     = ctx->input;
    Player       *player    = ctx->player;
    CameraState  *cam_state = ctx->cam_state;
    WeatherState *weather   = ctx->weather;
    Package      *pkg       = ctx->pkg;
    GameMap      *map       = ctx->map;
    AudioManager *audio     = ctx->audio;
    HudState     *hud       = ctx->hud;
    MissionState *missions  = ctx->missions;

    /* Wind & storm */
    UpdateWind(dt);
    UpdateStorm(dt);

    float storm_intensity = GetStormIntensity();
    Vector3 wind = GetWindAtPosition(player->position);

    /* Weather visuals */
    UpdateWeather(weather, storm_intensity, dt);

    /* Audio intensities */
    AudioSetWindIntensity(audio, GetWindStrength() / 100.0f);
    AudioSetRainIntensity(audio, GetRainIntensity(weather));

    /* Player actions from input */
    if (input->jump)    PlayerJump(player);
    if (input->crouch)  PlayerCrouch(player);

    /* Anchor shoot / retract */
    if (input->anchor_shoot) {
        Vector3 forward = {
            sinf(player->rotation * DEG2RAD),
            0.0f,
            cosf(player->rotation * DEG2RAD)
        };
        ShootAnchor(player->position, forward);
        AudioPlaySfx(audio, audio->anchor_shoot);
    }
    if (input->anchor_retract) {
        RetractAnchor();
    }

    /* Interact: pick up / deliver package */
    if (input->interact) {
        if (!pkg->secured) {
            SecurePackage(pkg);
        } else {
            /* Check delivery proximity */
            const Mission *m = GetCurrentMission(missions);
            if (m) {
                float dist = Vector3Distance(player->position,
                                             m->delivery_point);
                if (dist <= DELIVERY_RADIUS) {
                    CompleteMission(missions);
                }
            }
        }
    }

    /* Player physics (movement, wind, gravity) */
    UpdatePlayer(player, dt, input, wind);

    /* Tether force from active anchor */
    Vector3 tether_force = GetTetherForce(player->position);
    player->velocity.x += tether_force.x * dt;
    player->velocity.y += tether_force.y * dt;
    player->velocity.z += tether_force.z * dt;

    /* Ground collision with map */
    float ground_y = GetGroundHeight(map,
        (Vector2){player->position.x, player->position.z});
    if (player->position.y < ground_y) {
        player->position.y = ground_y;
        player->velocity.y = 0.0f;
        player->grounded = true;
    }

    /* Package simulation */
    UpdatePackage(pkg, dt, wind, player->position);

    /* Mission timer tracking */
    missions->mission_timer += dt;
    if (storm_intensity > 0.1f) {
        missions->total_exposure_time += dt;
    }

    /* Stamina & stability */
    bool sprinting     = input->sprint_held && !IsExhausted();
    bool fighting_wind = (wind.x * input->move_direction.x +
                          wind.z * input->move_direction.y) < -0.1f;
    bool climbing      = (player->state == PLAYER_CLIMBING);
    float carry_weight = pkg->secured ? pkg->weight : 0.0f;

    UpdateStamina(dt, sprinting, fighting_wind, climbing,
                  GetWindStrength(), carry_weight);

    /* Hazards */
    UpdateHazards(dt, wind);
    float hazard_dmg = CheckHazardCollision(GetPlayerBoundingBox(player));
    if (hazard_dmg > 0.0f) {
        DrainStability(hazard_dmg * 10.0f);
        DamagePackage(pkg, hazard_dmg);
        AudioPlaySfx(audio, audio->package_damage);
    }

    /* Camera */
    CameraUpdate(cam_state, player->position, wind,
                 input->look_direction, dt, &engine->camera);

    /* Update player rotation to match camera yaw */
    player->rotation = cam_state->yaw;

    /* HUD data */
    const Mission *m = GetCurrentMission(missions);
    hud->stamina_display           = GetStamina() / 100.0f;
    hud->stability_display         = GetStability() / 100.0f;
    hud->package_condition_display = GetPackageCondition(pkg) / 100.0f;
    hud->anchors_display           = GetAnchorsRemaining();
    hud->storm_phase_display       = (int)GetStormPhase();
    hud->compass_angle             = cam_state->yaw;

    if (m) {
        hud->distance_to_target = Vector3Distance(player->position,
                                                   m->delivery_point);
        hud->timer_seconds = (m->time_limit > 0.0f)
            ? (m->time_limit - missions->mission_timer)
            : 0.0f;
    } else {
        hud->distance_to_target = 0.0f;
        hud->timer_seconds      = 0.0f;
    }

    UpdateHud(hud, dt);
}

/*---------------------------------------------------------------------------
 * Draw the 3D world + HUD for the PLAYING state
 *---------------------------------------------------------------------------*/

static void DrawPlayState(GameContext *ctx)
{
    Engine   *engine   = ctx->engine;
    Renderer *renderer = ctx->renderer;

    RendererBeginGameRender(renderer);

    BeginMode3D(engine->camera);
        RendererDrawSkybox(renderer, engine->camera);
        DrawGameWorld(renderer, engine->camera, ctx->player, ctx->map,
                      ctx->pkg, ctx->weather);
    EndMode3D();

    RendererEndGameRender(renderer);

    /* Post-process: modulate by storm intensity */
    renderer->post_process.wind_distortion    = GetStormIntensity() * 0.5f;
    renderer->post_process.rain_overlay_alpha = GetRainIntensity(ctx->weather);
    renderer->post_process.vignette_strength  = 0.3f +
                                                 GetStormIntensity() * 0.4f;

    BeginDrawing();
        RendererDrawPostProcess(renderer);
        DrawHud(ctx->hud);
    EndDrawing();
}

/*---------------------------------------------------------------------------
 * Draw world geometry, entities, weather particles
 *---------------------------------------------------------------------------*/

static void DrawGameWorld(Renderer *renderer, Camera3D camera,
                          Player *player, GameMap *map, Package *pkg,
                          WeatherState *weather)
{
    (void)renderer;
    (void)camera;
    (void)weather;

    /* Ground plane */
    DrawPlane((Vector3){0.0f, 0.0f, 0.0f},
              (Vector2){200.0f, 200.0f},
              (Color){45, 50, 55, 255});

    /* Draw buildings as boxes */
    for (int i = 0; i < map->building_count; i++) {
        MapBuilding *b = &map->buildings[i];
        Vector3 draw_pos = {
            b->position.x,
            b->position.y + b->size.y * 0.5f,
            b->position.z
        };
        Color bldg_color;
        switch (b->type) {
            case BUILDING_RESIDENTIAL:
                bldg_color = (Color){70, 75, 80, 255};
                break;
            case BUILDING_COMMERCIAL:
                bldg_color = (Color){60, 70, 85, 255};
                break;
            case BUILDING_WAREHOUSE:
                bldg_color = (Color){80, 75, 65, 255};
                break;
            case BUILDING_CONSTRUCTION:
                bldg_color = (Color){90, 80, 50, 255};
                break;
            default:
                bldg_color = GRAY;
                break;
        }
        DrawCubeV(draw_pos, b->size, bldg_color);
        DrawCubeWiresV(draw_pos, b->size, DARKGRAY);
    }

    /* Draw props as small cubes */
    for (int i = 0; i < map->prop_count; i++) {
        MapProp *p = &map->props[i];
        DrawCubeV(p->position, p->size,
                  p->is_dynamic ? BROWN : DARKGRAY);
    }

    /* Draw ziplines as lines */
    for (int i = 0; i < map->zipline_count; i++) {
        DrawLine3D(map->ziplines[i].start,
                   map->ziplines[i].end, YELLOW);
    }

    /* Draw delivery points as glowing markers */
    for (int i = 0; i < map->delivery_count; i++) {
        Vector3 dp = map->delivery_points[i];
        DrawCylinder(dp, 1.0f, 1.0f, 0.2f, 16, (Color){0, 200, 80, 180});
        DrawCylinderWires(dp, 1.2f, 1.2f, 3.0f, 16, GREEN);
    }

    /* Player capsule */
    Vector3 pp = player->position;
    float h = (player->state == PLAYER_CROUCHING)
              ? player->crouch_height : player->height;
    DrawCapsule(
        (Vector3){pp.x, pp.y + 0.3f, pp.z},
        (Vector3){pp.x, pp.y + h - 0.3f, pp.z},
        0.3f, 8, 4, (Color){30, 140, 220, 255});
    DrawCapsuleWires(
        (Vector3){pp.x, pp.y + 0.3f, pp.z},
        (Vector3){pp.x, pp.y + h - 0.3f, pp.z},
        0.3f, 8, 4, BLUE);

    /* Package (when secured, offset above player; otherwise at its position) */
    {
        float cond = GetPackageCondition(pkg) / 100.0f;
        Color pkg_color = {
            (unsigned char)(255 * (1.0f - cond)),
            (unsigned char)(200 * cond),
            50, 255
        };
        if (pkg->secured) {
            Vector3 pkg_draw = {pp.x, pp.y + h + 0.3f, pp.z};
            DrawCube(pkg_draw, 0.6f, 0.4f, 0.4f, pkg_color);
            DrawCubeWires(pkg_draw, 0.6f, 0.4f, 0.4f, WHITE);
        } else {
            DrawCube(pkg->position, 0.6f, 0.4f, 0.4f, pkg_color);
            DrawCubeWires(pkg->position, 0.6f, 0.4f, 0.4f, WHITE);
        }
    }
}

/*---------------------------------------------------------------------------
 * WinMain for WIN32 subsystem (release builds)
 *---------------------------------------------------------------------------*/

#ifdef _WIN32
#include <windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    (void)hInstance;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;
    return GameMain();
}
#endif

/*---------------------------------------------------------------------------
 * Standard main() fallback (console / debug builds)
 *---------------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    return GameMain();
}
