#include <iostream>
#include <vector>
#include "../telemetry/telemetry.h"

using namespace std;

void speedBar(float speed, int x, int y);
void accelerationBar(float acceleration, int x, int y);
void inputBar(float input, int x, int y);
void setupFrame();
void drawText(string input, int x, int y);
void renderFrame();
void drawBox(int x, int y, int width, int height);

void drawSpeedTrace(const std::vector<telemetryData>& telemetry, int i);

void drawLine(int x0, int y0, int x1, int y1, const string& pixel);

void drawTrackTrace(const vector<telemetryData>& telemetry, int i, int x, int y);