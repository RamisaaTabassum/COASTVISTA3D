// CoastVista 3D - wave.h
// Day feature: animated ocean wave crests and foam.
#pragma once

// Call once after the OpenGL context is created.
void initializeWaves();

// Call from the main timer with delta time in seconds.
void updateWaves(float deltaTime);

// Call after drawSea(...) so the moving crests render above the water.
void drawWaves();
