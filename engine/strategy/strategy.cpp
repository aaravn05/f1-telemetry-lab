//Year,Circuit,GroupStintID,Driver,LapNumber,Stint,Compound,TyreLife,CurrentDegradation,Bayes_Future_Expected,Bayes_Deg_Slope,PitProb,PitWindowOptimal
//13

#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include "strategy.h"

using namespace std;


vector<strategyData> strategy;

void parseStrategyCSV()

{
ifstream file("data/strategy_predictions.csv");

string line;

// throw away header
getline(file, line);

while (getline(file, line))
{

    if (!file.is_open())
    {
        cerr << "...\n"; return; 
    }

    if (line.empty()) continue;

    stringstream ss(line);
    string value;



    getline(ss, value, ',');
    int year=stoi(value);
     

     getline(ss, value, ',');
     string circuit=value;

    getline(ss, value, ',');
     string group_stint_id=value;
    

    getline(ss, value, ',');
    string driver=value;

    getline(ss, value, ',');
     float lap_number=stof(value);
   

    getline(ss, value, ',');
   float stint=stof(value);


     getline(ss, value, ',');
      string compound=value;


     getline(ss, value, ',');
   float tyre_life=stof(value);

    
    

    

     getline(ss, value, ',');
     float current_degradation=stof(value);

      getline(ss, value, ',');
         float bayes_expected=stof(value);


       getline(ss, value, ',');
        float bayes_slope=stof(value);
        

        getline(ss, value, ',');
        float pit_probability=stof(value);


            getline(ss, value, ',');
    float pit_window=stof(value);

        //Year,Circuit,GroupStintID,Driver,LapNumber,Stint,
//Compound,TyreLife,CurrentDegradation,Bayes_Future_Expected,Bayes_Deg_Slope,
//PitProb,PitWindowOptimal

    strategy.push_back({year, circuit, group_stint_id, driver, lap_number, stint, compound, tyre_life,
    current_degradation, bayes_expected, bayes_slope, pit_probability, pit_window});

}
}

void getPitCall(int pit_probability)
{
if(pit_probability<=0.30)
{
    cout<<"Pit early";
}
else if(pit_probability<=0.50)
{
    cout<<"Balance";
}
else if(pit_probability<=0.70)
{
    cout<<"Box now";
}

}
