#include "motionProfile.hpp"
#include "lemlib/chassis/odom.hpp"
#include "localization.hpp"
#include "main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

// ---------- PLACEHOLDERS: measure these with measureDrive() ----------
// They turn a planned speed into motor power (-127 to 127).
const double kS = 20.5;    // power needed just to beat friction
const double kV = 1.349; // power per in/s (127 power / 64.8 in/s calculated top speed)
const double kA = 0.162; // extra power per in/s^2 while speeding up

// ---------- Tuning ----------
const double SPEED_KP = 3; // extra power for each in/s we're too slow

const double TURN_KP = 3.5;  // same as angular_controller in robotConfigs.cpp
const double TURN_KD = 24.5; // same as angular_controller in robotConfigs.cpp

const double SIDE_GAIN = 5;      // degrees to aim over, per inch off to the side
const double MAX_SIDE_ANGLE = 8; // never aim over more than this

const double MIN_SPEED = 4;      // in/s, so it can start moving and reach the end
const double CLOSE_ENOUGH = 0.2; // inches
const double STUCK_SPEED = 1;    // in/s, slower than this counts as not moving
const int STUCK_TIME = 300;      // ms of not moving before we give up

// ---------- Small helpers ----------

// Real forward speed in in/s, from the tracking wheel. Negative = backing up.
static double getRealSpeed() { return lemlib::getLocalSpeed().y; }

// Waits for any LemLib move to finish. We can't use chassis.waitUntilDone() here,
// because it waits forever if LemLib hasn't made a move yet.
static void waitForLemLib() {
    while (chassis.isInMotion()) pros::delay(10);
}

static void setPower(double left, double right) {
    // if one side is over 127, shrink both so the robot still turns correctly
    double biggest = std::max(std::fabs(left), std::fabs(right));
    if (biggest > 127) {
        left *= 127 / biggest;
        right *= 127 / biggest;
    }
    left_mg.move(left);
    right_mg.move(right);
}

// ---------- The plan ----------

PlannedSpeed getPlannedSpeed(double traveled, double left, const DriveSettings& settings) {
    // v = sqrt(2 * a * d) is the speed after accelerating at a for distance d
    double speedingUp = sqrt(2 * settings.accel * std::max(traveled, 0.0));
    double slowingDown = sqrt(2 * settings.decel * std::max(left, 0.0));

    // the slowest of the three is the one we have to obey
    PlannedSpeed plan = {settings.maxSpeed, 0};
    if (speedingUp < plan.speed) plan = {speedingUp, settings.accel};
    if (slowingDown < plan.speed) plan = {slowingDown, -settings.decel};

    plan.speed = std::max(plan.speed, MIN_SPEED);
    return plan;
}

// ---------- Following the plan ----------

// Motor power to go the planned speed. The first line is our best guess,
// and the second line fixes whatever the guess got wrong.
static double getDrivePower(PlannedSpeed plan, double realSpeed) {
    double guess = kS + kV * plan.speed + kA * plan.accel;
    double fix = SPEED_KP * (plan.speed - realSpeed);
    return guess + fix;
}

// Which way to face: heading, plus a little toward the line if we're off to the side.
// It fades out over the last 6 inches so the robot finishes straight.
static double getAim(double heading, double side, double left, double direction) {
    double aimOver = std::clamp(SIDE_GAIN * side, -MAX_SIDE_ANGLE, MAX_SIDE_ANGLE);
    double fade = std::clamp(left / 6, 0.0, 1.0);
    return heading + aimOver * fade * direction;
}

// One line of the log. Saved while driving and printed after, so printing can't slow the loop.
struct LogLine {
    int time;
    double planned, real, left;
};

static void printLog(const std::vector<LogLine>& log) {
    printf("time_ms, planned_speed, real_speed, inches_left\n");
    for (const LogLine& line : log) {
        printf("%d, %.1f, %.1f, %.2f\n", line.time, line.planned, line.real, line.left);
    }
}

double driveStraight(double x, double y, double heading, int timeout, DriveSettings settings) {
    waitForLemLib(); // never run at the same time as a LemLib move

    double h = heading * M_PI / 180;
    lemlib::Pose pose = chassis.getPose();

    // how far ahead the target is. Negative = behind us, so back up
    double ahead = (x - pose.x) * sin(h) + (y - pose.y) * cos(h);
    double direction = (ahead >= 0) ? 1 : -1;
    double total = std::fabs(ahead);
    double left = total;

    double lastTurnError = std::remainder(heading - pose.theta, 360);
    const char* reason = "timeout";
    std::vector<LogLine> log;
    log.reserve(100);

    int start = pros::millis();
    int lastMoving = start;

    for (int loop = 0; (int)pros::millis() - start < timeout; loop++) {
        // every 40 ms, fix side-to-side position if we were given a sensor
        if (settings.sensor != nullptr && loop % 4 == 0) correctOnce(*settings.sensor, settings.wall);

        // where are we?
        pose = chassis.getPose();
        left = direction * ((x - pose.x) * sin(h) + (y - pose.y) * cos(h));
        double side = (x - pose.x) * cos(h) - (y - pose.y) * sin(h); // + = line is to our right
        double realSpeed = direction * getRealSpeed();

        // should we stop?
        int now = pros::millis();
        if (left < CLOSE_ENOUGH) { reason = "arrived"; break; }
        if (realSpeed > STUCK_SPEED) lastMoving = now;
        if (now - lastMoving > STUCK_TIME) { reason = "stuck"; break; }

        // forward/backward power
        PlannedSpeed plan = getPlannedSpeed(total - left, left, settings);
        double power = direction * getDrivePower(plan, realSpeed);

        // turning power, active all the way to the end
        double turnError = std::remainder(getAim(heading, side, left, direction) - pose.theta, 360);
        double turn = TURN_KP * turnError + TURN_KD * (turnError - lastTurnError);
        lastTurnError = turnError;

        setPower(power + turn, power - turn);

        if (loop % 5 == 0) log.push_back({now - start, plan.speed, realSpeed, left});
        pros::delay(10);
    }

    setPower(0, 0);
    printLog(log);
    printf("driveStraight: %s, %.2f in left, at (%.2f, %.2f, %.1f)\n", reason, left, pose.x, pose.y, pose.theta);
    pros::lcd::print(3, "Drive: %s, %.2f in left", reason, left);
    return left;
}

// ---------- Measuring kS, kV and kA ----------

void measureDrive() {
    waitForLemLib();

    // kS: raise the power slowly until the robot starts to move
    double measuredS = 0;
    while (getRealSpeed() < 1 && measuredS < 40) {
        measuredS += 0.5;
        setPower(measuredS, measuredS);
        pros::delay(50);
    }
    setPower(0, 0);
    pros::delay(500);

    // drive at a steady power and save the speed every 10 ms
    const double testPower = 60;
    std::vector<double> speeds;
    setPower(testPower, testPower);
    for (int i = 0; i < 120; i++) {
        pros::delay(10);
        speeds.push_back(getRealSpeed());
    }
    setPower(0, 0);

    // kV: the speed it settled at (average of the last 20)
    double finalSpeed = 0;
    for (int i = 100; i < 120; i++) finalSpeed += speeds[i] / 20;
    if (finalSpeed < 1) {
        printf("measureDrive: the robot barely moved, try again\n");
        pros::lcd::print(0, "Barely moved. kS = %.1f, speed = %.2f", measuredS, finalSpeed);
        return;
    }
    double measuredV = (testPower - measuredS) / finalSpeed;

    // kA: how long it took to reach 63% of that speed tells us how heavy it acts
    int i = 0;
    while (i < 119 && speeds[i] < 0.63 * finalSpeed) i++;
    double seconds = (i + 1) * 0.01;
    double measuredA = measuredV * seconds;

    printf("measureDrive: kS = %.2f, kV = %.3f, kA = %.3f\n", measuredS, measuredV, measuredA);
    pros::lcd::print(0, "kS = %.2f", measuredS);
    pros::lcd::print(1, "kV = %.3f", measuredV);
    pros::lcd::print(2, "kA = %.3f", measuredA);
}
