
// CoastVista 3D - Day 11: 3D Automatic Traffic Signal

#include "traffic_signal.h"
#include "config.h"
#include <GL/freeglut.h>

namespace
{
    TrafficLightState g_signalState = TrafficLightState::Red;
    float g_signalTimer = 0.0f;

   const float GREEN_DURATION  = 8.0f;
const float YELLOW_DURATION = 2.0f;
const float RED_DURATION    = 12.0f;

    // Draw one traffic light lens.
    void drawSignalLens(
        float x, float y, float z,
        float red, float green, float blue,
        bool active)
    {
        const GLfloat glowOn[4] =
            { red, green, blue, 1.0f };

        const GLfloat glowOff[4] =
            { 0.0f, 0.0f, 0.0f, 1.0f };

        glMaterialfv(
            GL_FRONT_AND_BACK,
            GL_EMISSION,
            active ? glowOn : glowOff
        );

        if (active)
            glColor3f(red, green, blue);
        else
            glColor3f(red * 0.22f, green * 0.22f, blue * 0.22f);

        glPushMatrix();
        glTranslatef(x, y, z);
        glutSolidSphere(0.16f, 16, 12);
        glPopMatrix();
        // Reset emission after drawing each signal bulb.
const GLfloat noEmission[4] =
{
    0.0f, 0.0f, 0.0f, 1.0f
};

glMaterialfv(
    GL_FRONT_AND_BACK,
    GL_EMISSION,
    noEmission
);
    }

    // Draw a traffic signal pole and its two-sided light head.
    void drawSignalPole(float x, float z)
    {
        glPushMatrix();

        // Vertical metal pole.
        glColor3f(0.20f, 0.21f, 0.23f);

        glPushMatrix();
        glTranslatef(x, 2.3f, z);
        glScalef(0.16f, 4.6f, 0.16f);
        glutSolidCube(1.0f);
        glPopMatrix();

        // Black traffic signal housing.
        glColor3f(0.035f, 0.04f, 0.045f);

        glPushMatrix();
        glTranslatef(x, 4.45f, z);
        glScalef(0.42f, 1.65f, 0.82f);
        glutSolidCube(1.0f);
        glPopMatrix();

        const bool redOn =
            (g_signalState == TrafficLightState::Red);

        const bool yellowOn =
            (g_signalState == TrafficLightState::Yellow);

        const bool greenOn =
            (g_signalState == TrafficLightState::Green);

        // Both faces are visible to traffic approaching from either direction.
        for (int side = -1; side <= 1; side += 2)
        {
            const float faceX = x + side * 0.23f;

            drawSignalLens(
                faceX, 4.90f, z,
                1.0f, 0.015f, 0.01f, redOn
            );

            drawSignalLens(
                faceX, 4.45f, z,
                1.0f, 0.55f, 0.015f, yellowOn
            );

            drawSignalLens(
                faceX, 4.00f, z,
                0.015f, 1.0f, 0.08f, greenOn
            );
        }

        glPopMatrix();
    }
}

// Initialize traffic signals.
void initializeTrafficSignal()
{
    g_signalState = TrafficLightState::Red;
    g_signalTimer = 0.0f;
}
// Automatic Green -> Yellow -> Red -> Green cycle.
void updateTrafficSignal(float deltaTime)
{
    if (deltaTime <= 0.0f)
        return;

    if (deltaTime > 0.1f)
        deltaTime = 0.1f;

    g_signalTimer += deltaTime;

    switch (g_signalState)
    {
        case TrafficLightState::Green:
            if (g_signalTimer >= GREEN_DURATION)
            {
                g_signalState = TrafficLightState::Yellow;
                g_signalTimer = 0.0f;
            }
            break;

        case TrafficLightState::Yellow:
            if (g_signalTimer >= YELLOW_DURATION)
            {
                g_signalState = TrafficLightState::Red;
                g_signalTimer = 0.0f;
            }
            break;

        case TrafficLightState::Red:
            if (g_signalTimer >= RED_DURATION)
            {
                g_signalState = TrafficLightState::Green;
                g_signalTimer = 0.0f;
            }
            break;
    }
}

// Draw two traffic signal assemblies near the crossing at X = 40.
void drawTrafficSignal()
{
    glPushAttrib(
        GL_CURRENT_BIT |
        GL_ENABLE_BIT |
        GL_LIGHTING_BIT
    );

    const float signalZ = ROAD_HALF_WIDTH + 0.75f;

    drawSignalPole(40.0f, -signalZ);
    drawSignalPole(40.0f,  signalZ);

    // Reset emission.
    const GLfloat noEmission[4] =
        { 0.0f, 0.0f, 0.0f, 1.0f };

    glMaterialfv(
        GL_FRONT_AND_BACK,
        GL_EMISSION,
        noEmission
    );

    glPopAttrib();
}

// Return current traffic light state.
TrafficLightState getTrafficLightState()
{
    return g_signalState;
}

// Check whether vehicles should stop.
bool isTrafficLightRed()
{
    return g_signalState == TrafficLightState::Red;
}
bool isTrafficLightYellow()
{
    return g_signalState == TrafficLightState::Yellow;
}