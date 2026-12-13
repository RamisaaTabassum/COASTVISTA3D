// CoastVista 3D - boat.cpp
// Day 7: Animated fishing boats floating along the coastal sea.
// Coordinates: +X along the coast, +Y up, +Z towards the sea.

#include "boat.h"
#include "config.h"

#include <GL/freeglut.h>
#include <cmath>

namespace
{
    const int BOAT_COUNT = 3;
    const float BOAT_MIN_X = -ROAD_HALF_LENGTH - 80.0f;
    const float BOAT_MAX_X =  ROAD_HALF_LENGTH + 80.0f;
    const float BOAT_WATER_OFFSET = 0.42f;

    struct Boat
    {
        float x;
        float z;
        float speed;
        float direction;
        float phase;
        float red;
        float green;
        float blue;
    };

    Boat g_boats[BOAT_COUNT];
    float g_boatTime = 0.0f;

    inline float clamp01(float value)
    {
        return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
    }

    void setBoatColor(float r, float g, float b)
    {
        glColor3f(clamp01(r), clamp01(g), clamp01(b));
    }

    // Axis-aligned box in the boat's local coordinate system.
    void drawBoatBox(
        float x0, float x1,
        float y0, float y1,
        float z0, float z1)
    {
        glBegin(GL_QUADS);

        // +Z side
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(x0, y0, z1);
        glVertex3f(x1, y0, z1);
        glVertex3f(x1, y1, z1);
        glVertex3f(x0, y1, z1);

        // -Z side
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(x1, y0, z0);
        glVertex3f(x0, y0, z0);
        glVertex3f(x0, y1, z0);
        glVertex3f(x1, y1, z0);

        // +X end
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(x1, y0, z1);
        glVertex3f(x1, y0, z0);
        glVertex3f(x1, y1, z0);
        glVertex3f(x1, y1, z1);

        // -X end
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(x0, y0, z0);
        glVertex3f(x0, y0, z1);
        glVertex3f(x0, y1, z1);
        glVertex3f(x0, y1, z0);

        // Top
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(x0, y1, z0);
        glVertex3f(x0, y1, z1);
        glVertex3f(x1, y1, z1);
        glVertex3f(x1, y1, z0);

        // Bottom
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(x0, y0, z1);
        glVertex3f(x0, y0, z0);
        glVertex3f(x1, y0, z0);
        glVertex3f(x1, y0, z1);

        glEnd();
    }

    // A tapered hull, with a pointed bow facing local +X.
    void drawHull(const Boat& boat)
    {
        const float stationX[5] = { -4.4f, -2.6f, -0.2f, 2.4f, 4.3f };
        const float stationW[5] = { 0.72f, 1.18f, 1.30f, 0.88f, 0.12f };
        const float topY = 0.48f;
        const float keelY = -0.34f;

        // Port and starboard outer hull sides.
        for (int sideIndex = 0; sideIndex < 2; ++sideIndex)
        {
            const float side = (sideIndex == 0) ? -1.0f : 1.0f;
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i < 5; ++i)
            {
                glNormal3f(0.0f, 0.35f, side * 0.94f);
                glVertex3f(stationX[i], topY, side * stationW[i]);
                glVertex3f(stationX[i], keelY, side * 0.12f);
            }
            glEnd();
        }

        // Narrow underside of the hull.
        setBoatColor(boat.red * 0.58f, boat.green * 0.58f, boat.blue * 0.58f);
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0.0f, -1.0f, 0.0f);
        for (int i = 0; i < 5; ++i)
        {
            glVertex3f(stationX[i], keelY, -0.12f);
            glVertex3f(stationX[i], keelY,  0.12f);
        }
        glEnd();

        // Upper gunwale/deck surface.
        setBoatColor(0.72f, 0.59f, 0.39f);
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0.0f, 1.0f, 0.0f);
        for (int i = 0; i < 5; ++i)
        {
            glVertex3f(stationX[i], topY, -stationW[i]);
            glVertex3f(stationX[i], topY,  stationW[i]);
        }
        glEnd();

        // Bow cap closes the pointed front.
        setBoatColor(boat.red * 0.78f, boat.green * 0.78f, boat.blue * 0.78f);
        glBegin(GL_TRIANGLES);
        glNormal3f(0.85f, 0.35f, 0.0f);
        glVertex3f(4.3f, topY, -0.12f);
        glVertex3f(4.3f, topY,  0.12f);
        glVertex3f(4.3f, keelY, 0.0f);
        glEnd();

        // Coloured trim along both gunwales.
        setBoatColor(0.92f, 0.80f, 0.54f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        for (int i = 0; i < 4; ++i)
        {
            glVertex3f(stationX[i], topY + 0.015f, -stationW[i]);
            glVertex3f(stationX[i + 1], topY + 0.015f, -stationW[i + 1]);
            glVertex3f(stationX[i], topY + 0.015f, stationW[i]);
            glVertex3f(stationX[i + 1], topY + 0.015f, stationW[i + 1]);
        }
        glEnd();
    }

    void drawBoatCabin()
    {
        // Cabin base and walls.
        setBoatColor(0.88f, 0.82f, 0.68f);
        drawBoatBox(-1.75f, 0.55f, 0.49f, 1.44f, -0.78f, 0.78f);

        // Front windscreen, facing the bow (+X).
        setBoatColor(0.12f, 0.25f, 0.34f);
        drawBoatBox(0.56f, 0.60f, 0.83f, 1.32f, -0.57f, 0.57f);

        // Side windows on both sides.
        setBoatColor(0.10f, 0.22f, 0.31f);
        drawBoatBox(-1.30f, -0.62f, 0.82f, 1.27f, 0.785f, 0.805f);
        drawBoatBox(-0.48f,  0.28f, 0.82f, 1.27f, 0.785f, 0.805f);
        drawBoatBox(-1.30f, -0.62f, 0.82f, 1.27f, -0.805f, -0.785f);
        drawBoatBox(-0.48f,  0.28f, 0.82f, 1.27f, -0.805f, -0.785f);

        // Flat cabin roof with a small overhang.
        setBoatColor(0.72f, 0.20f, 0.12f);
        drawBoatBox(-1.92f, 0.78f, 1.43f, 1.60f, -0.90f, 0.90f);

        // Roof trim.
        setBoatColor(0.92f, 0.86f, 0.70f);
        drawBoatBox(-1.86f, 0.72f, 1.60f, 1.66f, -0.84f, 0.84f);
    }

    void drawDeckDetails()
    {
        // Fishing crates near the stern.
        setBoatColor(0.48f, 0.27f, 0.12f);
        drawBoatBox(-3.75f, -2.75f, 0.49f, 1.05f, -0.55f, 0.55f);
        setBoatColor(0.58f, 0.36f, 0.17f);
        drawBoatBox(-3.62f, -2.88f, 1.05f, 1.12f, -0.58f, 0.58f);

        // Short mast and crossbar.
        setBoatColor(0.20f, 0.14f, 0.09f);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex3f(2.05f, 0.48f, 0.0f);
        glVertex3f(2.05f, 3.05f, 0.0f);
        glVertex3f(1.55f, 2.45f, 0.0f);
        glVertex3f(2.55f, 2.45f, 0.0f);
        glEnd();

        // Small orange pennant.
        setBoatColor(0.96f, 0.42f, 0.08f);
        glBegin(GL_TRIANGLES);
        glVertex3f(2.05f, 2.98f, 0.0f);
        glVertex3f(3.00f, 2.72f, 0.0f);
        glVertex3f(2.05f, 2.48f, 0.0f);
        glEnd();

        // Bow handrail.
        setBoatColor(0.78f, 0.72f, 0.59f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex3f(2.75f, 0.50f, -0.65f);
        glVertex3f(3.55f, 0.78f, -0.28f);
        glVertex3f(2.75f, 0.50f,  0.65f);
        glVertex3f(3.55f, 0.78f,  0.28f);
        glVertex3f(3.55f, 0.78f, -0.28f);
        glVertex3f(3.55f, 0.78f,  0.28f);
        glEnd();
    }

    // A translucent V-shaped wake behind the boat, on the water surface.
    void drawBoatWake()
    {
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        const float wakeY = -BOAT_WATER_OFFSET + 0.035f;
        glBegin(GL_TRIANGLES);

        glColor4f(0.78f, 0.91f, 0.94f, 0.18f);
        glVertex3f(-4.15f, wakeY, -0.48f);
        glVertex3f(-12.0f, wakeY, -3.8f);
        glColor4f(0.78f, 0.91f, 0.94f, 0.0f);
        glVertex3f(-8.0f, wakeY, -0.15f);

        glColor4f(0.78f, 0.91f, 0.94f, 0.18f);
        glVertex3f(-4.15f, wakeY, 0.48f);
        glVertex3f(-8.0f, wakeY, 0.15f);
        glColor4f(0.78f, 0.91f, 0.94f, 0.0f);
        glVertex3f(-12.0f, wakeY, 3.8f);

        glEnd();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    void drawBoatModel(const Boat& boat)
    {
        const float bob = 0.10f * sinf(g_boatTime * 1.8f + boat.phase);
        const float roll = 2.2f * sinf(g_boatTime * 1.35f + boat.phase);
        const float pitch = 1.1f * cosf(g_boatTime * 1.7f + boat.phase);

        glPushMatrix();
        glTranslatef(boat.x, SEA_Y + BOAT_WATER_OFFSET + bob, boat.z);

        // Local +X is the bow. Reverse boats face -X.
        if (boat.direction < 0.0f)
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f);

        glRotatef(roll, 1.0f, 0.0f, 0.0f);
        glRotatef(pitch, 0.0f, 0.0f, 1.0f);

        drawBoatWake();

        glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
        setBoatColor(boat.red, boat.green, boat.blue);
        drawHull(boat);
        drawBoatCabin();
        drawDeckDetails();
        glPopAttrib();

        glPopMatrix();
    }
}

void initializeBoats()
{
    // Boats are kept in the sea zone (Z > SEA_Z0), at varied distances.
    // They move in opposite directions along the coastline (+/- X).
    // Keep all boats safely inside the sea.
g_boats[0] = {
    -35.0f, SEA_Z0 + 20.0f,
    5.5f, 1.0f, 0.2f,
    0.72f, 0.16f, 0.10f
};

g_boats[1] = {
    260.0f, SEA_Z0 + 50.0f,
    7.0f, -1.0f, 1.8f,
    0.10f, 0.34f, 0.62f
};

g_boats[2] = {
    650.0f, SEA_Z0 + 85.0f,
    4.8f, 1.0f, 3.4f,
    0.16f, 0.48f, 0.30f
};
    g_boatTime = 0.0f;
}

void updateBoats(float deltaTime)
{
    if (deltaTime <= 0.0f)
        return;

    // Avoid large jumps after a pause or window drag.
    if (deltaTime > 0.05f)
        deltaTime = 0.05f;

    g_boatTime += deltaTime;

    for (int i = 0; i < BOAT_COUNT; ++i)
    {
        Boat& boat = g_boats[i];
        boat.x += boat.direction * boat.speed * deltaTime;

        if (boat.direction > 0.0f && boat.x > BOAT_MAX_X)
            boat.x = BOAT_MIN_X;
        else if (boat.direction < 0.0f && boat.x < BOAT_MIN_X)
            boat.x = BOAT_MAX_X;
    }
}

void drawBoats()
{
    // Preserve most fixed-function state so the boats do not affect later scenery.
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT |
                 GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    for (int i = 0; i < BOAT_COUNT; ++i)
        drawBoatModel(g_boats[i]);

    glPopAttrib();
}
