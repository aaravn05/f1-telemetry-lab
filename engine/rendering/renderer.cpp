
#include <iostream>
#include <thread>
#include "renderer.h"
#include "../telemetry/telemetry.h"



using namespace std;


int const height=50;
int const width=120;


 string framebuffer[height][width];


//emptyframebuffer and borders
void setupFrame()
{
    string color = "\033[90m";
    string reset = "\033[0m";

    for (int y = 0; y < height; y++)
    {

    
    for (int x = 0; x < width; x++)
    {
        framebuffer[y][x] = color+" "+reset;
    }
}
    
    for (int x = 0; x < width; x++)
    {
        framebuffer[0][x]=color+"─"+reset;
        
    }
    
    
    for (int y = 1; y < height-1; y++)
    {

        framebuffer[y][0]=color+"│"+reset;
            framebuffer[y][width-1]=color+"│"+reset;
        
    }
    

    for (int x = 0; x < width ; x++)
    {
        framebuffer[height-1][x]=color+"─"+reset;
    }
  


       framebuffer[0][0]=color+"╭";
     framebuffer[0][width-1]=color+"╮";
     framebuffer[height-1][0]=color+"╰";
     framebuffer[height-1][width-1]=color+"╯"+reset;


}

void renderFrame()
{

    string print;

    for(int y=0; y<height; y++)
    {
        for(int x=0; x<width; x++)
        {
            print+= framebuffer[y][x];
           
        }
         print+="\n";
        
    }

    cout<<print<<flush;
 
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

    string color = "\033[90m";
    string reset = "\033[0m";
    
for (int dx = 0; dx < width; dx++)
    {
        
        framebuffer[y][x+dx]=color+"─"+reset;
        
    }
    
    for (int dy = 1; dy < height-1; dy++)
    {

        
        framebuffer[y+dy][x]=color+"│";
           framebuffer[y+dy][x+width-1]=color+"│"+reset;
        
    }


    for (int dx = 0; dx < width ; dx++)
    {
        
        framebuffer[y+height-1][x+dx]=color+"─"+reset;
    }




       framebuffer[y][x]=color+"╭"+reset;
     framebuffer[y][x+width-1]=color+"╮"+reset;
     framebuffer[y+height-1][x]=color+"╰"+reset;
     framebuffer[y+height-1][x+width-1]=color+"╯"+reset;

     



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
string speed_pixels[] = {"▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};


string bar="";
int filled = (speed/400)*32;

for (int i = 0; i < 32; i++)
{
    pixel = speed_pixels[i/4];
   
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

//brake and throttle
void inputBar(float input, int x, int y)
{

   
    string reset  = "\033[0m";
    string color = "\033[38;5;123m";
    int filled = (input/10);

for (int i = 0; i < 10; i++)
{
     if (i < filled)
     {
        framebuffer[y][x + i] = color + "█" + reset; 
     }
    else
    {
        color = "\033[90m";
        framebuffer[y][x + i] = color + "░" + reset; 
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
        int graph_x = 47 + (j * 69) / (telemetry.size() - 1);
        float normalized = telemetry[j].speed / 400.0f;
        int graph_y = 11 - int(normalized * 5);

        string traceLine = color+"·"+reset;
        if(j>0)
        drawLine(prevX, prevY, graph_x, graph_y, traceLine);
        if (j == i)
        {
            
            framebuffer[graph_y][graph_x] = color + "●" + reset;
        }
    
        prevX=graph_x;
        prevY=graph_y;
        
    }
}


    
 
string toUTF8(int cp)
{
    string s;
    s += char(0xE0 | (cp >> 12));
    s += char(0x80 | ((cp >> 6) & 0x3F));
    s += char(0x80 | (cp & 0x3F));
    return s;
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

int grid[23][70] = {};

//braile gfx
void drawLine(int x0, int y0, int x1, int y1, int grid[23][70])
{

int braille_map[4][2]={{0x01, 0x08},
             {0x02, 0x10},
             {0x04, 0x20},
             {0x40, 0x80}};

int braille_char_offset = 0x2800;

    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    
    while(true)
    {
          if (x0 >= 0 && x0 < 140 && y0 >= 0 && y0 < 92)
            grid[y0 / 4][x0 / 2] |= braille_map[y0 % 4][x0 % 2];
    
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

void drawTrackTrace(const vector<telemetryData>& telemetry, int i, int x , int y)
{
     
int grid[23][70] = {};
string cellColor[23][70] = {};


     string color = "\033[90m";
    string reset  = "\033[0m";

    int prev_x = 0;
    int prev_y = 0;
    int first_x = 0;
    int first_y=0;

    float norm_x = float(telemetry[i].x - min_x) / (max_x - min_x);
        float norm_y = float(telemetry[i].y - min_y) / (max_y - min_y);

    int px = 139 - int(norm_y * 139);
    int py = 71 - int(norm_x * 71);

    //track
    for(int j = 0; j<=telemetry.size()-1; j ++)
    {
        
        float norm_x = float(telemetry[j].x - min_x) / (max_x - min_x);
        float norm_y = float(telemetry[j].y - min_y) / (max_y - min_y);

        int jx = 139 - int(norm_y * 139);
        int jy = 71 - int(norm_x * 71);

       if (j == 0) { first_x = jx; first_y = jy; }
        else        { drawLine(prev_x, prev_y, jx, jy, grid);}

    

        prev_x=jx;
        prev_y=jy;
    }
    drawLine(prev_x, prev_y, first_x, first_y, grid); 
     


    for (int cy = 0; cy < 23; cy++)
    {
        for (int cx = 0; cx < 70; cx++)
        {
            if (grid[cy][cx] != 0)
                framebuffer[y + cy][x + cx] = color + toUTF8(0x2800 + grid[cy][cx]) + reset;
        }
    }

    //car

   

    int car_px = 139 - int(norm_y * 139);
    int car_py = 71 - int(norm_x * 71);

    framebuffer[y + car_py / 4][x + car_px / 2] = "\033[0;91m▪" + reset;

        
    } 


