#include "tests.hpp"
#include "main.h"
#include "motionProfile.hpp"
#include <cmath>

void loadAndScoreAllianceGoal_2(int i); // this one lives in autons.cpp

void testHeading() {
    double start = imu.get_rotation();

    while (true) {
        double turned = std::fabs(imu.get_rotation() - start);
        pros::lcd::print(0, "Turned: %.1f", turned);
        pros::lcd::print(1, "Off after 10 turns: %.1f", turned - 3600);
        if (turned > 3000) pros::lcd::print(2, "Multiplier: %.4f", 3600 / turned);
        pros::delay(100);
    }
}

void testDrive() {
    measureDrive();
}

void testLoader() {
    chassis.setPose(28, -47, 270);
    loadAndScoreAllianceGoal_2(0);
    chassis.waitUntilDone();

    lemlib::Pose end = chassis.getPose();
    pros::lcd::print(0, "End: %.2f, %.2f, %.1f", end.x, end.y, end.theta);
}
