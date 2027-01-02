#pragma once
#include "sensor.hpp"
#include "main.h"
#include "lemlib/api.hpp"

extern pros::Controller controller;

extern pros::Motor claw;
extern pros::ADIPneumatics doinker;
extern lemlib::TrackingWheel vertical_tracking_wheel;
extern lemlib::TrackingWheel horizontal_tracking_wheel;
extern pros::Rotation vertical_encoder;
extern pros::Rotation horizontal_encoder;

extern pros::v5::Distance clawSensor;
extern Sensor frontSensor;

extern Sensor rightSensor;
extern Sensor backSensor;
extern Sensor leftSensor;

extern pros::MotorGroup left_mg, right_mg;
extern pros::MotorGroup lift;

extern pros::Motor toggle;
extern pros::v5::Optical colorSensor;
extern pros::Rotation toggleSensor;

extern pros::adi::DigitalOut clamp;
extern pros::Imu imu;
extern lemlib::Chassis chassis;