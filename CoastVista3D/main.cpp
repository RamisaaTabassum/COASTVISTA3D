// CoastVista 3D - main.cpp
// Day 1: Window, render loop, camera and projection.
// Day 3: Integrated day, sunset and night lighting.
//
// Coordinates: +X along road, +Y up, +Z towards sea.

#define _USE_MATH_DEFINES

#include <cmath>
#include <cstdio>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

#include <GL/freeglut.h>

#include "config.h"
#include "scene.h"
#include "scenery.h"
#include "lighting.h"

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

namespace
{
    struct Camera
    {
        float x, y, z;
        float yaw;
        float pitch;
    };

    Camera g_cam = {
        CAM_START_X,
        CAM_START_Y,
        CAM_START_Z,
        CAM_START_YAW,
        CAM_START_PITCH
    };

    int g_lastMs = 0;
    float g_time = 0.0f;
    int g_frames = 0;
    int g_fpsClockMs = 0;

    // Day 4: camera input and movement configuration.
    bool g_keys[256] = {};
    bool g_mouseDragging = false;
    bool g_mouseAnchorReady = false;
    int g_lastMouseX = 0;
    int g_lastMouseY = 0;
    int g_mouseDragEvents = 0;

    const float CAMERA_SPEED = 18.0f;        // units per second
    const float MOUSE_SENSITIVITY = 0.18f;   // degrees per mouse pixel
    const float CAMERA_MAX_PITCH = 85.0f;
    const float CAMERA_MIN_Y = 0.7f;
    const float CAMERA_MAX_Y = 120.0f;

    // Current lighting mode.
    LightingMode g_lightingMode = LightingMode::Day;

    inline float deg2rad(float d)
    {
        return d * 3.14159265f / 180.0f;
    }

    inline float mixf(float a, float b, float t)
    {
        return a + (b - a) * t;
    }

    inline float clamp01(float v)
    {
        return v < 0.0f ? 0.0f :
            (v > 1.0f ? 1.0f : v);
    }

    // ---------------------------------------------------------
    // DAY 4: CAMERA HELPERS
    // ---------------------------------------------------------

    inline float clampf(float value, float lo, float hi)
    {
        return value < lo ? lo : (value > hi ? hi : value);
    }

    unsigned char normalizeKey(unsigned char key)
    {
        if (key >= 'A' && key <= 'Z')
            return static_cast<unsigned char>(key - 'A' + 'a');
        return key;
    }

    void clearMovementKeys()
    {
        for (int i = 0; i < 256; ++i)
            g_keys[i] = false;
    }

    void resetCamera()
    {
        g_cam = { CAM_START_X, CAM_START_Y, CAM_START_Z,
                  CAM_START_YAW, CAM_START_PITCH };
        g_mouseDragging = false;
        g_mouseAnchorReady = false;
        clearMovementKeys();
        glutPostRedisplay();
    }

    // Move horizontally in the direction the camera faces.
    // Q and E change height without tilting the movement vector.
    void updateCamera(float dt)
    {
        float forward = (g_keys['w'] ? 1.0f : 0.0f)
            - (g_keys['s'] ? 1.0f : 0.0f);
        float side = (g_keys['d'] ? 1.0f : 0.0f)
            - (g_keys['a'] ? 1.0f : 0.0f);
        float vertical = (g_keys['e'] ? 1.0f : 0.0f)
            - (g_keys['q'] ? 1.0f : 0.0f);

        float magnitude = sqrtf(forward * forward
            + side * side + vertical * vertical);
        if (magnitude <= 0.0f)
            return;

        // Keep diagonal motion the same speed as straight motion.
        forward /= magnitude;
        side /= magnitude;
        vertical /= magnitude;

        const float yaw = deg2rad(g_cam.yaw);
        const float step = CAMERA_SPEED * dt;

        g_cam.x += (cosf(yaw) * forward - sinf(yaw) * side) * step;
        g_cam.z += (sinf(yaw) * forward + cosf(yaw) * side) * step;
        g_cam.y += vertical * step;

        // Prevent the camera from leaving the modeled scene entirely.
        g_cam.x = clampf(g_cam.x, -WORLD_HALF_LENGTH + 5.0f,
            WORLD_HALF_LENGTH - 5.0f);
        g_cam.z = clampf(g_cam.z, WORLD_Z_LAND + 5.0f,
            WORLD_Z_SEA - 5.0f);
        g_cam.y = clampf(g_cam.y, CAMERA_MIN_Y, CAMERA_MAX_Y);
    }

    // ---------------------------------------------------------
    // SKY COLOURS
    // ---------------------------------------------------------

    void getSkyColors(GLfloat horizon[3], GLfloat top[3])
    {
        static const GLfloat sunsetHorizon[3] =
        { 0.98f, 0.42f, 0.20f };

        static const GLfloat sunsetTop[3] =
        { 0.28f, 0.12f, 0.32f };

        static const GLfloat nightHorizon[3] =
        { 0.015f, 0.025f, 0.08f };

        static const GLfloat nightTop[3] =
        { 0.005f, 0.008f, 0.03f };

        const GLfloat* h = SKY_HORIZON;
        const GLfloat* t = SKY_TOP;

        if (g_lightingMode == LightingMode::Sunset)
        {
            h = sunsetHorizon;
            t = sunsetTop;
        }
        else if (g_lightingMode == LightingMode::Night)
        {
            h = nightHorizon;
            t = nightTop;
        }

        for (int i = 0; i < 3; ++i)
        {
            horizon[i] = h[i];
            top[i] = t[i];
        }
    }

    // ---------------------------------------------------------
    // SKY RENDERING
    // ---------------------------------------------------------

    void drawSky()
    {
        GLfloat horizon[3];
        GLfloat top[3];

        getSkyColors(horizon, top);

        float t =
            tanf(deg2rad(g_cam.pitch)) /
            tanf(deg2rad(FOV_Y * 0.5f));

        float hy = clamp01(0.5f - 0.5f * t);
        float k = clamp01((1.0f - hy) / 0.65f);

        GLfloat skyTop[3];

        for (int i = 0; i < 3; ++i)
        {
            skyTop[i] = mixf(horizon[i], top[i], k);
        }

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);

        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();

        glOrtho(
            0.0, 1.0,
            0.0, 1.0,
            -1.0, 1.0
        );

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();

        glBegin(GL_QUADS);

        glColor3fv(horizon);

        glVertex2f(0.0f, 0.0f);
        glVertex2f(1.0f, 0.0f);
        glVertex2f(1.0f, hy);
        glVertex2f(0.0f, hy);

        glColor3fv(horizon);

        glVertex2f(0.0f, hy);
        glVertex2f(1.0f, hy);

        glColor3fv(skyTop);

        glVertex2f(1.0f, 1.0f);
        glVertex2f(0.0f, 1.0f);

        glEnd();

        glPopMatrix();

        glMatrixMode(GL_PROJECTION);
        glPopMatrix();

        glMatrixMode(GL_MODELVIEW);

        glEnable(GL_LIGHTING);
        glEnable(GL_DEPTH_TEST);
    }

    // ---------------------------------------------------------
    // DISPLAY
    // ---------------------------------------------------------

    void display()
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        drawSky();

        float yaw = deg2rad(g_cam.yaw);
        float pit = deg2rad(g_cam.pitch);

        float dx = cosf(yaw) * cosf(pit);
        float dy = sinf(pit);
        float dz = sinf(yaw) * cosf(pit);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        gluLookAt(
            g_cam.x,
            g_cam.y,
            g_cam.z,

            g_cam.x + dx,
            g_cam.y + dy,
            g_cam.z + dz,

            0.0,
            1.0,
            0.0
        );

        // Apply lighting after setting the camera.
        // This ensures the light direction is correct.

        applyLightingMode(g_lightingMode);

        // Existing scene modules.

        drawBeach();
        drawRoad();
        drawSea(g_time);
        drawMountains();

        // Day 3 - Ramisa's Scenery.

        drawTrees();
        drawLampPosts();
        drawRoadsideBuildings();

        glutSwapBuffers();
    }

    // ---------------------------------------------------------
    // WINDOW RESIZE
    // ---------------------------------------------------------

    void reshape(int w, int h)
    {
        if (h == 0)
            h = 1;

        glViewport(0, 0, w, h);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        gluPerspective(
            FOV_Y,
            (double)w / (double)h,
            Z_NEAR,
            Z_FAR
        );

        glMatrixMode(GL_MODELVIEW);
    }

    // ---------------------------------------------------------
    // ANIMATION TIMER
    // ---------------------------------------------------------

    void tick(int)
    {
        int now = glutGet(GLUT_ELAPSED_TIME);

        float dt = (now - g_lastMs) / 1000.0f;
        // Avoid a huge camera jump after a delayed frame.
        dt = clampf(dt, 0.0f, 0.05f);

        g_lastMs = now;
        updateCamera(dt);
        g_time += dt;

        ++g_frames;

        if (now - g_fpsClockMs >= 1000)
        {
            char title[160];

            // Day 4 diagnostics: see whether drag events arrive.
            std::snprintf(
                title,
                sizeof(title),
                "%s | %d FPS | Yaw %.1f Pitch %.1f | Drag %d",
                WINDOW_TITLE,
                g_frames,
                g_cam.yaw,
                g_cam.pitch,
                g_mouseDragEvents
            );

            glutSetWindowTitle(title);

            g_frames = 0;
            g_fpsClockMs = now;
        }

        glutPostRedisplay();
        glutTimerFunc(16, tick, 0);
    }

    // ---------------------------------------------------------
    // KEYBOARD CONTROLS
    // ---------------------------------------------------------

    void keyboard(unsigned char key, int, int)
    {
        if (key == 27) // Escape
        {
            glutLeaveMainLoop();
            return;
        }

        key = normalizeKey(key);
        switch (key)
        {
        case '1':
            g_lightingMode = LightingMode::Day;
            break;
        case '2':
            g_lightingMode = LightingMode::Sunset;
            break;
        case '3':
            g_lightingMode = LightingMode::Night;
            break;
        case 'r':
            resetCamera();
            break;
        default:
            g_keys[key] = true;
            break;
        }
        glutPostRedisplay();
    }

    void keyboardUp(unsigned char key, int, int)
    {
        g_keys[normalizeKey(key)] = false;
    }

    void handleCameraMouseButton(int button, int state, int x, int y)
    {
        if (button != GLUT_LEFT_BUTTON)
            return;

        g_mouseDragging = (state == GLUT_DOWN);
        g_mouseAnchorReady = (state == GLUT_DOWN);
        g_lastMouseX = x;
        g_lastMouseY = y;
    }

    void handleCameraMouseMotion(int x, int y)
    {
        // GLUT calls this only while a mouse button is held.
        // Do not guard with g_mouseDragging: missing a down event
        // must not permanently disable mouse-look.
        if (!g_mouseAnchorReady)
        {
            g_lastMouseX = x;
            g_lastMouseY = y;
            g_mouseAnchorReady = true;
            return;
        }

        const int deltaX = x - g_lastMouseX;
        const int deltaY = y - g_lastMouseY;

        g_lastMouseX = x;
        g_lastMouseY = y;

        if (deltaX == 0 && deltaY == 0)
            return;

        ++g_mouseDragEvents;
        g_cam.yaw += deltaX * MOUSE_SENSITIVITY;
        g_cam.pitch -= deltaY * MOUSE_SENSITIVITY;
        g_cam.pitch = clampf(g_cam.pitch,
            -CAMERA_MAX_PITCH, CAMERA_MAX_PITCH);

        // Avoid angle overflow after long sessions.
        if (g_cam.yaw > 360.0f || g_cam.yaw < -360.0f)
            g_cam.yaw = fmodf(g_cam.yaw, 360.0f);

        glutPostRedisplay();
    }

    void mouseEntry(int state)
    {
        if (state == GLUT_LEFT)
        {
            g_mouseDragging = false;
            g_mouseAnchorReady = false;
            clearMovementKeys();
        }
    }

    // ---------------------------------------------------------
    // ---------------------------------------------------------
    // OPENGL INITIALIZATION
    // ---------------------------------------------------------

    void initGL()
    {
        glClearColor(
            SKY_HORIZON[0],
            SKY_HORIZON[1],
            SKY_HORIZON[2],
            1.0f
        );

        glEnable(GL_DEPTH_TEST);
        glShadeModel(GL_SMOOTH);
        glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
        glEnable(GL_MULTISAMPLE);

        // Initialize the new lighting module.

        initializeSceneLighting();
    }

} // namespace

// Global GLUT callbacks. These definitions deliberately have external
// linkage, matching the symbols referenced by main() and any declarations.
void cameraMouseButton(int button, int state, int x, int y)
{
    handleCameraMouseButton(button, state, x, y);
}

void cameraMouseMotion(int x, int y)
{
    handleCameraMouseMotion(x, y);
}

// =============================================================
// MAIN FUNCTION
// =============================================================

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    unsigned int mode =
        GLUT_DOUBLE |
        GLUT_RGBA |
        GLUT_DEPTH;

#if USE_MSAA
    mode |= GLUT_MULTISAMPLE;
    glutSetOption(GLUT_MULTISAMPLE, 4);
#endif

    glutInitDisplayMode(mode);

    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(100, 60);

    glutCreateWindow(WINDOW_TITLE);

    initGL();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutMouseFunc(cameraMouseButton);
    glutMotionFunc(cameraMouseMotion);
    glutEntryFunc(mouseEntry);
    glutIgnoreKeyRepeat(1);

    g_lastMs = g_fpsClockMs =
        glutGet(GLUT_ELAPSED_TIME);

    glutTimerFunc(0, tick, 0);

    glutMainLoop();

    return 0;
}