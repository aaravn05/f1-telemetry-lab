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


float max_speed;
float min_speed;
float average_speed;

int min_x, max_x, min_y, max_y;






//date,speed,throttle,brake,rpm,gear,drs,x,y





vector<telemetryData> telemetry;



void parseCSV()
{
ifstream file("data/monza_ver_lap11.csv");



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
    // value now contains first column: date
    string date_time=(value);


    getline(ss, value, ',');
    // value now contains second column: speed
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

    telemetry.push_back({date_time, speed, throttle, brake, rpm, gear, drs, 0.0f, x, y});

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

     for(int i =0; i<telemetry.size(); i++) 
    {    
        

     sum = sum + telemetry[i].speed;
    


        if (telemetry[i].speed < min_speed) {
            min_speed= telemetry[i].speed;
        }
        
        if (telemetry[i].speed > max_speed) {
            max_speed = telemetry[i].speed;
        }



        if (telemetry[i].x < min_x) {
            min_x= telemetry[i].x;
        }
        
        if (telemetry[i].x > max_x) {
            max_x = telemetry[i].x;
        }




        if (telemetry[i].y < min_y) {
            min_y= telemetry[i].y;
        }
        
        if (telemetry[i].y > max_y) {
            max_y = telemetry[i].y;
        }
    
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

   








   


