/**
 * map.c - Procedural map generation for Storm Courier
 */

#include "game/world/map.h"
#include "raymath.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

void InitMap(void)
{
    /* No global state; maps are passed by pointer */
}

void LoadMap(GameMap *map, int mission_id)
{
    memset(map, 0, sizeof(*map));

    srand((unsigned int)(mission_id * 12345 + 1));

    map->map_bounds.min = (Vector3){ -10.0f, 0.0f, -10.0f };
    map->map_bounds.max = (Vector3){ 290.0f, 120.0f, 290.0f };

    map->spawn_point = (Vector3){ 140.0f, 80.0f, 140.0f };

    /* Building grid */
    int building_count = 0;
    for (int bx = 0; bx < 10 && building_count < MAP_MAX_BUILDINGS; bx++) {
        for (int bz = 0; bz < 10 && building_count < MAP_MAX_BUILDINGS; bz++) {
            if (rand() % 5 == 0) continue;

            float base_x = 14.0f + bx * 28.0f;
            float base_z = 14.0f + bz * 28.0f;
            float width  = 10.0f + (float)(rand() % 14);
            float depth  = 10.0f + (float)(rand() % 14);
            float height =  8.0f + (float)(rand() % 40);

            MapBuilding *b = &map->buildings[building_count++];
            b->position = (Vector3){ base_x, 0.0f, base_z };
            b->size     = (Vector3){ width, height, depth };
            b->rotation = 0.0f;
            b->type     = (BuildingType)(rand() % 4);
            b->has_rooftop_access  = (height > 20.0f && rand() % 2 == 0);
            b->interior_accessible = false;
        }
    }
    map->building_count = building_count;

    /* Props */
    int prop_count = 0;
    for (int i = 0; i < 60 && prop_count < MAP_MAX_PROPS; i++) {
        float px = 5.0f + (float)(rand() % 270);
        float pz = 5.0f + (float)(rand() % 270);

        MapProp *p = &map->props[prop_count++];
        int pt = rand() % 3;
        if (pt == 0) {
            p->position = (Vector3){ px, 0.6f, pz };
            p->size     = (Vector3){ 1.5f, 1.2f, 0.8f };
            p->is_dynamic = false; p->model_id = 0;
        } else if (pt == 1) {
            p->position = (Vector3){ px, 0.5f, pz };
            p->size     = (Vector3){ 4.0f, 1.0f, 2.0f };
            p->is_dynamic = false; p->model_id = 1;
        } else {
            p->position = (Vector3){ px, 0.5f, pz };
            p->size     = (Vector3){ 1.0f, 1.0f, 0.3f };
            p->is_dynamic = true; p->model_id = 2;
        }
        p->rotation = (float)(rand() % 360);
    }
    map->prop_count = prop_count;

    /* Ziplines between tall buildings */
    int tall[MAP_MAX_BUILDINGS];
    int tall_count = 0;
    for (int i = 0; i < building_count && tall_count < 32; i++) {
        if (map->buildings[i].size.y > 20.0f) tall[tall_count++] = i;
    }

    int zipline_count = 0;
    int num_zip = 4 + rand() % 5;
    for (int i = 0; i < num_zip && zipline_count < MAP_MAX_ZIPLINES && tall_count >= 2; i++) {
        int a = tall[rand() % tall_count];
        int b = a;
        while (b == a) b = tall[rand() % tall_count];

        MapZipline *z = &map->ziplines[zipline_count++];
        z->start = (Vector3){ map->buildings[a].position.x,
                              map->buildings[a].size.y,
                              map->buildings[a].position.z };
        z->end   = (Vector3){ map->buildings[b].position.x,
                              map->buildings[b].size.y * 0.7f,
                              map->buildings[b].position.z };
        z->speed = 8.0f + (float)(rand() % 6);
    }
    map->zipline_count = zipline_count;

    /* Delivery points - spawn away from buildings */
    int delivery_count = 0;
    int attempts = 0;
    while (delivery_count < 4 && attempts < 100) {
        attempts++;
        Vector3 candidate = (Vector3){
            30.0f + (float)(rand() % 220), 0.5f, 30.0f + (float)(rand() % 220)
        };
        
        /* Check distance from player spawn point */
        Vector3 spawn = map->spawn_point;
        if (Vector3Distance(candidate, spawn) < 30.0f) continue;
        
        /* Check collision with buildings */
        bool collides = false;
        for (int b = 0; b < building_count; b++) {
            MapBuilding *build = &map->buildings[b];
            BoundingBox bldg = {
                { build->position.x - build->size.x * 0.5f - 3.0f, 0.0f,
                  build->position.z - build->size.z * 0.5f - 3.0f },
                { build->position.x + build->size.x * 0.5f + 3.0f, build->size.y + 5.0f,
                  build->position.z + build->size.z * 0.5f + 3.0f }
            };
            BoundingBox dp = { {candidate.x - 2.0f, candidate.y - 1.0f, candidate.z - 2.0f},
                              {candidate.x + 2.0f, candidate.y + 5.0f, candidate.z + 2.0f} };
            if (CheckCollisionBoxes(bldg, dp)) {
                collides = true;
                break;
            }
        }
        
        if (!collides) {
            map->delivery_points[delivery_count++] = candidate;
        }
    }
    map->delivery_count = delivery_count;
}

Vector3 GetNearestDeliveryPoint(const GameMap *map, Vector3 pos)
{
    if (map->delivery_count == 0) return (Vector3){0.0f, 0.0f, 0.0f};

    Vector3 nearest  = map->delivery_points[0];
    float   min_dist = Vector3Distance(pos, nearest);

    for (int i = 1; i < map->delivery_count; i++) {
        float d = Vector3Distance(pos, map->delivery_points[i]);
        if (d < min_dist) { min_dist = d; nearest = map->delivery_points[i]; }
    }
    return nearest;
}

bool CheckMapCollision(const GameMap *map, Vector3 pos, Vector3 size)
{
    BoundingBox query = {
        { pos.x - size.x, pos.y - size.y, pos.z - size.z },
        { pos.x + size.x, pos.y + size.y, pos.z + size.z }
    };

    for (int i = 0; i < map->building_count; i++) {
        const MapBuilding *b = &map->buildings[i];
        BoundingBox bldg = {
            { b->position.x - b->size.x * 0.5f, b->position.y,
              b->position.z - b->size.z * 0.5f },
            { b->position.x + b->size.x * 0.5f, b->position.y + b->size.y,
              b->position.z + b->size.z * 0.5f }
        };
        if (CheckCollisionBoxes(query, bldg)) return true;
    }
    return false;
}

float GetGroundHeight(const GameMap *map, Vector2 xz_pos)
{
    (void)map;
    (void)xz_pos;
    return 0.0f;
}

void UnloadMap(GameMap *map)
{
    memset(map, 0, sizeof(*map));
}
