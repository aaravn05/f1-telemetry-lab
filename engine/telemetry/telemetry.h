#pragma once

#include <string>
#include <vector>

void calculateTelemetry();
extern float average_speed;
extern float max_speed;
extern float min_speed;


struct telemetryData
{
    std::string date;
    int speed;
    int throttle;
    int brake;
    int rpm;
    int gear; 
    int drs;

    float acceleration;
};



extern std::vector<telemetryData> telemetry;

void parseCSV();

double convertDate(const std::string& date);