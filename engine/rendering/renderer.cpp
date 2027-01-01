
#include <iostream>
#include <thread>
#include <cmath>
#include <algorithm>
#include <cmath>
#include "renderer.h"
#include "../telemetry/telemetry.h"



using namespace std;


int const height=50;
int const width=120;


string framebuffer[height][width];
 string orange = "\x1b[38;5;208m";
    string red = "\033[38;5;160m";
    string white = "\033[38;5;245m";

    string green  = "\033[32m";
    string blue = "\033[38;5;44m";
     string yellow = "\033[33m";
     string reset = "\033[0m";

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

        
        framebuffer[y+dy][x]=color+"│"+reset;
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

void inputBar(float input, int x, int y, const string& color)
{

   
    string reset  = "\033[0m";
    string base_color = "\033[90m";
    int filled = (input/10);

for (int i = 0; i < 10; i++)
{
     if (i < filled)
     {
        framebuffer[y][x + i] = color + "▄" + reset; 
     }
    else
    {
        
        framebuffer[y][x + i] = base_color + "▄" + reset; 
    }
    

}
}

void rpmBar(float rpm, int x, int y)
{
  
    string reset  = "\033[0m";

    string color;
    string pixel;
    


int filled = ((rpm - 7500.0f) / 4500.0f) * 15;

for (int i = 0; i < 15; i++)
{
    if (i<= 5)
{
    color = green;
    
}
else if (i <=10)
{
    color = red;
    
}
else
{
    color = blue;
}

    
    if (i < filled)
    {
        pixel = "▰";
        framebuffer[y][x + i] = color + pixel + reset;
    }
    else
    {
         pixel = "▱";
        framebuffer[y][x + i] = "\033[90m"+pixel+reset;
    }
       
}
}


void tyreState(int x, int y, const vector<telemetryData>& telemetry, int i, int brake)
{
    
    float wear=(i*100.0f)/telemetry.size();
   
    string reset  = "\033[0m";

    string color;
    string pixel="█";
    

    if(brake>85)
    {
        color = red;
    }
    else if(brake>50)
    {
        color = orange;
    }
    else if(brake>50)
    {
        color = white;
    }
    
    if(wear>66.6)
    {
        pixel = "░";
    }
    else if (wear>33.3)
    {
        pixel = "▓";
    }
    

    //left-front
    framebuffer[y+1][x+1] = color + pixel + reset;

    //right-front
    framebuffer[y+1][x+6] = color + pixel + reset;


    //left-bottom
    framebuffer[y+3][x+1] = color + pixel + reset;

    //right-front
    framebuffer[y+3][x+6] = color + pixel + reset;
}


void drawSpeedTrace(const vector<telemetryData>& telemetry, int i, int x, int y,int width, int height)  

{

    int braille_map[4][2]={{0x01, 0x08},
             {0x02, 0x10},
             {0x04, 0x20},
             {0x40, 0x80}};

    string color = "\033[36m";
    string reset  = "\033[0m";

    
    int cols = width - 6;
    int rows = height - 2;
    int span_y = (rows - 1) * 4;
    int prevX = 0, prevY = 0;

    vector<vector<int>> grid(rows, vector<int>(cols, 0));

    if (telemetry.size() < 2) return;

  
    
    for(int j = 0; j<=i; j+=2)
    {
        
        int px = (j * (cols * 2 - 1)) / (telemetry.size() - 1);
        int py = span_y + 2 - int(round((telemetry[j].speed / 360.0f) * span_y));

          

        if (j > 0)
            drawLine(prevX, prevY, px, py, grid);

        prevX = px;
        prevY = py;
        
    }

    int curr_x = (i * (cols * 2 - 1)) / (telemetry.size() - 1);
    int curr_y = span_y + 2 - int(round((telemetry[i].speed / 360.0f) * span_y));
    

    if (i > 0)
        drawLine(prevX, prevY, curr_x, curr_y, grid);
    
    
    

    for (int cy = 0; cy < rows; cy++)
{
    for (int cx = 0; cx < cols; cx++)
    {
        if (grid[cy][cx] != 0)
            framebuffer[y + cy][x + cx] = color + toUTF8(0x2800 + grid[cy][cx]) + reset;
    }
}



    color = "\033[97m";
    framebuffer[y + curr_y / 4][x + curr_x / 2] = color + "•" + reset;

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



//braile gfx line function
void drawLine(int x0, int y0, int x1, int y1, vector<vector<int>>& grid)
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
          if (x0 >= 0 && x0 < grid[0].size() * 2 && y0 >= 0 && y0 < grid.size() * 4)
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

void drawTrackTrace(const vector<telemetryData>& telemetry, int i, int x, int y, int width, int height)
{
    if (telemetry.size() < 2) return;

    static vector<vector<string>> cached_track;
    static int cached_w = -1, cached_h = -1;
    static size_t cached_size = 0;


        
    
    int rows = height - 4;
    int cols = width - 4;
    int px_w = cols * 2 - 1;
    int px_h = rows * 4 - 1;
    int elev_h = px_h / 6;
    int map_h = px_h - elev_h;

    

    string color = "\033[97m";
    string reset = "\033[0m";

    float x_span = max(1, max_x - min_x);
    float y_span = max(1, max_y - min_y);
    float z_span = max(1, max_z - min_z);

    int prev_x = 0, prev_y = 0, first_x = 0, first_y = 0;

    if (cached_w != width || cached_h != height || cached_size != telemetry.size())
{

    vector<vector<int>> grid(rows, vector<int>(cols, 0));
    cached_w = width;
    cached_h = height;
    cached_size = telemetry.size();
    cached_track.assign(rows, vector<string>(cols, ""));
    for (int j = 0; j < (int)telemetry.size(); j++)
    {
        float nx = float(telemetry[j].x - min_x) / x_span;
        float ny = float(telemetry[j].y - min_y) / y_span;
        float nz = float(telemetry[j].z - min_z) / z_span;

        int jx = px_w - int(ny * px_w);
        int jy = px_h - int(nx * map_h) - int(nz * elev_h);

        if (j == 0) 
        { 
            first_x = jx; first_y = jy; 
        }
        else       
         { 
            drawLine(prev_x, prev_y, jx, jy, grid);
            //drawLine(prev_x, prev_y+2, jx, jy+2, grid);
         }

        prev_x = jx;
        prev_y = jy;
    }

    drawLine(prev_x, prev_y, first_x, first_y, grid);
    //drawLine(prev_x, prev_y+2, first_x, first_y+2, grid);
    for (int cy = 0; cy < rows; cy++)
    {
        for (int cx = 0; cx < cols; cx++)
        {
            if (grid[cy][cx] != 0)
                cached_track[cy][cx] = color + toUTF8(0x2800 + grid[cy][cx]) + reset;
        }
    }
}

//saves to cache instead of redrawing
for (int cy = 0; cy < rows; cy++)
{
    for (int cx = 0; cx < cols; cx++)
    {
        if (!cached_track[cy][cx].empty())
            framebuffer[y + cy][x + cx] = cached_track[cy][cx];
    }
}

 
    float cnx = float(telemetry[i].x - min_x) / x_span;
    float cny = float(telemetry[i].y - min_y) / y_span;
    float cnz = float(telemetry[i].z - min_z) / z_span;

    int car_px = max(0, min(px_w, px_w - int(cny * px_w)));
    int car_py = max(0, min(px_h, px_h - int(cnx * map_h) - int(cnz * elev_h)));

    framebuffer[y + car_py / 4][x + car_px / 2] = "\033[0;91m●" + reset;
}



void drawGForce(int x, int y, int width, int height, float acceleration)
{
int center_x = x + width/2;
int center_y = y + height/2;
for(int c = x+1; c<x+width-1; c++)
{
    framebuffer[center_y][c]="─";
}


for(int j = y+1; j<y+height-1; j++)
{
framebuffer[j][center_x]="│";
}
framebuffer[center_y][center_x]="┼";

string color = red;

float long_g = acceleration/9.80665;
int y_offset = (abs(long_g)/2.0f) *(height/2 -1);

if (acceleration > 0)
{
        framebuffer[center_y+y_offset][center_x] = color+"◉"+reset;
    
}
else if (acceleration <0)
{
        framebuffer[center_y-y_offset][center_x] = color+"◉"+reset;
}
}
