#pragma once

// CoastVista 3D - Day 9: Flying birds

// Initialize bird positions and animation phases.
void initializeBirds();

// Advance flock movement and wing animation using elapsed seconds.
void updateBirds(float deltaTime);

// Draw the animated bird flock in world coordinates.
void drawBirds();
