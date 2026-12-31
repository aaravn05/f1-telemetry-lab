#pragma once

#include <string>
#include <vector>
using namespace std;
void calculateTelemetry();
extern float average_speed;
extern float max_speed;
extern float min_speed;


extern int min_x, max_x, min_y, max_y, min_z, max_z;

struct telemetryData
{
    string date;
    int speed;
    int throttle;
    int brake;
    int rpm;
    int gear; 
    int drs;
    float acceleration;
    int x;
    int y;
    int z;
};

struct sessionData
{
int year;
string circuit;
string driver;
string lap_number;
string compound;
int tyre_age;
float air_temp;
string track_temp;
string humidity;
float pressure;
int rainfall;
string wind_speed;
int wind_direction; 
};


extern std::vector<telemetryData> telemetry;
extern std::vector<sessionData> session;

void parseCSV();
void parseSessionCSV();
double convertDate(const std::string& date);