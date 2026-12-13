#pragma once

// CoastVista 3D - Day 8 Weather System
// Controls drifting clouds, rain particles and distance fog.

enum class WeatherMode
{
    Clear,
    Cloudy,
    Rainy,
    Foggy
};

void initializeWeather();
void setWeatherMode(WeatherMode mode);
WeatherMode getWeatherMode();
void updateWeather(float deltaTime);
void beginWeatherEffects();
void drawWeatherClouds();
void drawWeatherRain();
void endWeatherEffects();
