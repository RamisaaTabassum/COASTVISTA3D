#pragma once

// CoastVista 3D - Day 11: Traffic Signal System

enum class TrafficLightState
{
    Green,
    Yellow,
    Red
};

// Initialize traffic signal.
void initializeTrafficSignal();

// Update automatic signal timing.
void updateTrafficSignal(float deltaTime);

// Draw 3D traffic signal poles and lights.
void drawTrafficSignal();

// Get current traffic light state.
TrafficLightState getTrafficLightState();

// Check whether vehicles should stop.
bool isTrafficLightRed();
bool isTrafficLightYellow();