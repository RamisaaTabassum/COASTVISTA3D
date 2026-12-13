// CoastVista 3D - bird.cpp
// Day 9: More visible, natural-looking animated coastal seabirds.
// Coordinates: +X along the road, +Y up, +Z towards the sea.

#include "bird.h"
#include "config.h"
#include "lighting.h"
#include <GL/freeglut.h>
#include <cmath>

namespace
{
    const int BIRD_COUNT = 7;
    const float PI = 3.14159265358979323846f;
    const float BIRD_WRAP_X = ROAD_HALF_LENGTH + 100.0f;

    struct Bird
    {
        float x;
        float baseY;
        float z;
        float speed;
        float direction;
        float phase;
        float scale;
    };

    Bird g_birds[BIRD_COUNT];
   // Sunset flock formation transition.
float g_sunsetFlockBlend = 0.0f;

// Normal flying directions during daytime.
const float DAY_DIRECTIONS[BIRD_COUNT] =
{
    1.0f, -1.0f, 1.0f, -1.0f, 1.0f
};

// V-shaped formation offsets.
// Bird 2 is the leader.
const float FLOCK_X[BIRD_COUNT] =
{
    -14.0f, -7.0f, 0.0f, -7.0f, -14.0f
};

const float FLOCK_Z[BIRD_COUNT] =
{
    -9.0f, -4.5f, 0.0f, 4.5f, 9.0f
};

const float FLOCK_Y[BIRD_COUNT] =
{
    0.0f, 0.5f, 1.0f, 0.5f, 0.0f
};
    float clampDelta(float dt)
    {
        if (dt < 0.0f) return 0.0f;
        return (dt > 0.05f) ? 0.05f : dt;
    }

    // A broad, gently swept wing, built from several solid quad sections.
    // Local +Z is the direction from the body towards the wingtip.
    void drawWing()
    {
        const float leadingX[5]  = { 0.18f, 0.10f, -0.12f, -0.52f, -1.05f };
        const float trailingX[5] = { -0.28f, -0.86f, -1.28f, -1.72f, -1.88f };
        const float spanZ[5]     = { 0.10f, 0.72f, 1.48f, 2.28f, 3.18f };
        const float camberY[5]   = { 0.00f, 0.055f, 0.085f, 0.055f, 0.00f };

        // Main pale grey wing surface. Multiple sections give it width.
        glColor3f(0.72f, 0.76f, 0.79f);
        glBegin(GL_QUADS);
        for (int i = 0; i < 4; ++i)
        {
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(leadingX[i],     camberY[i],     spanZ[i]);
            glVertex3f(trailingX[i],    camberY[i]-0.025f, spanZ[i]);
            glVertex3f(trailingX[i+1],  camberY[i+1]-0.025f, spanZ[i+1]);
            glVertex3f(leadingX[i+1],   camberY[i+1],   spanZ[i+1]);
        }
        glEnd();

        // Darker outer primaries make the wingtip readable at a distance.
        glColor3f(0.28f, 0.32f, 0.36f);
        glBegin(GL_TRIANGLES);
        glVertex3f(-0.45f, 0.035f, 2.05f);
        glVertex3f(-1.72f, 0.010f, 2.20f);
        glVertex3f(-1.88f, 0.000f, 3.18f);

        glVertex3f(-0.45f, 0.035f, 2.05f);
        glVertex3f(-1.88f, 0.000f, 3.18f);
        glVertex3f(-0.95f, 0.015f, 3.05f);
        glEnd();

        // Feather separations: a few subtle lines, not a wireframe silhouette.
        glColor3f(0.43f, 0.47f, 0.50f);
        glLineWidth(1.2f);
        glBegin(GL_LINES);
        glVertex3f(-0.10f, 0.065f, 0.55f);
        glVertex3f(-1.20f, 0.030f, 2.92f);
        glVertex3f(-0.30f, 0.070f, 0.90f);
        glVertex3f(-1.48f, 0.020f, 2.75f);
        glVertex3f(-0.48f, 0.060f, 1.28f);
        glVertex3f(-1.68f, 0.010f, 2.48f);
        glEnd();
        glLineWidth(1.0f);
    }

    void drawBodyAndHead()
    {
        // Seagull body, slightly elongated in the direction of flight (+X).
        glColor3f(0.88f, 0.90f, 0.91f);
        glPushMatrix();
        glTranslatef(0.00f, 0.00f, 0.00f);
        glScalef(0.92f, 0.34f, 0.39f);
        glutSolidSphere(1.0, 16, 12);
        glPopMatrix();

        // Raised chest and neck blend into the head.


        // Beak, pointing forward.
        glColor3f(0.92f, 0.62f, 0.12f);
        glBegin(GL_TRIANGLES);
        glVertex3f(0.91f, 0.25f, -0.105f);
        glVertex3f(0.91f, 0.25f,  0.105f);
        glVertex3f(1.30f, 0.16f,  0.000f);
        glEnd();

        // Small dark eyes on both sides of the head.
        glColor3f(0.045f, 0.055f, 0.06f);
        glPushMatrix();
        glTranslatef(0.79f, 0.285f, 0.205f);
        glutSolidSphere(0.035, 8, 6);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(0.79f, 0.285f, -0.205f);
        glutSolidSphere(0.035, 8, 6);
        glPopMatrix();

        // Two short tail feathers.
        glColor3f(0.42f, 0.46f, 0.49f);
        glBegin(GL_TRIANGLES);
        glVertex3f(-0.58f, 0.06f, -0.12f);
        glVertex3f(-1.38f, 0.015f, -0.34f);
        glVertex3f(-1.10f, 0.015f,  0.00f);
        glVertex3f(-0.58f, 0.06f,  0.12f);
        glVertex3f(-1.10f, 0.015f, 0.00f);
        glVertex3f(-1.38f, 0.015f, 0.34f);
        glEnd();
    }

    void drawBird(const Bird& bird)
    {
        const float flap = sinf(bird.phase) * 34.0f;
        const float bob = sinf(bird.phase * 0.5f) * 0.32f;

        glPushMatrix();
        glTranslatef(bird.x, bird.baseY + bob, bird.z);

        // Local +X is the beak/front direction.
        if (bird.direction < 0.0f)
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f);

        glScalef(bird.scale, bird.scale, bird.scale);

        // Body first, then wings pivoted from either side of the torso.
        drawBodyAndHead();
// Near wing (+Z)
glPushMatrix();
glTranslatef(-0.08f, 0.20f, 0.28f);
glRotatef(-flap, 1.0f, 0.0f, 0.0f);
drawWing();
glPopMatrix();

// Far wing (-Z)
glPushMatrix();
glTranslatef(-0.08f, 0.20f, -0.28f);
glScalef(1.0f, 1.0f, -1.0f);
glRotatef(-flap, 1.0f, 0.0f, 0.0f);
drawWing();
glPopMatrix();

        glPopMatrix();
    }
}

void initializeBirds()
{
    // Five naturally sized coastal seagulls.

    g_birds[0] = { -42.0f, 19.0f, 30.0f,
        6.5f, 1.0f, 0.0f, 0.85f };

    g_birds[1] = { -12.0f, 23.0f, 44.0f,
        7.5f, -1.0f, 1.2f, 0.78f };

    g_birds[2] = { 20.0f, 20.0f, 56.0f,
        6.0f, 1.0f, 2.4f, 0.88f };

    g_birds[3] = { 52.0f, 25.0f, 38.0f,
        8.0f, -1.0f, 3.6f, 0.80f };

    g_birds[4] = { 82.0f, 21.0f, 64.0f,
        6.8f, 1.0f, 4.8f, 0.90f };
}

void updateBirds(float deltaTime)
{
    const float dt = clampDelta(deltaTime);

    if (dt <= 0.0f)
        return;

    // Detect Sunset mode.
    const bool sunsetMode =
        (getCurrentLightingMode() == LightingMode::Sunset);

    // Smoothly activate or deactivate flock formation.
    if (sunsetMode)
    {
        g_sunsetFlockBlend += dt * 0.55f;

        if (g_sunsetFlockBlend > 1.0f)
            g_sunsetFlockBlend = 1.0f;

        // All birds fly in the same direction during sunset.
        for (int i = 0; i < BIRD_COUNT; ++i)
            g_birds[i].direction = 1.0f;
    }
    else
    {
        g_sunsetFlockBlend -= dt * 0.55f;

        if (g_sunsetFlockBlend < 0.0f)
            g_sunsetFlockBlend = 0.0f;
    }

    // Update normal movement and wing animation.
    for (int i = 0; i < BIRD_COUNT; ++i)
    {
        Bird& bird = g_birds[i];

        bird.x += bird.direction * bird.speed * dt;

        bird.phase +=
            dt * (4.6f + 0.22f * static_cast<float>(i));

        if (bird.phase > 2.0f * PI)
            bird.phase -= 2.0f * PI;

        // Wrap around the coastal scene.
        if (bird.x > BIRD_WRAP_X)
            bird.x = -BIRD_WRAP_X;
        else if (bird.x < -BIRD_WRAP_X)
            bird.x = BIRD_WRAP_X;
    }

    // Sunset: gather birds into a V-shaped formation.
    if (g_sunsetFlockBlend > 0.001f)
    {
        const float leaderX = g_birds[2].x;

        const float leaderY = 23.0f;
        const float leaderZ = 46.0f;

        // Smooth interpolation, avoiding sudden jumps.
        const float alpha =
            (1.0f - expf(-dt * 2.2f)) *
            g_sunsetFlockBlend;

        for (int i = 0; i < BIRD_COUNT; ++i)
        {
            Bird& bird = g_birds[i];

            const float targetX = leaderX + FLOCK_X[i];
            const float targetY = leaderY + FLOCK_Y[i];
            const float targetZ = leaderZ + FLOCK_Z[i];

            bird.x += (targetX - bird.x) * alpha;

            bird.baseY +=
                (targetY - bird.baseY) * alpha;

            bird.z +=
                (targetZ - bird.z) * alpha;
        }
    }

    // Restore normal flying directions after leaving Sunset.
    if (!sunsetMode && g_sunsetFlockBlend <= 0.001f)
    {
        for (int i = 0; i < BIRD_COUNT; ++i)
            g_birds[i].direction = DAY_DIRECTIONS[i];
    }
}

void drawBirds()
{
    // Preserve rendering state for the scene objects drawn later.
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);

    for (int i = 0; i < BIRD_COUNT; ++i)
        drawBird(g_birds[i]);

    glPopAttrib();
}
