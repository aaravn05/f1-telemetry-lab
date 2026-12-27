#include "rendering/renderer.h"
#include "telemetry/telemetry.h"
#include "strategy/strategy.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric> 
#include <thread>
#include <chrono>
using namespace std;

int main()
{


    parseCSV();
   parseStrategyCSV();
   vector<strategyData> driverStrategy = getDriverStrategy("Italy", "VER"); 
    calculateTelemetry();

    cout << "\033[2J\033[H";
    for(int i=0; i<telemetry.size()-1; i++)
    {

        
    cout << "\033[H";
    
    string speed_string = std::to_string(telemetry[i].speed);
    string acceleration_string = std::to_string((int)telemetry[i].acceleration);
    string max_speed_string =  std::to_string((int)max_speed);
    string min_speed_string =  std::to_string((int)min_speed);
    string average_speed_string =  std::to_string((int)average_speed);
    string rpm_string= std::to_string(telemetry[i].rpm);
    string gear_string = std::to_string(telemetry[i].gear);
     string drs_string = std::to_string(telemetry[i].drs);
    string throttle_string = std::to_string(telemetry[i].throttle);
     string brake_string = std::to_string(telemetry[i].brake);

     int sIdx = (i * driverStrategy.size()) / telemetry.size();

    setupFrame();
    
    

    drawText("F1 TELEMETRY LAB", 4, 1);
    drawText("MONZA | VER | LAP 11 | MEDIUM", 4, 2);


    
    
// Top row
    drawBox(2, 4, 40, 12);     // LIVE TELEMETRY
    drawBox(44, 4, 74, 9);    // SPEED TRACE

// Middle row
    drawBox(2, 17, 40, 5);    // SESSION STATS
    drawBox(44, 14, 74, 9);   // CIRCUIT

// Bottom
    drawBox(2, 24, 26, 6);   // INPUTS / HISTORY

    drawBox(30, 24, 26, 6);  //ML

    


drawText("LIVE TELEMETRY ", 4, 4);


drawText("SPEED: " + speed_string + " KM/H", 5, 6);
speedBar(telemetry[i].speed, 5, 7);

drawText("ACCEL: " + acceleration_string + " M/S2", 5, 9);
accelerationBar(telemetry[i].acceleration, 5, 10);

drawText("RPM: " +rpm_string+"", 5, 12);
drawText("Gear: " +gear_string+"", 5, 13);
drawText("DRS: " +drs_string+"", 5, 14);


drawText(" SPEED TRACE ", 46, 4);
drawText("360", 43, 5);
drawText("240", 43, 7);
drawText("120", 43, 9);
drawText("0", 44, 11);

drawSpeedTrace(telemetry, i);


drawText(" SESSION STATS ", 4, 17);
drawText("MAX SPEED: "+max_speed_string+"", 5, 18);
drawText("MIN SPEED: "+min_speed_string, 5, 19);
drawText("AVG SPEED: "+average_speed_string, 5, 20);




drawText(" CIRCUIT ", 46, 14);
drawTrackTrace(telemetry, i);


drawText(" INPUTS / HISTORY ", 4, 24);
drawText("Brake: "+brake_string, 5, 25);
inputBar(telemetry[i].brake, 5, 26);
drawText("Throttle: "+throttle_string, 5, 27);
inputBar(telemetry[i].throttle, 5, 28);


drawText(" ML and STRATEGY ",32, 24);
drawText(strategy[i].compound, 32, 25);
drawText(to_string(strategy[i].tyre_life), 32, 26);

string pit_call=getPitCall(strategy[i].pit_probability);
drawText("Pit Call:"+pit_call, 32, 27);






    renderFrame();
   

    
    cout.flush();
    

   this_thread::sleep_for(std::chrono::milliseconds(80));
    
    }

    return 0;

}