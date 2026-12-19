#pragma once
#include "main.h"
#include "pros/misc.h"
#include <cmath>

// bool autoClaw() {
//     int distance = clawSensor.get_distance(); // get reading from claw sensor
//     // (measured in mm)
//     if (distance < 45) { // if reading is under 1 inch (25.4 mm)
//         claw.toggle(); // automatically close the claw since a pin is close
//         return true;
//     }
//     return false;
// }
// bool checkingPin() {
//     uint32_t firstTime = pros::millis();
//     while (pros::millis() - )
//     return (claw.get_voltage()<3);
// }