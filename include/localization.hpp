#pragma once
#include <cstdint>
#include "sensor.hpp"

// Fixes the robot's x or y using the distance sensors, and ignores readings
// that don't make sense.
//
// Walls use the same numbers as getResetDistance():
//   0 = +y wall, 1 = +x wall, 2 = -y wall, 3 = -x wall
// Walls 0 and 2 fix y. Walls 1 and 3 fix x.

// Distance from the robot's center to a wall.
double getResetDistance(Sensor& s, int wall, double theta);

// Use when STOPPED. Fixes x or y once.
// Takes 5 readings, so it needs about 0.2 s.
// Returns true if it changed the position, false if it ignored the reading.
// maxChange is the biggest fix (inches) it will believe. You can set it per call:
//   resetFromWall(leftSensor, 2, 1.5);
bool resetFromWall(Sensor& s, int wall, double maxChange = 2.5);

// One small fix while driving. Returns false if it ignored the reading.
// startWallCorrection() and driveStraight() call this over and over.
bool correctOnce(Sensor& s, int wall);

// Use when DRIVING. Call it right after a chassis move. It makes small fixes in
// the background until the robot stops moving or maxTime (ms) runs out.
void startWallCorrection(Sensor& s, int wall, std::uint32_t maxTime = 1500);
