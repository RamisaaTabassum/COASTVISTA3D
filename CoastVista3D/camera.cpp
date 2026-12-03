
#include "camera.h"

#include <GL/glut.h>
#include <GL/glu.h>
#include <cmath>

// Camera settings
namespace
{
    const float PI = 3.14159265f;
    const float MOVE_SPEED = 2.0f;
    const float MOUSE_SENSITIVITY = 0.25f;

    // Default camera position
    float camX = -60.0f;
    float camY = 6.0f;
    float camZ = 0.0f;

    float camYaw = 0.0f;
    float camPitch = -5.0f;

    int lastMouseX = 0;
    int lastMouseY = 0;

    bool mouseDragging = false;
}

// Reset camera position
void cameraReset()
{
    camX = -60.0f;
    camY = 6.0f;
    camZ = 0.0f;

    camYaw = 0.0f;
    camPitch = -5.0f;
}

// Apply first-person camera
void cameraApply()
{
    float yawRad = camYaw * PI / 180.0f;
    float pitchRad = camPitch * PI / 180.0f;

    float fx = cosf(pitchRad) * cosf(yawRad);
    float fy = sinf(pitchRad);
    float fz = cosf(pitchRad) * sinf(yawRad);

    gluLookAt(
        camX, camY, camZ,
        camX + fx,
        camY + fy,
        camZ + fz,
        0.0f, 1.0f, 0.0f
    );
}

// Keyboard camera movement
bool cameraHandleKey(unsigned char key)
{
    float yawRad = camYaw * PI / 180.0f;

    float fx = cosf(yawRad);
    float fz = sinf(yawRad);

    float rightX = -fz;
    float rightZ = fx;

    switch (key)
    {
    case 'w':
    case 'W':
        camX += fx * MOVE_SPEED;
        camZ += fz * MOVE_SPEED;
        return true;

    case 's':
    case 'S':
        camX -= fx * MOVE_SPEED;
        camZ -= fz * MOVE_SPEED;
        return true;

    case 'a':
    case 'A':
        camX -= rightX * MOVE_SPEED;
        camZ -= rightZ * MOVE_SPEED;
        return true;

    case 'd':
    case 'D':
        camX += rightX * MOVE_SPEED;
        camZ += rightZ * MOVE_SPEED;
        return true;

    case 'q':
    case 'Q':
        camY += MOVE_SPEED;
        return true;

    case 'e':
    case 'E':
        camY -= MOVE_SPEED;
        return true;

    case 'c':
    case 'C':
        cameraReset();
        return true;
    }

    return false;
}

// Mouse button control
void cameraMouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON)
    {
        mouseDragging = (state == GLUT_DOWN);

        lastMouseX = x;
        lastMouseY = y;
    }
}

// Mouse look movement
void cameraMouseMotion(int x, int y)
{
    if (!mouseDragging)
        return;

    float dx = (float)(x - lastMouseX);
    float dy = (float)(y - lastMouseY);

    camYaw += dx * MOUSE_SENSITIVITY;
    camPitch -= dy * MOUSE_SENSITIVITY;

    // Limit vertical camera rotation
    if (camPitch > 80.0f)
        camPitch = 80.0f;

    if (camPitch < -80.0f)
        camPitch = -80.0f;

    lastMouseX = x;
    lastMouseY = y;

    glutPostRedisplay();
}
