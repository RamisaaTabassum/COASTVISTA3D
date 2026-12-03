// CoastVista 3D - lighting.cpp
// Owner: Nafija Rahman
// Day 3: Day, Sunset and Night lighting presets.
// Day 4 (Nafija): Better lighting presets and two nearby night lamps.

#include "lighting.h"

namespace
{
    // The current mode is read by scenery.cpp for glowing lamp panels.
    LightingMode s_currentMode = LightingMode::Day;

    // Match the existing fixed lamp layout in scenery.cpp.
    const float LAMP_START_X = -900.0f;
    const float LAMP_SPACING = 120.0f;
    const int LAMP_COUNT = 16;
    const float LAMP_Z = 7.5f;

    // Recover camera world-X from the current view matrix.
    // applyLightingMode() is called after gluLookAt() in main.cpp.
    float cameraWorldX()
    {
        GLfloat m[16];
        glGetFloatv(GL_MODELVIEW_MATRIX, m);
        return -(m[0] * m[12] + m[1] * m[13] + m[2] * m[14]);
    }

    // OpenGL fixed-function supports several lights. Use two near the camera.
    // Other lamp panels still glow at night without expensive extra lights.
    void updateStreetLamps(LightingMode mode)
    {
        if (mode != LightingMode::Night)
        {
            glDisable(GL_LIGHT1);
            glDisable(GL_LIGHT2);
            return;
        }

        const float camX = cameraWorldX();
        int nearest = static_cast<int>(
            floorf((camX - LAMP_START_X) / LAMP_SPACING + 0.5f)
        );
        if (nearest < 0) nearest = 0;
        if (nearest > LAMP_COUNT - 1) nearest = LAMP_COUNT - 1;

        const float nearestX = LAMP_START_X + nearest * LAMP_SPACING;
        int second = nearest + (camX >= nearestX ? 1 : -1);
        if (second < 0 || second >= LAMP_COUNT)
            second = (nearest == 0) ? 1 : nearest - 1;

        const int indices[2] = { nearest, second };
        const GLenum lights[2] = { GL_LIGHT1, GL_LIGHT2 };
        const GLfloat ambient[4] = { 0.01f, 0.008f, 0.004f, 1.0f };
        const GLfloat diffuse[4] = { 1.00f, 0.78f, 0.43f, 1.0f };
        const GLfloat specular[4] = { 0.25f, 0.19f, 0.09f, 1.0f };

        for (int i = 0; i < 2; ++i)
        {
            // Position matches the lamp heads created in scenery.cpp.
            const GLfloat position[4] = {
                LAMP_START_X + indices[i] * LAMP_SPACING,
                SIDEWALK_H + 6.08f,
                LAMP_Z + 0.86f,
                1.0f
            };
            glEnable(lights[i]);
            glLightfv(lights[i], GL_AMBIENT, ambient);
            glLightfv(lights[i], GL_DIFFUSE, diffuse);
            glLightfv(lights[i], GL_SPECULAR, specular);
            glLightfv(lights[i], GL_POSITION, position);
            glLightf(lights[i], GL_CONSTANT_ATTENUATION, 0.6f);
            glLightf(lights[i], GL_LINEAR_ATTENUATION, 0.030f);
            glLightf(lights[i], GL_QUADRATIC_ATTENUATION, 0.003f);
        }
    }

    // Apply common OpenGL lighting and material settings.
    void applyPreset(
        const GLfloat sceneAmbient[4],
        const GLfloat lightAmbient[4],
        const GLfloat lightDiffuse[4],
        const GLfloat lightSpecular[4],
        const GLfloat lightPosition[4],
        const GLfloat materialSpecular[4],
        GLfloat shininess,
        const GLfloat clearColor[4]
    )
    {
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_NORMALIZE);

        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(
            GL_FRONT_AND_BACK,
            GL_AMBIENT_AND_DIFFUSE
        );

        // Global scene lighting.
        glLightModelfv(
            GL_LIGHT_MODEL_AMBIENT,
            sceneAmbient
        );

        // Main directional light.
        glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
        glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
        glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

        // Surface material settings.
        glMaterialfv(
            GL_FRONT_AND_BACK,
            GL_SPECULAR,
            materialSpecular
        );

        glMaterialf(
            GL_FRONT_AND_BACK,
            GL_SHININESS,
            shininess
        );

        glClearColor(
            clearColor[0],
            clearColor[1],
            clearColor[2],
            clearColor[3]
        );
    }
}

// ---------------------------------------------------------
// DAY LIGHTING
// ---------------------------------------------------------

void setDayLighting()
{
    const GLfloat sceneAmbient[4] =
        { 0.25f, 0.28f, 0.32f, 1.0f };

    const GLfloat lightAmbient[4] =
        { 0.08f, 0.08f, 0.08f, 1.0f };

    const GLfloat lightDiffuse[4] =
        { 0.88f, 0.84f, 0.76f, 1.0f };

    const GLfloat lightSpecular[4] =
        { 0.15f, 0.15f, 0.15f, 1.0f };

    const GLfloat lightPosition[4] =
        { SUN_DIR[0], SUN_DIR[1], SUN_DIR[2], 0.0f };

    const GLfloat materialSpecular[4] =
        { 0.18f, 0.18f, 0.18f, 1.0f };

    const GLfloat clearColor[4] =
        { 0.74f, 0.86f, 0.95f, 1.0f };

    applyPreset(
        sceneAmbient,
        lightAmbient,
        lightDiffuse,
        lightSpecular,
        lightPosition,
        materialSpecular,
        24.0f,
        clearColor
    );
}

// ---------------------------------------------------------
// SUNSET LIGHTING
// ---------------------------------------------------------

void setSunsetLighting()
{
    const GLfloat sceneAmbient[4] =
        { 0.24f, 0.13f, 0.11f, 1.0f };

    const GLfloat lightAmbient[4] =
        { 0.18f, 0.08f, 0.05f, 1.0f };

    const GLfloat lightDiffuse[4] =
        { 1.00f, 0.48f, 0.25f, 1.0f };

    const GLfloat lightSpecular[4] =
        { 0.24f, 0.12f, 0.08f, 1.0f };

    const GLfloat lightPosition[4] =
        { -0.70f, 0.32f, 0.45f, 0.0f };

    const GLfloat materialSpecular[4] =
        { 0.20f, 0.12f, 0.08f, 1.0f };

    const GLfloat clearColor[4] =
        { 0.95f, 0.42f, 0.22f, 1.0f };

    applyPreset(
        sceneAmbient,
        lightAmbient,
        lightDiffuse,
        lightSpecular,
        lightPosition,
        materialSpecular,
        20.0f,
        clearColor
    );
}

// ---------------------------------------------------------
// NIGHT LIGHTING
// ---------------------------------------------------------

void setNightLighting()
{
    const GLfloat sceneAmbient[4] =
        { 0.045f, 0.060f, 0.11f, 1.0f };

    const GLfloat lightAmbient[4] =
        { 0.04f, 0.06f, 0.12f, 1.0f };

    const GLfloat lightDiffuse[4] =
        { 0.18f, 0.25f, 0.42f, 1.0f };

    const GLfloat lightSpecular[4] =
        { 0.08f, 0.11f, 0.20f, 1.0f };

    const GLfloat lightPosition[4] =
        { 0.20f, 0.75f, 0.35f, 0.0f };

    const GLfloat materialSpecular[4] =
        { 0.10f, 0.14f, 0.24f, 1.0f };

    const GLfloat clearColor[4] =
        { 0.015f, 0.025f, 0.08f, 1.0f };

    applyPreset(
        sceneAmbient,
        lightAmbient,
        lightDiffuse,
        lightSpecular,
        lightPosition,
        materialSpecular,
        12.0f,
        clearColor
    );
}

// ---------------------------------------------------------
// INITIALIZATION AND MODE SELECTION
// ---------------------------------------------------------

void initializeSceneLighting()
{
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);

    setDayLighting();
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
}

void applyLightingMode(LightingMode mode)
{
    s_currentMode = mode;
    switch (mode)
    {
    case LightingMode::Day:
        setDayLighting();
        break;

    case LightingMode::Sunset:
        setSunsetLighting();
        break;

    case LightingMode::Night:
        setNightLighting();
        break;

    default:
        setDayLighting();
        break;
    }
    updateStreetLamps(s_currentMode);
}

LightingMode getCurrentLightingMode()
{
    return s_currentMode;
}
