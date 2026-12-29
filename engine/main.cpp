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
   vector<strategyData> driverStrategy = getDriverStrategy("Hungary", "VER"); 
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
    
    
//x,y,w,h
//text x y
 //box and text dimensions
struct dimensions{
    int x,y,w,h = 0;
};

//box is 120 and 50 and 1 char borders so 118 and 48
int center =sizeof("F1 TELEMETRY LAB")-1;
drawText("F1 TELEMETRY LAB", 59-center/2, 1);

center =sizeof("MONZA | VER | LAP 11 | MEDIUM")-1;
drawText("MONZA | VER | LAP 11 | MEDIUM", 59-center/2, 2);


    
    
    
   
   
    
   
    
    
    
dimensions live = {2,4,40,12};
drawBox(live.x, live.y, live.w, live.h);   
drawText(" LIVE TELEMETRY ", live.x+2, live.y);
drawText("SPEED: " + speed_string + " KM/H", live.x+3, live.y+2);
speedBar(telemetry[i].speed, live.x+3, live.y+3);
drawText("ACCEL: " + acceleration_string + " M/S2", live.x+3, live.y+5);
accelerationBar(telemetry[i].acceleration, live.x+3, live.y+6);
drawText("RPM: " + rpm_string, live.x+3, live.y+8);
drawText("Gear: " + gear_string, live.x+3, live.y+9);
drawText("DRS: " + drs_string, live.x+3, live.y+10);



dimensions speed = {44, 4, 74, 12};
drawBox(speed.x, speed.y, speed.w, speed.h);   
drawText(" SPEED TRACE ", speed.x+2, speed.y);
drawText("360", speed.x, speed.y+1);
drawText("240", speed.x, speed.y+3);
drawText("120", speed.x, speed.y+5);
drawText("0",   speed.x, speed.y+7);
drawSpeedTrace(telemetry, i);


dimensions session = {2, 17, 20, 6};
drawBox(session.x, session.y, session.w, session.h);    
drawText(" SESSION ", session.x+2, session.y);
drawText("MAX: " + max_speed_string + " KM/H", session.x+2, session.y+1);
drawText("MIN: " + min_speed_string + " KM/H", session.x+2, session.y+2);
drawText("AVG: " + average_speed_string + " KM/H", session.x+2, session.y+3);


dimensions inputs ={23, 17, 19, 6};
 drawBox(inputs.x, inputs.y, inputs.w, inputs.h);    
drawText(" INPUTS ", inputs.x+2, inputs.y);
drawText("Brake: " + brake_string, inputs.x+2, inputs.y+1);
inputBar(telemetry[i].brake, inputs.x+2, inputs.y+2);
drawText("Throttle: " + throttle_string, inputs.x+2, inputs.y+3);
inputBar(telemetry[i].throttle, inputs.x+2, inputs.y+4);


dimensions ml = {43, 17, 40, 6};
drawBox(ml.x, ml.y, ml.w, ml.h);     // ML STRATEGY
drawText(" ML STRATEGY ", ml.x+2, ml.y);
if (!driverStrategy.empty())
{
    const auto& s = driverStrategy[sIdx];
    char buf[40];
    snprintf(buf, sizeof(buf), "DEG: %+.2fs | PIT PROB: %d%%", s.current_degradation, (int)(s.pit_probability * 100));
    drawText("LAP " + to_string((int)s.lap_number) + " | " + s.compound + " | AGE: " + to_string((int)s.tyre_life), ml.x+1, ml.y+1);
    drawText(buf, ml.x+1, ml.y+2);
    drawText("CALL: " + getPitCall(s.pit_probability), ml.x+1, ml.y+3);
}


dimensions circuit ={2, 24, 74, 25};
drawBox(circuit.x, circuit.y, circuit.w, circuit.h);   // CIRCUIT
drawText(" CIRCUIT ", circuit.x+2, circuit.y);
drawTrackTrace(telemetry, i, circuit.x+2, circuit.y+2);




//drawText(" MONTE CARLO ", 4, 32);
//drawBox(2, 32, 40, 7);     // MONTE CARLO




    renderFrame();
   

    
    cout.flush();
    

   this_thread::sleep_for(std::chrono::milliseconds(80));
    
    }

    return 0;

}