
//Year,Circuit,GroupStintID,Driver,LapNumber,Stint,
//Compound,TyreLife,CurrentDegradation,Bayes_Future_Expected,Bayes_Deg_Slope,
//PitProb,PitWindowOptimal
//13
#pragma once
#include <string>
#include <vector>


using namespace std;

void parseStrategyCSV();

struct strategyData
{
    int year;
    string circuit;
    string group_stint_id;
    string driver;
    float lap_number;
    float stint;
    string compound;
    float tyre_life;
    float current_degradation;
    float bayes_expected;
    float bayes_slope;
    float pit_probability;
    float pit_window;
};

extern vector <strategyData> strategy;
vector<strategyData> getDriverStrategy(const string& circuit, const string& driver);

string getPitCall(float pit_probability);
