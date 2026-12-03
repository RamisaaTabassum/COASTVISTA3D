#pragma once

// CoastVista 3D - config.h
// Shared constants for the whole team.
// Coordinates: +X along road, +Y up, +Z towards sea.

// --------------------------------------------------
// WINDOW SETTINGS
// --------------------------------------------------

#define WINDOW_TITLE "CoastVista 3D"
#define USE_MSAA 1

static const int WINDOW_W = 1280;
static const int WINDOW_H = 720;

// --------------------------------------------------
// PROJECTION SETTINGS
// --------------------------------------------------

static const float FOV_Y = 60.0f;
static const float Z_NEAR = 0.5f;
static const float Z_FAR = 1500.0f;

// --------------------------------------------------
// SCENE LAYOUT
// --------------------------------------------------

// 1 unit = 1 metre

static const float ROAD_HALF_LENGTH = 1000.0f;
static const float WORLD_HALF_LENGTH =
    ROAD_HALF_LENGTH + 100.0f;

static const float ROAD_HALF_WIDTH = 6.0f;
static const float SIDEWALK_W = 3.0f;
static const float SIDEWALK_H = 0.15f;

// Beach

static const float SAND_Z0 =
    ROAD_HALF_WIDTH + SIDEWALK_W;

static const float SAND_Z1 = 45.0f;
static const float SAND_Y0 = -0.2f;
static const float SAND_Y1 = -1.2f;

// Sea

static const float SEA_Y = -0.9f;
static const float SEA_Z0 = 30.0f;

static const float WORLD_Z_SEA = 1400.0f;
static const float WORLD_Z_LAND = -1200.0f;

// Land and Buildings

static const float BUILDING_Z_NEAR = -14.0f;
static const float BUILDING_Z_FAR = -45.0f;

static const float FOREST_Z_FAR = -110.0f;

static const float HILL_Z_NEAR = -180.0f;
static const float HILL_Z_FAR = -300.0f;

// --------------------------------------------------
// DAY 4 - CAMERA POSITION FOR STREETLAMP TEST
// --------------------------------------------------

// Camera starts 20 metres before the nearby lamp.

static const float CAM_START_X = -80.0f;

static const float CAM_START_Y = 1.7f;

static const float CAM_START_Z = 7.5f;

// Camera rotation

static const float CAM_START_YAW = 4.0f;

// Look slightly upward to see the lamp head.

static const float CAM_START_PITCH = 13.0f;

// --------------------------------------------------
// SUN AND SKY
// --------------------------------------------------

static const float SUN_DIR[3] =
{
    0.45f,
    0.85f,
    0.30f
};

static const float SKY_TOP[3] =
{
    0.18f,
    0.40f,
    0.78f
};

static const float SKY_HORIZON[3] =
{
    0.74f,
    0.86f,
    0.95f
};