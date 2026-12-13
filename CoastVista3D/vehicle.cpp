// CoastVista 3D - vehicle.cpp
// Day 5: Animated traffic on the two coastal road lanes.
// Coordinates: +X along the road, +Y up, +Z towards the sea.

#include "vehicle.h"
#include "config.h"
#include "lighting.h"
#include "traffic_signal.h"
#include <GL/freeglut.h>
#include <cmath>

namespace
{
    const int VEHICLE_COUNT = 6;
    const float LANE_CENTRE[2] = { -2.65f, 2.65f };
    const float VEHICLE_HALF_LENGTH = 1.70f;
    const float VEHICLE_MIN_X = -ROAD_HALF_LENGTH - VEHICLE_HALF_LENGTH - 2.0f;
    const float VEHICLE_MAX_X =  ROAD_HALF_LENGTH + VEHICLE_HALF_LENGTH + 2.0f;

    struct Vehicle
    {
        float x;
        float z;
        float speed;
        float direction;
        float wheelAngle;
        float red;
        float green;
        float blue;
    };

    Vehicle g_vehicles[VEHICLE_COUNT];
    // Day 5 - Timer for blinking turn indicators.
float g_indicatorTime = 0.0f;

    // Draw a rectangular solid using immediate-mode OpenGL.
    void drawBox(
        float x0, float x1,
        float y0, float y1,
        float z0, float z1)
    {
        glBegin(GL_QUADS);

        // Front (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(x0, y0, z1);
        glVertex3f(x1, y0, z1);
        glVertex3f(x1, y1, z1);
        glVertex3f(x0, y1, z1);

        // Back (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(x1, y0, z0);
        glVertex3f(x0, y0, z0);
        glVertex3f(x0, y1, z0);
        glVertex3f(x1, y1, z0);

        // Right (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(x1, y0, z1);
        glVertex3f(x1, y0, z0);
        glVertex3f(x1, y1, z0);
        glVertex3f(x1, y1, z1);

        // Left (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(x0, y0, z0);
        glVertex3f(x0, y0, z1);
        glVertex3f(x0, y1, z1);
        glVertex3f(x0, y1, z0);

        // Top (+Y)
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(x0, y1, z0);
        glVertex3f(x0, y1, z1);
        glVertex3f(x1, y1, z1);
        glVertex3f(x1, y1, z0);

        // Bottom (-Y)
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(x0, y0, z1);
        glVertex3f(x0, y0, z0);
        glVertex3f(x1, y0, z0);
        glVertex3f(x1, y0, z1);

        glEnd();
    }

    void drawWheel(float x, float z, float angle)
    {
        glPushMatrix();
        glTranslatef(x, 0.34f, z);

        // The torus axis is Z, matching the car's wheel axle.
        glColor3f(0.045f, 0.045f, 0.05f);
        glutSolidTorus(0.095, 0.255, 10, 18);

        // Rotating hub and spokes make wheel motion visible.
        glRotatef(angle, 0.0f, 0.0f, 1.0f);
        glColor3f(0.68f, 0.70f, 0.72f);
        glutSolidTorus(0.035, 0.105, 8, 12);

        glBegin(GL_LINES);
        for (int i = 0; i < 4; ++i)
        {
            const float a = 1.57079632679f * static_cast<float>(i);
            glVertex3f(0.0f, 0.0f, 0.0f);
            glVertex3f(0.205f * cosf(a), 0.205f * sinf(a), 0.0f);
        }
        glEnd();

        glPopMatrix();
    }
   void drawHeadlightBeams()
{
    // Preserve the existing OpenGL rendering states.
    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT |
        GL_CURRENT_BIT
    );

    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Do not write transparent beam pixels into the depth buffer.
    glDepthMask(GL_FALSE);

    const float nearX = 1.72f;
    const float farX = 18.0f;

    const float nearHalfWidth = 0.13f;
    const float farHalfWidth = 1.05f;

    // Warm yellow-white headlight colour.
    const float beamR = 1.0f;
    const float beamG = 0.85f;
    const float beamB = 0.48f;

    // Draw one side of a gradient beam.
    // side = -1 or +1.
    for (int light = 0; light < 2; ++light)
    {
        const float centerZ = (light == 0) ? -0.44f : 0.44f;

        for (int sideIndex = 0; sideIndex < 2; ++sideIndex)
        {
            const float side = (sideIndex == 0) ? -1.0f : 1.0f;

            glBegin(GL_TRIANGLE_STRIP);

            // Bright centre near the headlight.
            glColor4f(beamR, beamG, beamB, 0.28f);
            glVertex3f(nearX, 0.055f, centerZ);

            // Fade at the near outer edge.
            glColor4f(beamR, beamG, beamB, 0.0f);
            glVertex3f(
                nearX,
                0.055f,
                centerZ + side * nearHalfWidth
            );

            // Fade as the beam travels forward.
            glColor4f(beamR, beamG, beamB, 0.025f);
            glVertex3f(farX, 0.055f, centerZ);

            // Almost invisible far outer edge.
            glColor4f(beamR, beamG, beamB, 0.0f);
            glVertex3f(
                farX,
                0.055f,
                centerZ + side * farHalfWidth
            );

            glEnd();
        }
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

    void drawVehicleModel(const Vehicle& vehicle)
    {
        glPushMatrix();

        // The road asphalt is at Y = 0. The wheel outer radius is
        // approximately 0.35, so this offset places the tyres on the road.
        glTranslatef(vehicle.x, 0.01f, vehicle.z);

        // Local +X is the front of the vehicle.
        if (vehicle.direction < 0.0f)
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
           // Day 5 - Show headlight beams only at night.
if (getCurrentLightingMode() == LightingMode::Night)
{
    drawHeadlightBeams();
}
        // Main lower body.
        glColor3f(vehicle.red, vehicle.green, vehicle.blue);
        drawBox(
            -1.65f, 1.65f,
            0.30f, 0.92f,
            -0.78f, 0.78f
        );

        // Front bonnet.
        glColor3f(
            vehicle.red * 0.90f,
            vehicle.green * 0.90f,
            vehicle.blue * 0.90f
        );
        drawBox(0.55f, 1.48f, 0.82f, 1.02f, -0.72f, 0.72f);

        // Passenger cabin.
        glColor3f(
            vehicle.red * 0.82f,
            vehicle.green * 0.82f,
            vehicle.blue * 0.82f
        );
        drawBox(-0.88f, 0.62f, 0.90f, 1.55f, -0.61f, 0.61f);

        // Roof.
        glColor3f(
            vehicle.red * 0.92f,
            vehicle.green * 0.92f,
            vehicle.blue * 0.92f
        );
        drawBox(-0.66f, 0.43f, 1.52f, 1.66f, -0.57f, 0.57f);

        // Dark tinted side windows.
        glColor3f(0.10f, 0.19f, 0.25f);
        drawBox(-0.72f, -0.08f, 1.04f, 1.45f, 0.615f, 0.635f);
        drawBox(0.02f, 0.49f, 1.04f, 1.45f, 0.615f, 0.635f);
        drawBox(-0.72f, -0.08f, 1.04f, 1.45f, -0.635f, -0.615f);
        drawBox(0.02f, 0.49f, 1.04f, 1.45f, -0.635f, -0.615f);

        // Day 5 Improvement - Night vehicle lights.

const bool night =
    getCurrentLightingMode() == LightingMode::Night;

const GLfloat noEmission[4] =
    { 0.0f, 0.0f, 0.0f, 1.0f };

const GLfloat headlightEmission[4] =
    { 1.0f, 0.85f, 0.48f, 1.0f };

const GLfloat tailLightEmission[4] =
    { 0.90f, 0.015f, 0.01f, 1.0f };

// Front headlights.
glMaterialfv(
    GL_FRONT_AND_BACK,
    GL_EMISSION,
    night ? headlightEmission : noEmission
);

glColor3f(1.0f, 0.91f, 0.60f);

drawBox(1.655f, 1.69f, 0.62f, 0.82f, -0.58f, -0.30f);
drawBox(1.655f, 1.69f, 0.62f, 0.82f, 0.30f, 0.58f);

// Rear red tail lights.
glMaterialfv(
    GL_FRONT_AND_BACK,
    GL_EMISSION,
    night ? tailLightEmission : noEmission
);

glColor3f(0.78f, 0.035f, 0.025f);

drawBox(-1.69f, -1.655f, 0.60f, 0.83f, -0.58f, -0.30f);
drawBox(-1.69f, -1.655f, 0.60f, 0.83f, 0.30f, 0.58f);
// Day 5 - Blinking amber indicator lights.

const bool indicatorOn = (g_indicatorTime < 0.5f);

const GLfloat indicatorGlow[4] =
{
    1.0f, 0.35f, 0.015f, 1.0f
};

const GLfloat noIndicatorGlow[4] =
{
    0.0f, 0.0f, 0.0f, 1.0f
};

// Amber indicator colour.
if (indicatorOn)
{
    glColor3f(1.0f, 0.42f, 0.02f);
}
else
{
    glColor3f(0.20f, 0.08f, 0.01f);
}

// Glow only at night when the indicators are ON.
glMaterialfv(
    GL_FRONT_AND_BACK,
    GL_EMISSION,
    (night && indicatorOn) ? indicatorGlow : noIndicatorGlow
);

// Front left and right indicators.
drawBox(1.655f, 1.69f, 0.62f, 0.82f, -0.76f, -0.60f);
drawBox(1.655f, 1.69f, 0.62f, 0.82f,  0.60f,  0.76f);

// Rear left and right indicators.
drawBox(-1.69f, -1.655f, 0.62f, 0.82f, -0.76f, -0.60f);
drawBox(-1.69f, -1.655f, 0.62f, 0.82f,  0.60f,  0.76f);
// Reset emission for the remaining objects.
glMaterialfv(
    GL_FRONT_AND_BACK,
    GL_EMISSION,
    noEmission
);
        // Four wheels.
        drawWheel(-1.05f, -0.80f, vehicle.wheelAngle);
        drawWheel(-1.05f,  0.80f, vehicle.wheelAngle);
        drawWheel( 1.05f, -0.80f, vehicle.wheelAngle);
        drawWheel( 1.05f,  0.80f, vehicle.wheelAngle);

        glPopMatrix();
    }
}

void initializeVehicles()
{
    // Lane 1 (negative Z) travels towards +X.
    g_vehicles[0] = { -10.0f, LANE_CENTRE[0], 13.0f,  1.0f, 0.0f, 0.82f, 0.12f, 0.08f };
    g_vehicles[1] = { 150.0f, LANE_CENTRE[0], 17.0f,  1.0f, 0.0f, 0.10f, 0.32f, 0.82f };
    g_vehicles[2] = { 350.0f, LANE_CENTRE[0], 15.0f,  1.0f, 0.0f, 0.88f, 0.65f, 0.08f };

    // Lane 2 (positive Z) travels towards -X.
    g_vehicles[3] = { -35.0f, LANE_CENTRE[1], 14.0f, -1.0f, 0.0f, 0.12f, 0.68f, 0.28f };
    g_vehicles[4] = { 230.0f, LANE_CENTRE[1], 18.0f, -1.0f, 0.0f, 0.78f, 0.78f, 0.80f };
    g_vehicles[5] = { 430.0f, LANE_CENTRE[1], 16.0f, -1.0f, 0.0f, 0.12f, 0.66f, 0.72f };
}


void updateVehicles(float deltaTime)
{
    if (deltaTime <= 0.0f)
        return;

    // Clamp large frame times.
    if (deltaTime > 0.05f)
        deltaTime = 0.05f;

    // Keep indicator blinking continuously.
    g_indicatorTime += deltaTime;

    if (g_indicatorTime >= 1.0f)
        g_indicatorTime -= 1.0f;
     const bool redSignal = isTrafficLightRed();
     const bool yellowSignal = isTrafficLightYellow();

    for (int i = 0; i < VEHICLE_COUNT; ++i)
    {
        Vehicle& vehicle = g_vehicles[i];

        const float previousX = vehicle.x;

        //  Yellow light: slow down near the crossing.
float movementSpeed = vehicle.speed;

if (yellowSignal)
{
    const float brakingDistance = 25.0f;

    if (vehicle.direction > 0.0f)
    {
        const float stopX = 37.5f;

        if (vehicle.x >= stopX - brakingDistance &&
            vehicle.x <= stopX)
        {
            movementSpeed *= 0.45f;
        }
    }
    else
    {
        const float stopX = 46.1f;

        if (vehicle.x >= stopX &&
            vehicle.x <= stopX + brakingDistance)
        {
            movementSpeed *= 0.45f;
        }
    }
}

float nextX = vehicle.x
    + vehicle.direction * movementSpeed * deltaTime;

        // Day 11 - Stop vehicles at a red traffic signal.
       if (redSignal)
{
    if (vehicle.direction > 0.0f)
    {
        // Stop before the crossing when approaching from -X.
        const float stopX = 37.5f;

        if (vehicle.x <= stopX)
        {
            if (nextX > stopX)
                nextX = stopX;
        }
    }
    else
    {
        // Stop before the crossing when approaching from +X.
        const float stopX = 46.1f;

        if (vehicle.x >= stopX)
        {
            if (nextX < stopX)
                nextX = stopX;
        }
    }
}

        vehicle.x = nextX;

        // Rotate wheels according to actual vehicle movement.
        float travelled = vehicle.x - previousX;

        vehicle.wheelAngle += travelled * 95.0f;

        if (vehicle.wheelAngle > 360.0f ||
            vehicle.wheelAngle < -360.0f)
        {
            vehicle.wheelAngle =
                fmodf(vehicle.wheelAngle, 360.0f);
        }

        // Loop vehicles back to the other end of the road.
        if (vehicle.direction > 0.0f &&
            vehicle.x > VEHICLE_MAX_X)
        {
            vehicle.x = VEHICLE_MIN_X;
        }
        else if (vehicle.direction < 0.0f &&
                 vehicle.x < VEHICLE_MIN_X)
        {
            vehicle.x = VEHICLE_MAX_X;
        }
    }
}


void drawVehicles()
{
    // Keep vehicle drawing from changing the colour/material state of later objects.
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_LINE_BIT);

    for (int i = 0; i < VEHICLE_COUNT; ++i)
        drawVehicleModel(g_vehicles[i]);

    glPopAttrib();
}
