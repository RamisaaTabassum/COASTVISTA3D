#pragma once

// CoastVista 3D - Day 5: Moving vehicles
// Vehicle movement and rendering interface.

// Set up the initial vehicle positions.
void initializeVehicles();

// Advance vehicle positions. deltaTime is measured in seconds.
void updateVehicles(float deltaTime);

// Draw all vehicles on the road.
void drawVehicles();