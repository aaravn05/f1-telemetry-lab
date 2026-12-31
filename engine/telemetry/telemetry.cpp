#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric> 
#include <thread>
#include <chrono>
#include <fstream>
#include <sstream>
#include <string>
#include "telemetry.h"
using namespace std;

//base
string driver="VER";
string track="MONZA";










//date,speed,throttle,brake,rpm,gear,drs,x,y

float average_speed, max_speed, min_speed;
int min_x, max_x, min_y, max_y, min_z, max_z;





vector<telemetryData> telemetry;
vector<sessionData> session;


void parseCSV()
{
ifstream file("data/track_driver_lap.csv");



string line;

// throw away header
getline(file, line);

if (!file.is_open())
    {
        cerr << "...\n"; return; 
    }



while (getline(file, line))
{
   
    if (line.empty()) continue;

    stringstream ss(line);
    string value;

    getline(ss, value, ',');
    string date_time=(value);


    getline(ss, value, ',');
     int speed=stoi(value);

     getline(ss, value, ',');
    int throttle=stoi(value);

    getline(ss, value, ',');
    int brake=stoi(value);

    getline(ss, value, ',');
    int rpm=stoi(value);

    getline(ss, value, ',');
    int gear=stoi(value); 

    getline(ss, value, ',');
    int drs=stoi(value);


     getline(ss, value, ',');
    int x=stoi(value);


     getline(ss, value, ',');
    int y=stoi(value);

    getline(ss, value, ',');
    int z=stoi(value);

    telemetry.push_back({date_time, speed, throttle, brake, rpm, gear, drs, 0.0f, x, y, z});

}
}



void parseSessionCSV()
{
ifstream file("data/session_meta.csv");



string line;


getline(file, line);

if (!file.is_open())
    {
        cerr << "...\n"; return; 
    }



while (getline(file, line))
{
   
    if (line.empty()) continue;

    stringstream ss(line);
    string value;

    /*
    year,circuit,driver,lap_number,compound,tyre_age,air_temp,track_temp,humidity,pressure,rainfall,wind_speed,wind_direction
2025,Belgium,VER,11,MEDIUM,9,17.5,25.9,82.0,965.1,0,1.9,355
    
    */
     getline(ss, value, ',');
     int year = stoi(value);

     getline(ss, value, ',');
    string circuit = value;

     getline(ss, value, ',');
     string driver = value;

     getline(ss, value, ',');
     string lap_number = value;

     getline(ss, value, ',');
     string compound = value;

     getline(ss, value, ',');
     int tyre_age = stoi(value);

     getline(ss, value, ',');
     float air_temp =stof(value);

     getline(ss, value, ',');
     string track_temp = value;

     getline(ss, value, ',');
     string humidity = value;

     getline(ss, value, ',');
     float pressure = stof(value);

     getline(ss, value, ',');
     int rainfall = stoi(value);

     getline(ss, value, ',');
     string wind_speed = value;

     getline(ss, value, ',');
     int wind_direction =stoi(value);


session.push_back(
    {year,circuit,driver,lap_number,compound,tyre_age,air_temp,track_temp,
        humidity,pressure,rainfall,wind_speed,wind_direction});
}


}

double convertDate(const string& date)
{
    int t = date.find("T");
    int plus = date.find("+");
    int hours = stod(date.substr(t+1,2));
    int minutes = stod(date.substr(t+4,2));
    double seconds = stod(date.substr(t+7,plus-(t+7)));

    return (hours*3600 + minutes*60.0 + seconds);

}



void calculateTelemetry()
    {


        
        min_speed = telemetry[0].speed;
        max_speed = telemetry[0].speed;
        float sum = 0;
        float acceleration;

        min_x = telemetry[0].x;
        max_x = telemetry[0].x;

        min_y = telemetry[0].y;
        max_y = telemetry[0].y;

        min_z = telemetry[0].z;
        max_z = telemetry[0].z;

     for(int i =0; i<telemetry.size(); i++) 
    {    
        

     sum = sum + telemetry[i].speed;
    
    min_speed = min(min_speed, (float)telemetry[i].speed);
    max_speed = max(max_speed, (float)telemetry[i].speed);

    min_x = min(min_x, telemetry[i].x);
    max_x = max(max_x, telemetry[i].x);

    min_y = min(min_y, telemetry[i].y);
    max_y = max(max_y, telemetry[i].y);

    min_z = min(min_z, telemetry[i].z);
    max_z = max(max_z, telemetry[i].z);


    
        if(i+1<telemetry.size()){
        double delta_time = convertDate(telemetry[i+1].date)-convertDate(telemetry[i].date);
        acceleration = ((telemetry[i+1].speed-telemetry[i].speed)/(delta_time))/3.6;
        
        if(i==0){
         telemetry[i].acceleration=acceleration;
        }
        else
        {
         telemetry[i].acceleration = 0.7f * telemetry[i - 1].acceleration + 0.3f * acceleration;

        }

        }

    }
     average_speed = sum / telemetry.size();
}

   









   


