// sdl stupidity.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
#include<algorithm> 
#include <iostream> 
#include<SDL.h>  
#include<SDL_mixer.h> 
#include<fstream>  
#include<sstream> 
#include<vector>
#include<stdlib.h> 
#include<cstdint>
#define screenW 400  
#define screenH 400
SDL_Window* window=nullptr;
SDL_Surface* surface1[14]; 
SDL_Surface* image=NULL;   
SDL_Surface* hud;
SDL_Renderer* render = nullptr;  
SDL_Surface* WT[12];
bool programactive=true;  
float px=2, py=2; 
float angle;  
float dirx = -1, diry = 0; 
float PERC30;
float camplanex=0, camplaney=0.8f; 
float SpriteShading = 0;
std::ifstream inputfile; 
std::vector<std::vector<int>> map; 
SDL_Color wallColor;
std::vector<uint32_t>pissBuffer;
SDL_PixelFormat* fmt = SDL_AllocFormat(SDL_PIXELFORMAT_RGBA8888);
struct things
{
    float ox; 
    float oy; 
    SDL_Surface* objtex;
};
std::vector<things>objs;

float zbuffer[screenW];

bool collide(float x,float y,float x1,float x2,float y1,float y2)
{
    return(x>x1&&x<x2&&y>y1&&y<y2);
}

Uint32 pixelsucker(SDL_Surface* tex, int Y, int X)
{
    if (X < 0 || X >= tex->w || Y < 0 || Y >= tex->h) return 0;
    int texstuff = tex->format->BytesPerPixel;
    Uint8* otherthing = (Uint8*)tex->pixels + Y * tex->pitch + X * texstuff;
  
    switch (texstuff)
    {
    case 1:
        return *otherthing;
        break;
    case 2:
        return *(Uint16*)otherthing;
        break;
    case 4:
        return*(Uint32*)otherthing;
        break;
    default:
        return 0;
    }
}

SDL_Color ColorSexualNigga(float x, float y, SDL_Surface* tex)
{
    Uint32 pixel = pixelsucker(tex, y, x);
    SDL_Color color;
    SDL_GetRGBA(pixel, tex->format, &color.r, &color.g, &color.b, &color.a);
    return color;
}

void ObjectDrawer()
{ 
    for (auto& O : objs)
    {
        float sprix = O.ox - px;
        float spriy = O.oy - py;

        // Transform sprite with the inverse camera matrix
        float invDet = 1.0f / (camplanex * diry - dirx * camplaney);
        float transX = invDet * (diry * sprix - dirx * spriy);
        float transY = invDet * (-camplaney * sprix + camplanex * spriy);

        //	if (transY <= 0) continue; // sprite behind player

        int spriteScreenX = int((screenW / 2.0f) * (1 + transX / transY));

        int spriteHeight = abs(int(screenH / transY))/1.5;
        int drawStartY = -spriteHeight / 2 + screenH / 2;
        if (drawStartY < 0) drawStartY = 0;
        int drawEndY = spriteHeight / 2 + screenH / 2;
        if (drawEndY >= screenH) drawEndY = screenH - 1;

        int spriteWidth = abs(int(screenH / transY));
        int drawStartX = -spriteWidth / 2 + spriteScreenX;
        if (drawStartX < 0) drawStartX = 0;
        int drawEndX = spriteWidth / 2 + spriteScreenX;
        if (drawEndX >= screenW) drawEndX = screenW - 1;

        for (int stripe = drawStartX; stripe < drawEndX; stripe++)
        {
            int texX = int((stripe - (-spriteWidth / 2 + spriteScreenX)) * O.objtex->w / spriteWidth);

            if (transY > 0 && stripe > 0 && stripe < screenW && transY <= zbuffer[stripe])
            {
                for (int y = drawStartY; y < drawEndY; y++)
                {
                    int d = (y) * 256 - screenH * 128 + spriteHeight * 128;
                    int texY = ((d * O.objtex->h) / spriteHeight) / 256;

                    SDL_Color spriteC = ColorSexualNigga(texX, texY,O.objtex); 
                    spriteC.r *= SpriteShading;
                    spriteC.g *= SpriteShading;
                    spriteC.b *= SpriteShading;
                    if (spriteC.a > 128 && !(spriteC.r == 0 && spriteC.g == 0 && spriteC.b == 0))
                    {
                        SDL_SetRenderDrawColor(render, spriteC.r, spriteC.g, spriteC.b, spriteC.a);
                        SDL_RenderDrawPoint(render, stripe, y);
                    }
                }
            }
        }
    }
}

struct pickups
{
    float pux, puy;
    things obj; 
    SDL_Surface* weapontex;
    void PU()
    {
        obj.objtex = weapontex; 
    } 
    void control()
    {
        static int ThWeap = 0;
        if (collide(px, py, pux - 1, pux + 1, puy - 1, puy + 1))
        {
            switch (ThWeap)
            {
             case 1: 

               break;
            }
        }
        SDL_Texture* wtexs = SDL_CreateTextureFromSurface(render, WT[ThWeap]);
        SDL_RenderCopy(render, wtexs, 0, 0);
    } 
};

void maploader(const std::string& file)
{
    std::ifstream inputfile(file);
    if (!inputfile.is_open())
    {
        std::cerr << "Can't open map file: " << file << "\n";
        return;
    }

    map.clear();
    std::string line;
    while (std::getline(inputfile, line))
    {
        std::istringstream iss(line);
        std::vector<int> row;
        int value;
        while (iss >> value)
        {
            row.push_back(value);
        }
        if (!row.empty())
            map.push_back(row);
    }

    inputfile.close();
} 

void Floor(SDL_Texture* bufftex,void* pixeldata,int pitch)
{
   
    for (int y = screenH/2+1; y < screenH ; y++)
    {
        float raydx0 = dirx - camplanex;
        float raydy0 = diry - camplaney;
        float raydx1 = dirx + camplanex;
        float raydy1 = diry + camplaney;
        float p = y - screenH/2;
        if (p == 0)continue;
        float pz = 0.5 * screenH;  
        float rowDist = pz / p;
        float floorstepx = rowDist * (raydx1 - raydx0) / screenW;
        float floorstepy = rowDist * (raydy1 - raydy0) / screenW; 
        //The actual coordinates of the step vector(the direction of the floor pixels) 
        float fx = px + rowDist * raydx0; 
        float fy = py + rowDist * raydy0;   
        for (int x = 0; x < screenW; ++x)
        {
            int cellx = (int)(fx);
            int celly = (int)(fy);
            int floorTex = map[1][0];
            SDL_Surface* Ftex = surface1[floorTex];
            int tx = (int)(Ftex->w*(fx - cellx));
            int ty = (int)(Ftex->h*(fy - celly)); 
            fx += floorstepx;
            fy += floorstepy; 
            float Autism =-sin(float(-screenH) / (screenH));      
            SDL_Color C = ColorSexualNigga(tx,ty,Ftex);
            float R = C.r * Autism; float G = C.g * Autism; float B = C.b * Autism;
            pissBuffer[y * screenW + x] = SDL_MapRGBA(fmt, R, G, B, C.a);
          
        }
    }
}

void Draw3D(SDL_Texture* bufferTex)
{ 
    if (map.empty()) return;
   
    for (int x = 0; x < screenW; x++)
    { 
        
        float camx = 2.0f*x /screenW-1.0f ; 
       float rdx = dirx+camplanex * camx; 
       float rdy = diry + camplaney * camx; 
       float ddx = abs(1 / rdx);  
       float ddy = abs(1 / rdy);   
       int mx=int(px), my=int(py);
       int sidex=0, sidey=0; int stepx, stepy; float sideDX, sideDY;
       int side=0, hit=0; 
       if (rdx < 0)
       {
           stepx = -1; 
           sideDX = (px - mx) * ddx; 
       } 
       else
       {
           stepx = 1; 
           sideDX = (mx+1 - px) * ddx;
       } 
       if (rdy < 0)
       {
           stepy = -1;
           sideDY = (py - my) * ddy;
       }
       else
       {
           stepy = 1;
           sideDY = (my + 1 - py) * ddy;
       } 
       while (hit == 0)
       {
           if (sideDX < sideDY)
           {
               sideDX += ddx; 
               mx += stepx; 
               side = 0;
           } 
           else
           {
               sideDY += ddy; 
               my += stepy; 
               side = 1;
           }  
           if (my >= 0 && my < map.size() && mx >= 0 && mx < map[my].size())
           {
               if (map[my][mx] > 0)
                   hit = 1;
           }
           else
           {
               hit = 1; 
           }
       }   
       float perpwalldist;
       if (side == 0)
       {
           perpwalldist = (sideDX-ddx);
       } 
       else
       {
           perpwalldist = (sideDY - ddy);
       }   
       image = surface1[map[my][mx]];
       int texw=image->w; 
       int texh = image->h;
       float wallx; 
       if (side == 0)
       {
           wallx = (py + perpwalldist * rdy);
       } 
       else
       {
           wallx = (px + perpwalldist * rdx); 
       }  
       zbuffer[x] = perpwalldist;
 
       wallx -= floor(wallx); 
       int texX = int(wallx * (float)texw);  
       if (side == 0 && rdx > 0)texX = texw - texX - 1; 
       if (side == 1 && rdy < 0)texX = texw - texX - 1; 
       int Lheight = (int)screenH / perpwalldist; 
       int start = -Lheight / 2 + screenH / 2;  
       if (start < 0)start = 0;
       int end = Lheight / 2 + screenH / 2; 
       if (end > screenH) end = screenH - 1;   
       float step = 1.0 * texh / Lheight;
       float texpos = (start - screenH / 2 + Lheight / 2) * step;
       float shading =1/(perpwalldist*perpwalldist)*2;
       if (shading > 1)
       {
           shading = 1;
       }  
       SpriteShading = shading;
       for (int y=start;y<end;y++) 
       {   
           int texY = (int)texpos % texh; 
           if (texY < 0)texY += texh;
           texpos += step;  
           SDL_Color c = ColorSexualNigga((float)texX,(float) texY, image); 
           c.r *= shading; 
           c.g *= shading; 
           c.b *= shading;
           wallColor = c;
          
           pissBuffer[y * screenW + x] = SDL_MapRGBA(fmt,c.r,c.g,c.b,255);
           
       }   
    }    
}
void rotate(float angle)
{
    float oldDx=dirx; 
    dirx = dirx*cos(angle) - diry*sin(angle);
    diry = oldDx * sin(angle) + diry * cos(angle); 
    float oldPx=camplanex;
    camplanex = camplanex * cos(angle) - camplaney * sin(angle);
    camplaney = oldPx * sin(angle) + camplaney * cos(angle);
} 

int makewindow()
{ 
    pissBuffer.resize(screenW * screenH);
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        return 1;   
    }    
  
    window = SDL_CreateWindow("rizzmax", 0, 40, screenW,screenH, SDL_WINDOW_SHOWN);    
    render = SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);      

    SDL_Texture* bufferTex = SDL_CreateTexture(render, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, screenW, screenH);
   

    hud = SDL_LoadBMP("C:/Users/joemama23x/comtex/hud.bmp"); 
    SDL_Texture* hudtex = SDL_CreateTextureFromSurface(render, hud);
    surface1[1] = SDL_LoadBMP("C:/Users/joemama23x/comtex/whitebricks.bmp");
    surface1[2] = SDL_LoadBMP("C:/Users/joemama23x/comtex/martianart.bmp");
    surface1[3] = SDL_LoadBMP("C:/Users/joemama23x/comtex/gb2.bmp");  
    surface1[4] = SDL_LoadBMP("C:/Users/joemama23x/comtex/brickwall.bmp"); 
    surface1[5] = SDL_LoadBMP("C:/Users/joemama23x/comtex/guy.bmp"); 
    surface1[6] = SDL_LoadBMP("C:/Users/joemama23x/comtex/rizzz.bmp"); 
    surface1[7] = SDL_LoadBMP("C:/Users/joemama23x/comtex/SanicSpeed.bmp"); 
    surface1[8] = SDL_LoadBMP("C:/Users/joemama23x/comtex/painting.bmp"); 
    surface1[9] = SDL_LoadBMP("C:/Users/joemama23x/comtex/martianart.bmp"); 
    surface1[10] = SDL_LoadBMP("C:/Users/joemama23x/comtex/walkertri.bmp"); 
    surface1[11] = SDL_LoadBMP("C:/Users/joemama23x/comtex/brickwall.bmp"); 
    surface1[12] = SDL_LoadBMP("C:/Users/joemama23x/comtex/digital.png");
    surface1[13] = SDL_LoadBMP("C:/Users/joemama23x/comtex/coloredrects.png");

    objs.push_back({ 9,3,surface1[10]});
    objs.push_back({ 4,3,surface1[10] });
    while (programactive == true)
    {  
        std::cout <<"X:"<< px << "\n"; 
        std::cout << "Y:" << py << "\n";
      
        void* texPixels; 
        int pitch;
        Floor(bufferTex, &texPixels, 0);
        SDL_RenderClear(render);
        SDL_LockTexture(bufferTex, nullptr, &texPixels, &pitch);
        std::memcpy(texPixels, pissBuffer.data(), pissBuffer.size() * sizeof(uint32_t));
       
        SDL_UnlockTexture(bufferTex);

      

        Draw3D(bufferTex);
        SDL_LockTexture(bufferTex, nullptr, &texPixels, &pitch);
        std::memcpy(texPixels, pissBuffer.data(), pissBuffer.size() * sizeof(uint32_t));

        SDL_UnlockTexture(bufferTex);

        SDL_RenderCopy(render, bufferTex, nullptr, nullptr);
        std::fill(pissBuffer.begin(), pissBuffer.end(), 0);
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {  
           
            if (event.type == SDL_QUIT)
            {
                programactive = false;
            }  
            if (event.type == SDL_KEYDOWN)
            {
                switch (event.key.keysym.sym)
                {
                case SDLK_UP:
                {
                    float moveSpeed = 0.1f;
                    int nex = int(px + dirx * moveSpeed);
                    int ney = int(py + diry * moveSpeed);

                    if (nex >= 0 && nex < map[0].size() && int(py) >= 0 && int(py) < map.size())
                    {
                        if (map[int(py)][nex] == 0)
                            px += dirx * moveSpeed;
                    }

                    if (ney >= 0 && ney < map.size() && int(px) >= 0 && int(px) < map[0].size())
                    {
                        if (map[ney][int(px)] == 0)
                            py += diry * moveSpeed;
                    }

                }
                break;
                case SDLK_DOWN:
                {
                    float moveSpeed = 0.1f;
                    int nex = int(px - dirx * moveSpeed);
                    int ney = int(py - diry * moveSpeed);

                    if (nex >= 0 && nex < map[0].size() && int(py) >= 0 && int(py) < map.size())
                    {
                        if (map[int(py)][nex] == 0)
                            px -= dirx * moveSpeed;
                    }

                    if (ney >= 0 && ney < map.size() && int(px) >= 0 && int(px) < map[0].size())
                    {
                        if (map[ney][int(px)] == 0)
                            py -= diry * moveSpeed;
                    }

                }
                break;
                case SDLK_RIGHT:
                    rotate(-0.1);
                    break;
                case SDLK_LEFT:
                    rotate(0.1);
                    break;
                }
            }
        } 

       
      
        SDL_UnlockTexture(bufferTex);
      
        SDL_RenderCopy(render, bufferTex, nullptr, nullptr);
      
        ObjectDrawer(); 
        SDL_RenderCopy(render, hudtex, 0, 0);
        SDL_RenderPresent(render);
    }
    SDL_FreeSurface(image); 
    SDL_FreeSurface(hud);
    SDL_FreeFormat(fmt);
    for(int texCount=0;texCount<11;texCount++) 
    SDL_FreeSurface(surface1[texCount]);
    SDL_DestroyRenderer(render); 
    SDL_DestroyWindow(window);  
    SDL_Quit();
}

int main(int argc, char* args[])
{ 
    std::cout << "All the glory to GOD!!!\n"; 
    maploader("sanic.txt");
    makewindow();
    return 0;
}
