
#include "sensor.hpp"
#include "main.h"

#define DIGITAL_SENSOR_PORT_G 'G'
// #define DIGITAL_SENSOR_PORT_B 'B'
// define piston for claw
pros::ADIPneumatics doinker(DIGITAL_SENSOR_PORT_G, false);
//pros::ADIPneumatics claw(DIGITAL_SENSOR_PORT_B, false);

// left motor group
pros::MotorGroup left_mg({-2, -16}, pros::MotorGears::blue);
// right motor group
pros::MotorGroup right_mg({20, 19}, pros::MotorGears::blue);

// additional motors

pros::MotorGroup lift({-7, 11, 12}, pros::v5::MotorGears::green, pros::v5::MotorUnits::degrees);

// motor for toggle
pros::Motor toggle(8, pros::MotorGears::green, pros::v5::MotorUnits::degrees);
pros::Motor claw(10, pros::MotorGears::green, pros::v5::MotorUnits::degrees);

// define color sensor
pros::v5::Optical colorSensor(9);

// define claw sensor
pros::v5::Distance clawSensor(15);
Sensor frontSensor{clawSensor, 4.75,0,0};

pros::v5::Distance rightMountedSensor(18);
Sensor rightSensor{rightMountedSensor, -7.5, 5, 90};

pros::v5::Distance backMountedSensor(5);
Sensor backSensor{backMountedSensor, -7, 0, 180};

// drivetrain settings
lemlib::Drivetrain drivetrain(&left_mg, // left motor group
                              &right_mg, // right motor group
                              11.5, // 13.5 inch track width
                              2.75, // using 2.75" omnis
                              450, // drivetrain rpm is 450
                              2 // horizontal drift is 2 (for now)
);

pros::Controller controller(pros::E_CONTROLLER_MASTER);

// imu
pros::Imu imu(3);

// horizontal tracking wheel encoder
pros::Rotation horizontal_encoder(4);
// // vertical tracking wheel encoder
// pros::adi::Encoder vertical_encoder('C', 'D', true);

pros::Rotation vertical_encoder(6);

// horizontal tracking wheel
lemlib::TrackingWheel horizontal_tracking_wheel(&horizontal_encoder, 2,  -0.3);

// vertical tracking wheel
lemlib::TrackingWheel vertical_tracking_wheel(&vertical_encoder, 2, 0.625);
// // vertical tracking wheel encoder
// pros::adi::Encoder vertical_encoder('C', 'D', true);
// horizontal tracking wheel

// odometry settings
lemlib::OdomSensors sensors(&vertical_tracking_wheel, // vertical tracking wheel 1, set to null
                            nullptr, // vertical tracking wheel 2, set to nullptr as we are using IMEs
                            &horizontal_tracking_wheel, // horizontal tracking wheel 1
                            nullptr, // horizontal tracking wheel 2, set to nullptr as we don't have a second one
                            &imu // inertial sensor
);

// lateral PID controller
lemlib::ControllerSettings lateral_controller(15, // proportional gain (kP)
                                              0, // integral gain (kI)
                                              95, // derivative gain (kD)
                                              0, // anti windup
                                              0, // small error range, in inches
                                              0, // small error range timeout, in milliseconds
                                              0, // large error range, in inches
                                              0, // large error range timeout, in milliseconds
                                              0 // maximum acceleration (slew)
);

// angular PID controller
lemlib::ControllerSettings angular_controller(3.5, // proportional gain (kP)
                                              0, // integral gain (kI)
                                              24.5, // derivative gain (kD)
                                              0, // anti windup
                                              1, // small error range, in degrees
                                              100, // small error range timeout, in milliseconds
                                              3, // large error range, in degrees
                                              500, // large error range timeout, in milliseconds
                                              0 // maximum acceleration (slew)
);

// create the chassis
lemlib::Chassis chassis(drivetrain, // drivetrain settings
                        lateral_controller, // lateral PID settings
                        angular_controller, // angular PID settings
                        sensors // odometry sensors
);

// initialize function. Runs on program startup
// void initialize() {
//     pros::lcd::initialize(); // initialize brain screen
//     chassis.calibrate(); // calibrate sensors
//     // print position to brain screen
//     pros::Task screen_task([&]() {
//         while (true) {
//             // print robot location to the brain screen
//             pros::lcd::print(0, "X: %f", chassis.getPose().x); // x
//             pros::lcd::print(1, "Y: %f", chassis.getPose().y); // y
//             pros::lcd::print(2, "Theta: %f", chassis.getPose().theta); // heading
//             // delay to save resources
//             pros::delay(20);
//         }
//     });
// }