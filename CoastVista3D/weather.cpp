// CoastVista 3D - weather.cpp
// Weather system with camera-facing, procedurally textured cloud billboards.
// Uses compatibility-profile OpenGL / FreeGLUT and requires no external assets.
// Coordinates: +X along the road, +Y up, +Z towards the sea.

#include "weather.h"
#include "config.h"
#include "lighting.h"

#include <GL/freeglut.h>
#include <cmath>

namespace
{
    const int CLOUD_COUNT = 5;
    const int RAIN_COUNT = 150;
    const int CLOUD_TEX_W = 128;
    const int CLOUD_TEX_H = 64;
    const float PI = 3.14159265358979323846f;

    struct Cloud
    {
        float x, y, z;
        float scale;
        float speed;
        float alpha;
    };

    struct RainDrop
    {
        float x, y, z;
        float fallSpeed;
        float drift;
    };

    struct Puff
    {
        float x, y, rx, ry;
    };

    Cloud g_clouds[CLOUD_COUNT];
    RainDrop g_rain[RAIN_COUNT];
    WeatherMode g_weatherMode = WeatherMode::Clear;
    GLuint g_cloudTexture = 0;

    float clamp01(float v)
    {
        if (v < 0.0f) return 0.0f;
        if (v > 1.0f) return 1.0f;
        return v;
    }

    float smoothStep(float edge0, float edge1, float x)
    {
        float t = clamp01((x - edge0) / (edge1 - edge0));
        return t * t * (3.0f - 2.0f * t);
    }

    float wrapRainX(int i)
    {
        return -115.0f + static_cast<float>((i * 37) % 270);
    }

    float wrapRainZ(int i)
    {
        return -48.0f + static_cast<float>((i * 29) % 112);
    }

    // Builds one connected, soft-edged cloud silhouette in an RGBA texture.
    // Several overlapping Gaussian lobes create a cumulus outline; the texture
    // alpha blends the lobes together, avoiding visible separate sphere seams.
    void createCloudTexture()
    {
        if (g_cloudTexture != 0)
            return;

        static const Puff puffs[] =
        {
            { -0.78f, -0.18f, 0.27f, 0.42f },
            { -0.58f,  0.10f, 0.29f, 0.56f },
            { -0.34f,  0.24f, 0.30f, 0.66f },
            { -0.06f,  0.34f, 0.31f, 0.70f },
            {  0.25f,  0.28f, 0.30f, 0.63f },
            {  0.52f,  0.10f, 0.29f, 0.53f },
            {  0.76f, -0.16f, 0.23f, 0.40f },
            { -0.36f, -0.34f, 0.38f, 0.34f },
            {  0.12f, -0.32f, 0.40f, 0.34f },
            {  0.52f, -0.30f, 0.30f, 0.30f }
        };

        unsigned char pixels[CLOUD_TEX_W * CLOUD_TEX_H * 4];
        for (int y = 0; y < CLOUD_TEX_H; ++y)
        {
            const float ny = (2.0f * static_cast<float>(y) /
                              static_cast<float>(CLOUD_TEX_H - 1)) - 1.0f;
            for (int x = 0; x < CLOUD_TEX_W; ++x)
            {
                const float nx = (2.0f * static_cast<float>(x) /
                                  static_cast<float>(CLOUD_TEX_W - 1)) - 1.0f;
                float field = 0.0f;
                for (int p = 0; p < static_cast<int>(sizeof(puffs) / sizeof(puffs[0])); ++p)
                {
                    const float dx = (nx - puffs[p].x) / puffs[p].rx;
                    const float dy = (ny - puffs[p].y) / puffs[p].ry;
                    field += expf(-1.25f * (dx * dx + dy * dy));
                }

                const float edgeNoise = 0.96f +
                    0.035f * sinf(nx * 18.0f + ny * 7.0f) *
                    cosf(ny * 15.0f - nx * 5.0f);
                const float alpha = smoothStep(0.72f, 1.18f, field * edgeNoise);
                const int index = (y * CLOUD_TEX_W + x) * 4;
                pixels[index + 0] = 255;
                pixels[index + 1] = 255;
                pixels[index + 2] = 255;
                pixels[index + 3] = static_cast<unsigned char>(alpha * 255.0f);
            }
        }

        GLint oldBinding = 0;
        GLint oldUnpack = 4;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldBinding);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &oldUnpack);

        glGenTextures(1, &g_cloudTexture);
        glBindTexture(GL_TEXTURE_2D, g_cloudTexture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     CLOUD_TEX_W, CLOUD_TEX_H, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, pixels);

        glPixelStorei(GL_UNPACK_ALIGNMENT, oldUnpack);
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldBinding));
    }

    void cloudVertex(float cx, float cy, float cz,
                     float u, float v, float halfWidth, float halfHeight,
                     const GLfloat right[3], const GLfloat up[3],
                     float bottomR, float bottomG, float bottomB,
                     float topR, float topG, float topB, float alpha)
    {
        const float sx = (u - 0.5f) * 2.0f * halfWidth;
        const float sy = (v - 0.5f) * 2.0f * halfHeight;
        const float px = cx + right[0] * sx + up[0] * sy;
        const float py = cy + right[1] * sx + up[1] * sy;
        const float pz = cz + right[2] * sx + up[2] * sy;
        const float r = bottomR + (topR - bottomR) * v;
        const float g = bottomG + (topG - bottomG) * v;
        const float b = bottomB + (topB - bottomB) * v;

        glColor4f(r, g, b, alpha);
        glTexCoord2f(u, v);
        glVertex3f(px, py, pz);
    }

    void drawCloudQuad(const Cloud& cloud,
                       const GLfloat right[3], const GLfloat up[3],
                       float width, float height,
                       float bottomR, float bottomG, float bottomB,
                       float topR, float topG, float topB,
                       float alpha, float verticalOffset)
    {
        const float cy = cloud.y + verticalOffset;
        glBegin(GL_QUADS);
        cloudVertex(cloud.x, cy, cloud.z, 0.0f, 0.0f, width * 0.5f, height * 0.5f,
                    right, up, bottomR, bottomG, bottomB, topR, topG, topB, alpha);
        cloudVertex(cloud.x, cy, cloud.z, 1.0f, 0.0f, width * 0.5f, height * 0.5f,
                    right, up, bottomR, bottomG, bottomB, topR, topG, topB, alpha);
        cloudVertex(cloud.x, cy, cloud.z, 1.0f, 1.0f, width * 0.5f, height * 0.5f,
                    right, up, bottomR, bottomG, bottomB, topR, topG, topB, alpha);
        cloudVertex(cloud.x, cy, cloud.z, 0.0f, 1.0f, width * 0.5f, height * 0.5f,
                    right, up, bottomR, bottomG, bottomB, topR, topG, topB, alpha);
        glEnd();
    }

    void getCloudPalette(float& bottomR, float& bottomG, float& bottomB,
                         float& topR, float& topG, float& topB)
    {
        if (g_weatherMode == WeatherMode::Rainy)
        {
            bottomR = 0.35f; bottomG = 0.40f; bottomB = 0.49f;
            topR = 0.62f; topG = 0.67f; topB = 0.73f;
        }
        else if (g_weatherMode == WeatherMode::Foggy)
        {
            bottomR = 0.60f; bottomG = 0.64f; bottomB = 0.69f;
            topR = 0.84f; topG = 0.86f; topB = 0.89f;
        }
        else if (getCurrentLightingMode() == LightingMode::Sunset)
        {
            bottomR = 0.56f; bottomG = 0.37f; bottomB = 0.39f;
            topR = 1.00f; topG = 0.72f; topB = 0.57f;
        }
        else
        {
            bottomR = 0.64f; bottomG = 0.69f; bottomB = 0.75f;
            topR = 0.98f; topG = 0.99f; topB = 1.00f;
        }
    }

    void drawCloud(const Cloud& cloud,
                   const GLfloat right[3], const GLfloat up[3])
    {
        float bottomR, bottomG, bottomB;
        float topR, topG, topB;
        getCloudPalette(bottomR, bottomG, bottomB, topR, topG, topB);

        // Each cloud is a single connected soft-edged texture, not separate balls.
        const float width = 23.0f * cloud.scale;
        const float height = 10.0f * cloud.scale;
        drawCloudQuad(cloud, right, up,
                      width * 1.03f, height * 1.02f,
                      bottomR * 0.88f, bottomG * 0.88f, bottomB * 0.88f,
                      topR * 0.88f, topG * 0.88f, topB * 0.88f,
                      cloud.alpha * 0.30f, -0.42f);
        drawCloudQuad(cloud, right, up,
                      width, height,
                      bottomR, bottomG, bottomB,
                      topR, topG, topB,
                      cloud.alpha * 0.94f, 0.0f);
    }
}

void initializeWeather()
{
    g_weatherMode = WeatherMode::Clear;
    createCloudTexture();

    // Soft distant cloud groups spread along the coast.
    g_clouds[0] = { -18.0f, 49.0f, -38.0f, 0.62f, 0.55f, 1.0f };
g_clouds[1] = {  48.0f, 54.0f,  34.0f, 0.68f, 0.48f, 1.0f };
g_clouds[2] = { 118.0f, 51.0f, -72.0f, 0.64f, 0.52f, 1.0f };
g_clouds[3] = { 190.0f, 56.0f,  58.0f, 0.70f, 0.44f, 1.0f };
g_clouds[4] = { 265.0f, 50.0f, -12.0f, 0.63f, 0.50f, 1.0f };

    for (int i = 0; i < RAIN_COUNT; ++i)
    {
        g_rain[i].x = wrapRainX(i);
        g_rain[i].y = 12.0f + static_cast<float>((i * 23) % 78);
        g_rain[i].z = wrapRainZ(i);
        g_rain[i].fallSpeed = 19.0f + static_cast<float>((i * 7) % 12);
        g_rain[i].drift = 2.0f + static_cast<float>(i % 5);
    }
}

void setWeatherMode(WeatherMode mode)
{
    g_weatherMode = mode;
}

WeatherMode getWeatherMode()
{
    return g_weatherMode;
}

void updateWeather(float deltaTime)
{
    if (deltaTime <= 0.0f)
        return;
    if (deltaTime > 0.05f)
        deltaTime = 0.05f;

    for (int i = 0; i < CLOUD_COUNT; ++i)
    {
        g_clouds[i].x += g_clouds[i].speed * deltaTime;
        if (g_clouds[i].x > ROAD_HALF_LENGTH + 180.0f)
            g_clouds[i].x = -ROAD_HALF_LENGTH - 180.0f;
    }

    if (g_weatherMode == WeatherMode::Rainy)
    {
        for (int i = 0; i < RAIN_COUNT; ++i)
        {
            RainDrop& drop = g_rain[i];
            drop.y -= drop.fallSpeed * deltaTime;
            drop.x += drop.drift * deltaTime;
            if (drop.y < 0.5f)
            {
                drop.x = wrapRainX(i);
                drop.y = 75.0f + static_cast<float>((i * 11) % 25);
                drop.z = wrapRainZ(i);
            }
        }
    }
}

void beginWeatherEffects()
{
    if (g_weatherMode != WeatherMode::Foggy)
        return;

    GLfloat fogColor[4] = { 0.48f, 0.57f, 0.68f, 1.0f };
    if (getCurrentLightingMode() == LightingMode::Night)
    {
        fogColor[0] = 0.035f;
        fogColor[1] = 0.045f;
        fogColor[2] = 0.075f;
    }
    else if (getCurrentLightingMode() == LightingMode::Sunset)
    {
        fogColor[0] = 0.82f;
        fogColor[1] = 0.43f;
        fogColor[2] = 0.35f;
    }

    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_DENSITY, 0.0022f);
    glHint(GL_FOG_HINT, GL_NICEST);
}

void drawWeatherClouds()
{
    // No visible clouds at night, even if Cloudy/Rainy/Foggy weather is selected.
    // No clouds during Sunset or Night.
if (g_weatherMode == WeatherMode::Clear ||
    getCurrentLightingMode() == LightingMode::Night ||
    getCurrentLightingMode() == LightingMode::Sunset)
{
    return;
}

    if (g_cloudTexture == 0)
        createCloudTexture();

    // Read the current view matrix so cloud sprites always face the camera.
    GLfloat modelView[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelView);
    const GLfloat right[3] = { modelView[0], modelView[4], modelView[8] };
    const GLfloat up[3]    = { modelView[1], modelView[5], modelView[9] };

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, g_cloudTexture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);

    for (int i = 0; i < CLOUD_COUNT; ++i)
    {
        Cloud cloud = g_clouds[i];
        if (g_weatherMode == WeatherMode::Rainy)
            cloud.alpha = 0.94f;
        else if (g_weatherMode == WeatherMode::Foggy)
            cloud.alpha = 0.64f;
        drawCloud(cloud, right, up);
    }

    glPopAttrib();
}

void drawWeatherRain()
{
    if (g_weatherMode != WeatherMode::Rainy)
        return;

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glLineWidth(1.2f);
    glColor4f(0.72f, 0.82f, 0.96f, 0.62f);

    glBegin(GL_LINES);
    for (int i = 0; i < RAIN_COUNT; ++i)
    {
        const RainDrop& drop = g_rain[i];
        glVertex3f(drop.x, drop.y, drop.z);
        glVertex3f(drop.x - 0.42f, drop.y - 1.65f, drop.z + 0.08f);
    }
    glEnd();

    glPopAttrib();
}

void endWeatherEffects()
{
    glDisable(GL_FOG);
}
