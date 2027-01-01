#include "rendering/renderer.h"
#include "telemetry/telemetry.h"
#include "strategy/strategy.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric> 
#include <thread>
#include <chrono>
#include <sstream>
#include <iomanip>
using namespace std;


string fmt(float val, int decimals = 1) {
    ostringstream ss;
    ss << fixed << setprecision(decimals) << val;
    return ss.str();
}

int main()
{


    parseCSV();
   parseStrategyCSV();
   parseSessionCSV();
   vector<strategyData> driverStrategy = getDriverStrategy(session[0].circuit,session[0].driver); 
    calculateTelemetry();


     string max_speed_string =  std::to_string((int)max_speed);
    string min_speed_string =  std::to_string((int)min_speed);
    string average_speed_string =  std::to_string((int)average_speed);
    string year = to_string(session[0].year);
    string air_temp_string = fmt(session[0].air_temp,1);
    string pressure_string = fmt(session[0].pressure,1);
    string rain_fall= (session[0].rainfall == 0 ? "DRY" : "WET");

    string direction[] = {"N","NE","E","SE","S","SW","W","NW"};
   string cardinal=direction[((session[0].wind_direction + 22) / 45) % 8];
    cout << "\033[2J\033[H";
    for(int i=0; i<telemetry.size()-1; i++)
    {

        
    cout << "\033[H";
    
    string speed_string = std::to_string(telemetry[i].speed);
    string acceleration_string = std::to_string((int)telemetry[i].acceleration);
    string rpm_string= std::to_string(telemetry[i].rpm);
    string gear_string = std::to_string(telemetry[i].gear);
    string drs_string = std::to_string(telemetry[i].drs);
    string throttle_string = std::to_string(telemetry[i].throttle);
    string brake_string = std::to_string(telemetry[i].brake);
    string xy_string = "x: "+to_string(telemetry[i].x)+" y: "+to_string(telemetry[i].y)+" z: "+to_string(telemetry[i].z);
    
    
     int sIdx = 0;
     int target_lap = stoi(session[0].lap_number);

     for (int k = 0; k < (int)driverStrategy.size(); k++) {
    if ((int)driverStrategy[k].lap_number == target_lap) { sIdx = k; break; }
}

    setupFrame();
    
    
//x,y,w,h
//text x y
 //box and text dimensions
struct dimensions{
    int x,y,w,h = 0;
};

//box is 120 and 50 and 1 char borders so 118 and 48
int center =sizeof("F1 TELEMETRY LAB")-1;
drawText("F1 TELEMETRY LAB", 59-center/2, 1);


string header = session[0].circuit + " | " + session[0].driver + " | " + session[0].lap_number +" | "+session[0].compound;
center =header.size()-1;
drawText(header, 59-center/2, 2);


    
    
    
   
   
    
   
    
    
    
dimensions live = {2,4,38,15};
drawBox(live.x, live.y, live.w, live.h);   
drawText(" CAR TELEMETRY ", live.x+2, live.y);
drawText("SPEED: " + speed_string + " KM/H", live.x+3, live.y+2);
speedBar(telemetry[i].speed, live.x+3, live.y+3);
drawText("ACCEL: " + acceleration_string + " M/S2", live.x+3, live.y+5);
accelerationBar(telemetry[i].acceleration, live.x+3, live.y+6);
drawText("RPM: " + rpm_string, live.x+3, live.y+8);
rpmBar(telemetry[i].rpm, live.x+3, live.y+9);
if (telemetry[i].rpm > 11400 && telemetry[i].gear < 8 && telemetry[i].throttle>50)
{
drawText("SHIFT", live.x+20, live.y+9);
}






dimensions speed = {42, 4, 58, 9};
drawBox(speed.x, speed.y, speed.w, speed.h);   
drawText(" SPEED TRACE ", speed.x+2, speed.y);
drawText("360", speed.x-1, speed.y+1);
drawText("240", speed.x-1, speed.y+3);
drawText("120", speed.x-1, speed.y+5);
drawText("0",   speed.x, speed.y+7);
drawSpeedTrace(telemetry, i, speed.x+3, speed.y+1, speed.w, speed.h);


dimensions gforce ={100, 4, 18, 9};
drawBox(gforce.x, gforce.y, gforce.w, gforce.h);
drawText("G-FORCE", gforce.x+2, gforce.y);
drawGForce(gforce.x, gforce.y, gforce.w, gforce.h,telemetry[i].acceleration);


dimensions driver ={41, 13, 30, 6};
 drawBox(driver.x, driver.y, driver.w, driver.h);    
drawText(" DRIVER ", driver.x+2, driver.y);
drawText("Brake:    " + brake_string+" % ", driver.x+2, driver.y+1);
inputBar(telemetry[i].brake, driver.x+18, driver.y+1, "\033[38;5;160m");
drawText("Throttle: " + throttle_string+" % ", driver.x+2, driver.y+2);
inputBar(telemetry[i].throttle, driver.x+18, driver.y+2, "\033[38;5;44m");
drawText("Gear: " + gear_string, driver.x+2, driver.y+3);
drawText("DRS: " + drs_string, driver.x+2, driver.y+4);


dimensions weather ={71, 13, 29, 6};
drawBox(weather.x, weather.y, weather.w, weather.h);   
drawText(" WEATHER ", weather.x+2, weather.y);
drawText("AIR: "+air_temp_string+"C"+ " | TRK:"+session[0].track_temp+"C", weather.x+2, weather.y+1);
drawText("HUM: "+session[0].humidity+"%"+" | PRS: "+pressure_string, weather.x+2, weather.y+2);
drawText("WIND: "+session[0].wind_speed+"m/s "+cardinal, weather.x+2, weather.y+3);
drawText("RAIN: "+rain_fall, weather.x+2, weather.y+4);










dimensions stint = {2, 19, 20, 5};
drawBox(stint.x, stint.y, stint.w, stint.h);    
drawText(" stint ", stint.x+2, stint.y);
drawText("MAX: " + max_speed_string + " KM/H", stint.x+2, stint.y+1);
drawText("MIN: " + min_speed_string + " KM/H", stint.x+2, stint.y+2);
drawText("AVG: " + average_speed_string + " KM/H", stint.x+2, stint.y+3);




dimensions ml = {23, 19, 30, 5};
drawBox(ml.x, ml.y, ml.w, ml.h);     // ML STRATEGY
drawText(" ML STRATEGY ", ml.x+2, ml.y);
if (!driverStrategy.empty())
{
    drawText("LAP " + to_string((int)driverStrategy[sIdx].lap_number) + " | " + driverStrategy[sIdx].compound + " | AGE: " + to_string((int)driverStrategy[sIdx].tyre_life), ml.x+2, ml.y+1);
    drawText("DEG: " + fmt(driverStrategy[sIdx].current_degradation, 2) + "s | PIT PROB: " + to_string((int)(driverStrategy[sIdx].pit_probability * 100)) + "%", ml.x+2, ml.y+2);
    drawText("CALL: " + getPitCall(driverStrategy[sIdx].pit_probability), ml.x+2, ml.y+3);
}


dimensions tyre ={54, 19, 20, 5};
drawBox(tyre.x, tyre.y, tyre.w, tyre.h);
drawText("TYRE ", tyre.x+4, tyre.y);
drawText(session[0].compound, tyre.x+11, tyre.y+1);
drawText("AGE: "+to_string(session[0].tyre_age+1), tyre.x+11, tyre.y+2);
tyreState(tyre.x+2, tyre.y, telemetry, i, telemetry[i].brake);




dimensions circuit ={2, 24, 73, 25};
drawBox(circuit.x, circuit.y, circuit.w, circuit.h);   // CIRCUIT
drawText(" CIRCUIT ", circuit.x+2, circuit.y);
drawTrackTrace(telemetry, i, circuit.x+2, circuit.y+2, circuit.w, circuit.h);
drawText(xy_string, circuit.x+1, circuit.y+2);




//drawText(" MONTE CARLO ", 4, 32);
//drawBox(2, 32, 40, 7);     // MONTE CARLO




    renderFrame();
   

    
    cout.flush();
    

   this_thread::sleep_for(std::chrono::milliseconds(80));
    
    }

    return 0;

}