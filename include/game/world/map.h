/**
 * map.h - Map / level data for Storm Courier
 *
 * Describes the static and semi-static geometry of a mission area:
 * buildings, props, ziplines, pre-planned routes, spawn / delivery
 * points, and the overall map bounds.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define MAP_MAX_BUILDINGS       128
#define MAP_MAX_PROPS           256
#define MAP_MAX_ZIPLINES         16
#define MAP_MAX_ROUTES            8
#define MAP_MAX_DELIVERY_POINTS   8
#define MAP_MAX_WAYPOINTS        32

/*---------------------------------------------------------------------------
 * Route Risk
 *---------------------------------------------------------------------------*/

#define ROUTE_SAFE      0
#define ROUTE_MEDIUM    1
#define ROUTE_RISKY     2

/*---------------------------------------------------------------------------
 * Building Type
 *---------------------------------------------------------------------------*/

typedef enum BuildingType {
    BUILDING_RESIDENTIAL,
    BUILDING_COMMERCIAL,
    BUILDING_WAREHOUSE,
    BUILDING_CONSTRUCTION
} BuildingType;

/*---------------------------------------------------------------------------
 * Map Structures
 *---------------------------------------------------------------------------*/

typedef struct MapBuilding {
    BuildingType type;
    Vector3      position;
    Vector3      size;
    float        rotation;              /* Yaw in degrees                    */
    bool         has_rooftop_access;
    bool         interior_accessible;
} MapBuilding;

typedef struct MapProp {
    Vector3     position;
    Vector3     size;
    float       rotation;
    bool        is_dynamic;             /* Can become debris in the storm    */
    int         model_id;               /* Index into the shared model table */
} MapProp;

typedef struct MapZipline {
    Vector3     start;
    Vector3     end;
    float       speed;                  /* Travel speed along the cable      */
} MapZipline;

typedef struct MapRoute {
    Vector3     waypoints[MAP_MAX_WAYPOINTS];
    int         waypoint_count;
    int         route_type;             /* ROUTE_SAFE / MEDIUM / RISKY       */
    float       estimated_time;         /* Seconds under ideal conditions    */
} MapRoute;

/*---------------------------------------------------------------------------
 * Game Map
 *---------------------------------------------------------------------------*/

typedef struct GameMap {
    /* Geometry */
    MapBuilding buildings[MAP_MAX_BUILDINGS];
    int         building_count;

    MapProp     props[MAP_MAX_PROPS];
    int         prop_count;

    MapZipline  ziplines[MAP_MAX_ZIPLINES];
    int         zipline_count;

    /* Navigation */
    MapRoute    routes[MAP_MAX_ROUTES];
    int         route_count;

    /* Mission anchor points */
    Vector3     spawn_point;
    Vector3     delivery_points[MAP_MAX_DELIVERY_POINTS];
    int         delivery_count;

    /* World limits */
    BoundingBox map_bounds;
} GameMap;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the map subsystem (clears internal state).
 */
void InitMap(void);

/**
 * Load map data for the given mission.
 *
 * @param map         Map to populate.
 * @param mission_id  Identifier of the mission whose map should be loaded.
 */
void LoadMap(GameMap *map, int mission_id);

/**
 * Return the delivery point closest to the given world position.
 *
 * @param map  Loaded map.
 * @param pos  Query position.
 * @return     World-space position of the nearest delivery point.
 */
Vector3 GetNearestDeliveryPoint(const GameMap *map, Vector3 pos);

/**
 * Test whether an axis-aligned box at @p pos with half-extents @p size
 * intersects any solid map geometry.
 *
 * @param map   Loaded map.
 * @param pos   Centre of the query box.
 * @param size  Half-extents of the query box.
 * @return      True if a collision is detected.
 */
bool CheckMapCollision(const GameMap *map, Vector3 pos, Vector3 size);

/**
 * Sample the ground height at the given XZ position.
 *
 * @param map     Loaded map.
 * @param xz_pos  Horizontal coordinates to query.
 * @return        Ground height (Y) at that location.
 */
float GetGroundHeight(const GameMap *map, Vector2 xz_pos);

/**
 * Free all resources associated with the loaded map.
 */
void UnloadMap(GameMap *map);
