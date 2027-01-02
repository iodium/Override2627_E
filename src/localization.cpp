#include "localization.hpp"
#include "main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <vector>

// ---------- Numbers to check on the real field ----------

// Center of the field to each wall, in inches. Matches the loader code in autons.cpp.
const double WALL = 70.5;

// The loaders are centered at about x = 58.8 and x = -58.8. If the sensor points within
// this many inches of one, it might see the loader instead of the wall.
const double LOADER_X = 58.8;
// 6 = about 2.4 (half the loader's width) + 3.1 (how far the beam spreads at that range) + a little extra.
// Don't do a stopped y reset near x = 58.5: a loader reading there is only about 3.7 in short, so it could slip by.
const double LOADER_CLEARANCE = 6;

// The sensor must point within this many degrees of straight at the wall.
const double MAX_ANGLE = 15;

// While driving: ignore readings that disagree with odometry by more than this (inches).
const double DRIVING_MAX_CHANGE = 2.5;

// While driving: how much of each fix to apply. 0.3 = move 30% of the way.
const double DRIVING_BLEND = 0.4;

// ---------- Small helpers (only used in this file) ----------

static double toRad(double degrees) { return degrees * M_PI / 180.0; }

// Is the sensor pointing almost straight at this wall?
static bool facesWall(Sensor& s, int wall, double theta) {
    double angleOff = theta + s.angle - wall * 90;
    return cos(toRad(angleOff)) > cos(toRad(MAX_ANGLE));
}

// Could the sensor be seeing a loader instead of the wall?
static bool mightSeeLoader(Sensor& s, int wall, lemlib::Pose pose) {
    if (wall == 1 || wall == 3) return false; // loaders are only on walls 0 and 2

    // where the sensor is on the field
    double t = toRad(pose.theta);
    double sensorX = pose.x + s.forward * sin(t) + s.right * cos(t);
    double sensorY = pose.y + s.forward * cos(t) - s.right * sin(t);

    // follow the beam to the wall and see what x it lands on
    double beam = toRad(pose.theta + s.angle);
    double wallY = (wall == 0) ? WALL : -WALL;
    double beamLength = (wallY - sensorY) / cos(beam);
    double hitX = sensorX + beamLength * sin(beam);

    return std::fabs(std::fabs(hitX) - LOADER_X) < LOADER_CLEARANCE;
}

// Decides if a distance from getResetDistance() should be trusted.
// Returns how far x or y should move, or nothing if we should ignore it.
static std::optional<double> getCorrection(double distance, Sensor& s, int wall,
                                           lemlib::Pose pose, double maxChange) {
    if (!facesWall(s, wall, pose.theta)) return std::nullopt;
    if (mightSeeLoader(s, wall, pose)) return std::nullopt;

    double current = (wall == 0 || wall == 2) ? pose.y : pose.x;
    double measured = (wall == 0 || wall == 1) ? WALL - distance : -WALL + distance;
    double change = measured - current;

    // Too different to believe. This also catches the sensor's 9999 "saw nothing" value,
    // because that looks like a wall over 380 inches away.
    if (std::fabs(change) > maxChange) return std::nullopt;
    return change;
}

// Moves only x or only y, and leaves everything else alone.
// Gets the newest position right before changing it, so no odometry update is lost.
static void applyCorrection(int wall, double change) {
    lemlib::Pose now = chassis.getPose();
    if (wall == 0 || wall == 2) chassis.setPose(now.x, now.y + change, now.theta);
    else chassis.setPose(now.x + change, now.y, now.theta);
}

// ---------- Functions the autons call ----------

double getResetDistance(Sensor& s, int wall, double theta) {
    double beam = s.sensor.get() / 25.4;   // mm -> inches
    double w = wall * 90;
    double toRad = M_PI / 180.0;
    double beamPart    = beam * cos((theta + s.angle - w) * toRad);
    double forwardPart = s.forward  * cos((theta - w) * toRad);
    double rightPart   = s.right  * cos((theta + 90 - w) * toRad);
    return beamPart + forwardPart + rightPart;
}

bool resetFromWall(Sensor& s, int wall, double maxChange) {
    // take 5 readings and use the middle one, so one or two bad ones can't matter
    std::vector<double> distances;
    for (int i = 0; i < 5; i++) {
        distances.push_back(getResetDistance(s, wall, chassis.getPose().theta));
        pros::delay(35); // give the sensor time to take a new reading
    }
    std::sort(distances.begin(), distances.end());
    double distance = distances[2];

    lemlib::Pose pose = chassis.getPose();
    std::optional<double> change = getCorrection(distance, s, wall, pose, maxChange);

    if (!change.has_value()) {
        printf("reset wall %d: IGNORED, distance %.2f, at (%.2f, %.2f, %.1f)\n",
               wall, distance, pose.x, pose.y, pose.theta);
        return false;
    }

    applyCorrection(wall, *change);
    printf("reset wall %d: moved %.2f, was at (%.2f, %.2f, %.1f)\n",
           wall, *change, pose.x, pose.y, pose.theta);
    return true;
}

bool correctOnce(Sensor& s, int wall) {
    lemlib::Pose pose = chassis.getPose();
    double distance = getResetDistance(s, wall, pose.theta);
    std::optional<double> change = getCorrection(distance, s, wall, pose, DRIVING_MAX_CHANGE);
    if (!change.has_value()) return false;

    applyCorrection(wall, *change * DRIVING_BLEND);
    return true;
}

void startWallCorrection(Sensor& s, int wall, std::uint32_t maxTime) {
    pros::Task task([&s, wall, maxTime] {
        std::uint32_t start = pros::millis();
        int used = 0;
        int ignored = 0;

        while (chassis.isInMotion() && pros::millis() - start < maxTime) {
            if (correctOnce(s, wall)) {
                used++;
            } 
            else {
                ignored++;
            }
            pros::delay(35);
        }

        printf("driving wall %d: used %d readings, ignored %d\n", wall, used, ignored);
    }, TASK_PRIORITY_DEFAULT + 1);
}