#pragma once
#include "sensor.hpp"

// Drives in a straight line with a planned speed: speed up, cruise, slow to a stop.
// Units are inches, seconds and degrees.

// How fast we should be going right now, and how quickly that speed is changing.
struct PlannedSpeed {
    double speed; // in/s
    double accel; // in/s^2: + speeding up, 0 steady, - slowing down
};

struct DriveSettings {
    double maxSpeed = 30;     // in/s
    double accel = 80;        // in/s^2
    double decel = 50;        // in/s^2, lower = gentler stop
    Sensor* sensor = nullptr; // optional: fix side-to-side position with this sensor
    int wall = 0;             // the wall that sensor is looking at
};

// The plan. It only needs to know how far we've gone and how far is left.
PlannedSpeed getPlannedSpeed(double traveled, double left, const DriveSettings& settings);

// Drives to (x, y) while facing heading, and waits until it's done.
// Backs up by itself if the target is behind the robot.
// Face close to heading before calling this. timeout is in ms.
// Returns inches left to go (negative = went past), according to odometry.
double driveStraight(double x, double y, double heading, int timeout, DriveSettings settings = {});

// Run once on the robot to measure kS, kV and kA. Needs about 5 ft clear in front.
void measureDrive();
