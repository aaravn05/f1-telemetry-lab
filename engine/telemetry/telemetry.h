#pragma once

#include <string>
#include <vector>

void calculateTelemetry();
extern float average_speed;
extern float max_speed;
extern float min_speed;


extern int min_x, max_x, min_y, max_y;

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
    int x;
    int y;
};



extern std::vector<telemetryData> telemetry;

void parseCSV();

double convertDate(const std::string& date);