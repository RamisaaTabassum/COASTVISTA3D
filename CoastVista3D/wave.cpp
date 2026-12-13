// CoastVista 3D - wave.cpp
// Animated coastal wave crests and soft foam ribbons.
// Coordinate system: +X along the coast, +Y up, +Z towards the sea.

#include "wave.h"
#include "config.h"

#include <GL/freeglut.h>
#include <cmath>

namespace
{
    const int WAVE_COUNT = 6;
    const float WAVE_MIN_Z = 37.0f;
    const float WAVE_SPACING = 42.0f;
    const float WAVE_TRAVEL_SPAN = WAVE_COUNT * WAVE_SPACING;
    const float WAVE_X_STEP = 10.0f;
    const float TWO_PI = 6.28318530718f;

    float g_waveZ[WAVE_COUNT] =
    {
        WAVE_MIN_Z + 4.0f,
        WAVE_MIN_Z + 46.0f,
        WAVE_MIN_Z + 88.0f,
        WAVE_MIN_Z + 130.0f,
        WAVE_MIN_Z + 172.0f,
        WAVE_MIN_Z + 214.0f
    };

    const float g_waveSpeed[WAVE_COUNT] =
    {
        5.0f, 5.35f, 4.8f, 5.2f, 4.95f, 5.15f
    };

    float g_wavePhase = 0.0f;

    float waveShape(float x, float phase)
    {
        return 0.72f * sinf(x * 0.018f + phase)
             + 0.24f * sinf(x * 0.043f - phase * 1.65f)
             + 0.10f * sinf(x * 0.079f + phase * 0.72f);
    }

    float waveWidth(float x, float phase)
    {
        return 0.72f + 0.22f * (0.5f + 0.5f * sinf(x * 0.026f + phase));
    }

    void drawFoamRibbon(float baseZ, float phase, float side)
    {
        const float y = SEA_Y + 0.035f;

        glBegin(GL_TRIANGLE_STRIP);
        for (float x = -WORLD_HALF_LENGTH; x <= WORLD_HALF_LENGTH; x += WAVE_X_STEP)
        {
            const float centreZ = baseZ + waveShape(x, phase);
            const float width = waveWidth(x, phase) * side;
            const float edgeZ = centreZ + width;

            // Brighter foam near the crest, fading smoothly at the outer edge.
            glColor4f(0.78f, 0.94f, 1.0f, 0.34f);
            glVertex3f(x, y, centreZ);

            glColor4f(0.48f, 0.82f, 0.92f, 0.0f);
            glVertex3f(x, y, edgeZ);
        }
        glEnd();
    }

    void drawFoamHighlight(float baseZ, float phase)
    {
        glLineWidth(1.15f);
        glColor4f(0.88f, 0.97f, 1.0f, 0.42f);
        glBegin(GL_LINE_STRIP);

        const float y = SEA_Y + 0.043f;
        for (float x = -WORLD_HALF_LENGTH; x <= WORLD_HALF_LENGTH; x += WAVE_X_STEP)
        {
            const float centreZ = baseZ + waveShape(x, phase);
            glVertex3f(x, y, centreZ);
        }

        glEnd();
        glLineWidth(1.0f);
    }
}

void initializeWaves()
{
    g_waveZ[0] = WAVE_MIN_Z + 4.0f;
    g_waveZ[1] = WAVE_MIN_Z + 46.0f;
    g_waveZ[2] = WAVE_MIN_Z + 88.0f;
    g_waveZ[3] = WAVE_MIN_Z + 130.0f;
    g_waveZ[4] = WAVE_MIN_Z + 172.0f;
    g_waveZ[5] = WAVE_MIN_Z + 214.0f;
    g_wavePhase = 0.0f;
}

void updateWaves(float deltaTime)
{
    if (deltaTime <= 0.0f)
        return;

    // Prevent a large time step from making wave crests jump visibly.
    if (deltaTime > 0.05f)
        deltaTime = 0.05f;

    g_wavePhase += deltaTime * 1.15f;
    if (g_wavePhase >= TWO_PI)
        g_wavePhase = fmodf(g_wavePhase, TWO_PI);

    // Waves travel from deeper water (+Z) towards the shoreline (-Z).
    for (int i = 0; i < WAVE_COUNT; ++i)
    {
        g_waveZ[i] -= g_waveSpeed[i] * deltaTime;
        if (g_waveZ[i] < WAVE_MIN_Z)
            g_waveZ[i] += WAVE_TRAVEL_SPAN;
    }
}

void drawWaves()
{
    // Keep the current scene's lighting, blend and depth settings unchanged.
    glPushAttrib(
        GL_ENABLE_BIT |
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT |
        GL_CURRENT_BIT |
        GL_LINE_BIT
    );

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (int i = 0; i < WAVE_COUNT; ++i)
    {
        const float phase = g_wavePhase + i * 0.73f;

        // Two soft foam shoulders around each moving crest.
        drawFoamRibbon(g_waveZ[i], phase, -1.0f);
        drawFoamRibbon(g_waveZ[i], phase, 1.0f);
        drawFoamHighlight(g_waveZ[i], phase);
    }

    glPopAttrib();
}
