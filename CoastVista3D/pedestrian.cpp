// CoastVista 3D - pedestrian.cpp
// Day 6 improvement: smoother low-poly pedestrians with a more natural gait.
// Coordinates: +X along the road, +Y up, +Z towards the sea.

#include "pedestrian.h"
#include "config.h"

#include <GL/freeglut.h>
#include <cmath>

namespace
{
    const int PEDESTRIAN_COUNT = 4;
    const float WALK_MIN_X = -ROAD_HALF_LENGTH - 12.0f;
    const float WALK_MAX_X =  ROAD_HALF_LENGTH + 12.0f;
    const float WALKWAY_Y = SIDEWALK_H + 0.025f;
    const float TWO_PI = 6.28318530718f;

    struct Pedestrian
    {
        float x;
        float z;
        float speed;
        float direction;
        float phase;
        float shirtR, shirtG, shirtB;
        float pantsR, pantsG, pantsB;
        float skinR, skinG, skinB;
    };

    Pedestrian g_pedestrians[PEDESTRIAN_COUNT];

    void drawEllipsoid(
        float x, float y, float z,
        float sx, float sy, float sz,
        float red, float green, float blue)
    {
        glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(sx, sy, sz);
        glColor3f(red, green, blue);
        glutSolidSphere(1.0, 12, 10);
        glPopMatrix();
    }

    // Draw a rounded limb pointing down the local -Y axis.
    void drawRoundedLimb(float length, float radius,
                         float red, float green, float blue)
    {
        drawEllipsoid(0.0f, -length * 0.5f, 0.0f,
                      radius, length * 0.68f, radius,
                      red, green, blue);
    }

    void drawLeg(float hipX, float swing, float kneeBend,
                 const Pedestrian& person)
    {
        glPushMatrix();
        glTranslatef(hipX, 0.82f, 0.0f);
        // For a person facing local +Z, rotation around X swings the leg
        // forwards and backwards rather than sideways.
        glRotatef(swing, 1.0f, 0.0f, 0.0f);

        // Upper leg.
        drawRoundedLimb(0.42f, 0.105f,
                        person.pantsR, person.pantsG, person.pantsB);

        // Knee joint and lower leg.
        glTranslatef(0.0f, -0.42f, 0.0f);
        drawEllipsoid(0.0f, 0.0f, 0.0f,
                      0.09f, 0.095f, 0.09f,
                      person.pantsR, person.pantsG, person.pantsB);
        glRotatef(kneeBend, 1.0f, 0.0f, 0.0f);
        drawRoundedLimb(0.36f, 0.078f,
                        person.pantsR * 0.94f,
                        person.pantsG * 0.94f,
                        person.pantsB * 0.94f);

        // Shoe: toe points along local +Z.
        glTranslatef(0.0f, -0.32f, 0.105f);
        drawEllipsoid(0.0f, 0.0f, 0.025f,
                      0.115f, 0.075f, 0.22f,
                      0.075f, 0.065f, 0.055f);
        glPopMatrix();
    }

    void drawArm(float shoulderX, float swing,
                 const Pedestrian& person)
    {
        glPushMatrix();
        glTranslatef(shoulderX, 1.52f, 0.0f);
        // Arms swing opposite to the legs, around the walking axis.
        glRotatef(swing, 1.0f, 0.0f, 0.0f);

        drawRoundedLimb(0.36f, 0.075f,
                        person.shirtR, person.shirtG, person.shirtB);

        // Elbow and forearm.
        glTranslatef(0.0f, -0.36f, 0.0f);
        drawEllipsoid(0.0f, 0.0f, 0.0f,
                      0.068f, 0.07f, 0.068f,
                      person.skinR, person.skinG, person.skinB);
        glRotatef(-swing * 0.30f - 8.0f, 1.0f, 0.0f, 0.0f);
        drawRoundedLimb(0.32f, 0.062f,
                        person.skinR, person.skinG, person.skinB);

        // Hand.
        glTranslatef(0.0f, -0.30f, 0.015f);
        drawEllipsoid(0.0f, -0.035f, 0.0f,
                      0.065f, 0.085f, 0.065f,
                      person.skinR, person.skinG, person.skinB);
        glPopMatrix();
    }

    void drawPedestrianModel(const Pedestrian& person)
    {
        const float gait = sinf(person.phase);
        const float legSwing = gait * 27.0f;
        const float oppositeSwing = -legSwing;
        const float kneeA = (gait < 0.0f) ? -gait * 18.0f : 2.0f;
        const float kneeB = (gait > 0.0f) ? gait * 18.0f : 2.0f;
        const float bodyBob = 0.018f * (0.5f + 0.5f * cosf(2.0f * person.phase));

        glPushMatrix();
        glTranslatef(person.x, WALKWAY_Y + bodyBob, person.z);

        // Model faces local +Z. Rotate it to follow the X-axis promenade.
        glRotatef(person.direction > 0.0f ? 90.0f : -90.0f,
                  0.0f, 1.0f, 0.0f);

        // Shoes, legs and hips.
        drawLeg(-0.115f, legSwing, kneeA, person);
        drawLeg( 0.115f, oppositeSwing, kneeB, person);

        drawEllipsoid(0.0f, 0.82f, 0.0f,
                      0.235f, 0.19f, 0.16f,
                      person.pantsR, person.pantsG, person.pantsB);

        // Torso: rounded shirt rather than a hard rectangular block.
        drawEllipsoid(0.0f, 1.22f, 0.0f,
                      0.285f, 0.405f, 0.185f,
                      person.shirtR, person.shirtG, person.shirtB);

        // Slight shoulder shape and collar.
        drawEllipsoid(0.0f, 1.48f, 0.0f,
                      0.285f, 0.13f, 0.18f,
                      person.shirtR * 0.96f,
                      person.shirtG * 0.96f,
                      person.shirtB * 0.96f);
        drawEllipsoid(0.0f, 1.57f, 0.0f,
                      0.075f, 0.11f, 0.075f,
                      person.skinR, person.skinG, person.skinB);

        // Arms swing opposite to the legs.
        drawArm(-0.30f, oppositeSwing * 0.82f, person);
        drawArm( 0.30f, legSwing * 0.82f, person);

        // Head, ears and simple facial details. Local +Z is the face.
        drawEllipsoid(0.0f, 1.79f, 0.0f,
                      0.155f, 0.19f, 0.15f,
                      person.skinR, person.skinG, person.skinB);
        drawEllipsoid(-0.155f, 1.80f, 0.0f,
                      0.035f, 0.055f, 0.045f,
                      person.skinR * 0.95f,
                      person.skinG * 0.95f,
                      person.skinB * 0.95f);
        drawEllipsoid(0.155f, 1.80f, 0.0f,
                      0.035f, 0.055f, 0.045f,
                      person.skinR * 0.95f,
                      person.skinG * 0.95f,
                      person.skinB * 0.95f);

        // Hair cap and fringe.
        drawEllipsoid(0.0f, 1.925f, -0.005f,
                      0.16f, 0.085f, 0.155f,
                      0.075f, 0.052f, 0.038f);
        drawEllipsoid(0.0f, 1.875f, 0.125f,
                      0.115f, 0.045f, 0.045f,
                      0.075f, 0.052f, 0.038f);

        // Eyes and nose are subtle, so they do not look oversized at a distance.
        drawEllipsoid(-0.052f, 1.81f, 0.139f,
                      0.018f, 0.022f, 0.012f,
                      0.035f, 0.028f, 0.022f);
        drawEllipsoid(0.052f, 1.81f, 0.139f,
                      0.018f, 0.022f, 0.012f,
                      0.035f, 0.028f, 0.022f);
        drawEllipsoid(0.0f, 1.775f, 0.157f,
                      0.025f, 0.035f, 0.025f,
                      person.skinR * 0.90f,
                      person.skinG * 0.90f,
                      person.skinB * 0.90f);

        glPopMatrix();
    }
}

void initializePedestrians()
{
    // Keep walkers on the land-side footpath (approximately Z = -7.35).
    // Different colours and phases make the group look less synchronized.
    g_pedestrians[0] = {
        -35.0f, -7.35f, 1.05f,  1.0f, 0.0f,
        0.12f, 0.36f, 0.78f, 0.12f, 0.13f, 0.16f,
        0.78f, 0.57f, 0.40f
    };
    g_pedestrians[1] = {
        95.0f, -7.35f, 1.20f, -1.0f, 1.4f,
        0.76f, 0.18f, 0.12f, 0.16f, 0.17f, 0.20f,
        0.88f, 0.68f, 0.50f
    };
    g_pedestrians[2] = {
        260.0f, -7.35f, 0.92f,  1.0f, 2.7f,
        0.12f, 0.56f, 0.34f, 0.10f, 0.11f, 0.14f,
        0.66f, 0.43f, 0.29f
    };
    g_pedestrians[3] = {
        470.0f, -7.35f, 1.12f, -1.0f, 4.0f,
        0.68f, 0.48f, 0.12f, 0.18f, 0.16f, 0.13f,
        0.82f, 0.61f, 0.43f
    };
}

void updatePedestrians(float deltaTime)
{
    if (deltaTime <= 0.0f)
        return;

    // Clamp large frame times to prevent visible jumps.
    if (deltaTime > 0.05f)
        deltaTime = 0.05f;

    for (int i = 0; i < PEDESTRIAN_COUNT; ++i)
    {
        Pedestrian& person = g_pedestrians[i];
        person.x += person.direction * person.speed * deltaTime;
        person.phase += deltaTime * person.speed * 5.5f;

        if (person.phase >= TWO_PI)
            person.phase = fmodf(person.phase, TWO_PI);

        // Turn around at the ends of the promenade.
        if (person.x >= WALK_MAX_X)
        {
            person.x = WALK_MAX_X;
            person.direction = -1.0f;
        }
        else if (person.x <= WALK_MIN_X)
        {
            person.x = WALK_MIN_X;
            person.direction = 1.0f;
        }
    }
}

void drawPedestrians()
{
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT |
                 GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT);

    for (int i = 0; i < PEDESTRIAN_COUNT; ++i)
        drawPedestrianModel(g_pedestrians[i]);

    glPopAttrib();
}
