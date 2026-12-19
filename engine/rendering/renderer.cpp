
#include <iostream>
#include <thread>
#include "renderer.h"
#include "../telemetry/telemetry.h"



using namespace std;


int const height=40;
int const width=120;


 string framebuffer[height][width];


//emptyframebuffer and borders
void setupFrame()

{
    for (int y = 0; y < height; y++)
    {

    
    for (int x = 0; x < width; x++)
    {
        framebuffer[y][x] = " " ;
    }
}
    
    for (int x = 0; x < width; x++)
    {
        framebuffer[0][x]='-';
        
    }
    
    
    for (int y = 1; y < height-1; y++)
    {

        framebuffer[y][0]='|';
            framebuffer[y][width-1]='|';
        
    }
    

    for (int x = 0; x < width ; x++)
    {
        framebuffer[height-1][x]='-';
    }
  


       framebuffer[0][0]='+';
     framebuffer[0][width-1]='+';
     framebuffer[height-1][0]='+';
     framebuffer[height-1][width-1]='+';


}

void renderFrame()

{

    for(int y=0; y<height; y++)
    {
        for(int x=0; x<width; x++)
        {
            cout<<framebuffer[y][x];
        }
        cout<<"\n";
    }
 
}

void drawText(string input, int x, int y)
{
    for (int i = 0; i < input.size(); i++) {
        if (x + i >= 0 && x + i < width) {
            framebuffer[y][x + i] = input[i];
        }
}
}

void drawBox(int x, int y, int width, int height)
{
for (int dx = 0; dx < width; dx++)
    {
        framebuffer[y][x+dx]='-';
        
    }
    
    for (int dy = 1; dy < height-1; dy++)
    {

        framebuffer[y+dy][x]='|';
           framebuffer[y+dy][x+width-1]='|';
        
    }


    for (int dx = 0; dx < width ; dx++)
    {
        framebuffer[y+height-1][x+dx]='-';
    }
}

void speedBar(float speed, int x, int y)
{

    string red = "\033[38;5;160m";
    string green  = "\033[32m";
    string yellow = "\033[33m";
    string reset  = "\033[0m";

    string color;
    string pixel;
    
if (speed <= 240)
{
    color = green;
    
}
else if (speed < 320)
{
    color = yellow;
    
}
else
{
    color = red;
}

//▁ ▂ ▃ ▄ ▅ ▆ ▇ █
string speedpixels[] = {"▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};


string bar="";
int filled = (speed/400)*32;

for (int i = 0; i < 32; i++)
{
    pixel = speedpixels[i/4];
   
    if (i < filled)
        framebuffer[y][x + i] = color + pixel + reset;
    else
        framebuffer[y][x + i] = "\033[90m"+pixel+reset;
}
}

void accelerationBar(float acceleration, int x, int y)
{
    string red = "\033[38;5;160m";
    string green  = "\033[32m";
   
    string reset  = "\033[0m";

    string color;

    
if (acceleration > 0)
{
    color = green;
}
else if (acceleration <= 0)
{
    color = red;
}

string bar="";
int filled =(abs(acceleration) / 15.0) * 16;

if (filled > 16)
    filled = 16;


    


for (int i = 0; i < 32; i++)
{
        framebuffer[y][x + i] = color+"░"+reset;
}



if (acceleration > 0)
{
    for (int i = 0; i < filled; i++)
    {       
        
        framebuffer[y][x+16+i] = color + "█" + reset;
    
    }
}
else if (acceleration <0)
{
    for (int i = 0; i <filled; i++)
    {       
        
        framebuffer[y][x+15-i] = color + "█" + reset;
   
    }
    
}

}

void drawSpeedTrace(const vector<telemetryData>& telemetry, int i)  

{


    string color = "\033[36m";
    string reset  = "\033[0m";

    int prevX = 0;
    int prevY = 0;

    for(int j = 0; j<=i; j ++)
    {
        int graphX = 46 + (j * 69) / (telemetry.size() - 1);
        float normalized = telemetry[j].speed / 400.0f;
        int graphY = 11 - int(normalized * 5);

        string traceLine = color+"·"+reset;
        if(j>0)
        drawLine(prevX, prevY, graphX, graphY, traceLine);
        if (j == i)
        {
            
            framebuffer[graphY][graphX] = color + "●" + reset;
        }
    
        prevX=graphX;
        prevY=graphY;
        
    }
}


//Bresenham
void drawLine(int x0, int y0, int x1, int y1, const string& pixel)
{
   
    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    
    while(true)
    {
        framebuffer[y0][x0]=pixel;
        int e2 = 2 * error;
        if (e2 >= dy)
        {
            if (x0 == x1)
            break;

            error = error + dy;
            x0 = x0 + sx;
    }
        if (e2 <= dx)
        {
            if (y0 == y1)
            break;

            error = error + dx;
            y0 = y0 + sy;
        }
    }
        

}


void drawTrackTrace(const vector<telemetryData>& telemetry, int i)
{
     
        
     string color = "\033[90m";
    string reset  = "\033[0m";

    int prevX = 0;
    int prevY = 0;

    
    //track
    for(int j = 0; j<=telemetry.size()-1; j ++)
    {
        float norm_x = float(telemetry[j].x - min_x) / (max_x - min_x);
        float norm_y = float(telemetry[j].y - min_y) / (max_y - min_y);

        int track_x = 114 - int(norm_y * 69);
  
        int track_y = 21 - int(norm_x * 6);

        string traceLine = color+"."+reset;
        if(j>0)
        drawLine(prevX, prevY, track_x, track_y, traceLine);
    
        prevX=track_x;
        prevY=track_y;
    }

    //car



    }
