// CoastVista 3D - lighting.h
// Owner: Nafija Rahman
// Day 3: Day, Sunset and Night presets.
// Day 4 (Nafija): Refined lighting and night streetlights.

#pragma once

#include "scene.h"

// Available lighting modes.
enum class LightingMode
{
    Day,
    Sunset,
    Night
};

// Initialize OpenGL lighting and material settings.
void initializeSceneLighting();

// Apply the selected lighting preset.
void applyLightingMode(LightingMode mode);

// Individual lighting presets.
void setDayLighting();
void setSunsetLighting();
void setNightLighting();
// Used by scenery.cpp to show lamp glow only at night.
LightingMode getCurrentLightingMode();
