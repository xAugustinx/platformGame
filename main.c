#include "fill.h"
#include <math.h>
#include <stdlib.h>
#include <SDL2/SDL_image.h>
#include <time.h>

#define frameTime 100


float msTime = 1000 / frameTime; 

SDL_Window* win;

#define TRUE 1
#define FALSE 0

byte fillState = TRUE;

#define czySmiec if (fabsf(skokPrzyspieszenie) > 14) {running = FALSE; printf("Przegrałeś %f",fabsf(skokPrzyspieszenie));}

typedef struct { float x, y, z; } Vec3;
float camYaw = 0, camPitch = 0;
typedef struct {int x,y,z;} Vec3I;

byte czySzift = FALSE;


byte ultraDebug = FALSE;
Vec3I punktOdniesienia;

float skokPrzyspieszenie = 0;
float skokPredkosc = 0;

Vec3 cubeE[] = {{-0.5f,-0.5f,-0.5f}, {0.5f,-0.5f,-0.5f}, {0.5f,0.5f,-0.5f}, {-0.5f,0.5f,-0.5f},{-0.5f,-0.5f, 0.5f}, {0.5f,-0.5f, 0.5f}, {0.5f,0.5f, 0.5f}, {-0.5f,0.5f, 0.5f}};
int edges[12][2] = {{0,1}, {1,2}, {2,3}, {3,0}, {4,5}, {5,6}, {6,7}, {7,4}, {0,4}, {1,5}, {2,6}, {3,7}};
int cubeWalls[6][4] = {{0, 1, 2, 3},{4, 5, 6, 7},{0, 4, 7, 3},{1, 5, 6, 2},{3, 2, 6, 7},{0, 1, 5, 4}};

Vec3 liniePodlogi[] = {{-15.5f,-0.5f,-0.5f},{15.5f,-0.5f,-0.5f}};
Vec3 liniePodlogi2[] = {{-0.5f,-0.5f,-15.5f},{0.5f,-0.5f,15.5f}};



typedef struct {Vec3I vec; byte c[3]; byte jumpOrNot; } kostka;

byte running = 1;




byte czyObiektDoOdbicia = TRUE;

kostka * cubes;
int amountOfCubes;

byte stopedRoration = FALSE;



#pragma omp declare target
zwracanyProject project(Vec3 p,Vec3 camPos) {

    Vec3 v = {p.x - camPos.x,p.y - camPos.y,p.z - camPos.z};
    byte state = 1;

    float x1 = v.x * cos(camYaw) - v.z * sin(camYaw);
    float z1 = v.x * sin(camYaw) + v.z * cos(camYaw);
    float y2 = v.y * cos(camPitch) - z1 * sin(camPitch);
    float z2 = v.y * sin(camPitch) + z1 * cos(camPitch);

    if (z2 < 0) {
        state = 2;
    }


    if (z2 < 0.05 && z2 > -0.05) z2 = 0.05f;

    return (zwracanyProject){
            {(int)(WIDTH/2 + ((x1 * 400) / z2)),(int)(HEIGHT/2 + ((y2 * 400) / z2))}, state
    };
}
#pragma omp end declare target

Vec3 camPos = {0, 0, -5};


byte blockOnBlock = FALSE;


void fortniteGames(zwracanyProject p1,zwracanyProject p2, int j, byte nyaNyga[3] ) {
    byte czyRysowac = (p1.czyZa == 1 && p2.czyZa == 1 && (((p1.x.x > 0 && p1.x.x < WIDTH) || (p1.x.y > 0 && p1.x.y < HEIGHT)) && ((p2.x.x > 0 && p2.x.x < WIDTH)  || (p2.x.y > 0 && p2.x.y < HEIGHT))  ));
    if (czyRysowac) {
        SDL_SetRenderDrawColor(ren, nyaNyga[0], nyaNyga[1], nyaNyga[2], 255);
        SDL_RenderDrawLine(ren, p1.x.x, p1.x.y, p2.x.x, p2.x.y);
    }
}


byte czyKolizjaOdwort(Vec3 przesuniecie,byte change) {
    byte czyKolizjaZTa = FALSE;

    Vec3 nowaPosC = camPos;
    nowaPosC.x += przesuniecie.x;nowaPosC.y += przesuniecie.y;nowaPosC.z += przesuniecie.z;

    for (int i = 1; i < amountOfCubes; i++) {
        if ((nowaPosC.x < cubes[i].vec.x+0.5 && nowaPosC.y < cubes[i].vec.y+0.5 && nowaPosC.z < cubes[i].vec.z+0.5 &&
            nowaPosC.x > cubes[i].vec.x-0.5 && nowaPosC.y > cubes[i].vec.y-0.5 && nowaPosC.z > cubes[i].vec.z-0.5 )) {
            czySmiec
            if (change && camPos.y < cubes[i].vec.y-0.5 ) {
                camPos.y=cubes[i].vec.y-1.0f;
                punktOdniesienia = cubes[i].vec;
                punktOdniesienia.y = cubes[i].vec.y - 1.0f;
                skokPrzyspieszenie = 0;
                skokPredkosc=0;
                czyObiektDoOdbicia = TRUE;
                cubes[i].jumpOrNot = TRUE;
            }
            return FALSE;
        }
    }
    if (change == 1) camPos = nowaPosC;
    return TRUE;
}

void punktOdniesieniaF() {
    if (punktOdniesienia.y < 0) {
        if (!(camPos.x < punktOdniesienia.x+0.5 && camPos.z < punktOdniesienia.z+0.5 && camPos.x > punktOdniesienia.x-0.5  && camPos.z > punktOdniesienia.z-0.5) ) punktOdniesienia.y = 0;
    }
}


void newCube() {if (cubes[amountOfCubes-1].jumpOrNot) {
        int  meow[2] = {(1+ rand() % 2)*om[rand() % 2] , (1+ rand() % 2)*om[rand() % 2] };
        Vec3I nowaPosC = {cubes[amountOfCubes-1].vec.x + meow[0],cubes[amountOfCubes-1].vec.y - (rand() % 3) -1,cubes[amountOfCubes-1].vec.z + meow[1]};

        for (int i = 1; i < amountOfCubes; i++) {
            if (fabsf(nowaPosC.x - cubes[i].vec.x) < 1.0f && fabsf(nowaPosC.y - cubes[i].vec.y) < 1.0f && fabsf(nowaPosC.z - cubes[i].vec.z) < 1.0f) return;
        }

        amountOfCubes++;
        kostka  * tmp = realloc(cubes, amountOfCubes * sizeof(kostka));
        cubes = tmp;
        cubes[amountOfCubes-1] =  (kostka){{0,0,0},{100+rand()%142,100+rand()%142,100+rand()%142},0};

        cubes[amountOfCubes-1].vec = nowaPosC;
    }
}


byte counterFPS = 0;

int main() {
    srand(time(NULL));
    amountOfCubes = 3;
    cubes = malloc(sizeof(kostka) * amountOfCubes);


    //SDL_Texture* bron = IMG_LoadTexture(ren,"bronPalna.png");
    //SDL_Rect miejsceBroni = { WIDTH * 0.40625, HEIGHT * 0.8125,  WIDTH * 0.1875, HEIGHT * 0.1875};

    cubes[1] = (kostka){{0, 0, 0}, {0, 255,255},FALSE};
    cubes[2] = (kostka){{0, 0, 1}, {0, 255,255},FALSE};

    SDL_Init(SDL_INIT_VIDEO);
    win = SDL_CreateWindow("3D Cube", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, 0);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    SDL_SetRelativeMouseMode(SDL_TRUE);
    SDL_RenderSetLogicalSize(ren, WIDTH, HEIGHT);


    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_MOUSEMOTION) {
                camYaw += e.motion.xrel * 0.005f;
                if (camPitch + e.motion.yrel * 0.005f < 1.57f && camPitch + e.motion.yrel * 0.005f > -1.57f) camPitch += e.motion.yrel * 0.005f;
            }
            else if (e.key.keysym.sym == SDLK_LSHIFT) {
                fillState = !fillState;
            }
        }

        const uint8_t* keys = SDL_GetKeyboardState(NULL);
        float speed = 0.1f;
        if (keys[SDL_SCANCODE_W]) czyKolizjaOdwort((Vec3){sin(camYaw) * speed,0,cos(camYaw) * speed},1);
        if (keys[SDL_SCANCODE_S]) czyKolizjaOdwort((Vec3){-sin(camYaw) * speed,0,-cos(camYaw) * speed},1);
        if (keys[SDL_SCANCODE_A]) czyKolizjaOdwort((Vec3){-cos(camYaw) * speed,0,sin(camYaw) * speed},1);
        if (keys[SDL_SCANCODE_D]) czyKolizjaOdwort((Vec3){cos(camYaw) * speed,0,-sin(camYaw) * speed},1);
        if (keys[SDL_SCANCODE_1] || keys[SDL_SCANCODE_0]) {
            ultraDebug = TRUE;
        }
        if (keys[SDL_SCANCODE_9]) {
            camPos.y = -40;
            czyObiektDoOdbicia= FALSE;
        }
        if (keys[SDL_SCANCODE_SPACE] && czyObiektDoOdbicia ) {
            skokPrzyspieszenie=5;
            skokPredkosc=0;
            czyObiektDoOdbicia = 0;
        }




        SDL_SetRenderDrawColor(ren, 20, 20, 25, 255);
        SDL_RenderClear(ren);
        SDL_SetRenderDrawColor(ren,127,127,127,0);

        int iloscElementow = 0;
        SDL_Point musztarda[8000];

        #pragma omp target map(to: cubeE[0:8], edges[0:12][0:2], camPos) map(from: musztarda[0:iloscElementow], iloscElementow)
        {
            #pragma omp teams distribute parallel for collapse(2)
            for (int b = -12; b <=12; b++) for (int j = -12; j <= 12; j++) for (int i = 4; i < 11; i++) 
            {
                Vec3 cubeFor[8];
                zwracanyProject point[8];
                for (int k = 0; k < 8; k++) {
                    cubeFor[k] = (Vec3){cubeE[k].x+j, cubeE[k].y+1, cubeE[k].z+b };
                }
                float waleWonia = camPos.x - (int)camPos.x, waleWonia2 = camPos.z - (int)camPos.z;

                for (int k = 0; k < 8; k++) point[k] = project(cubeFor[k],(Vec3){waleWonia,camPos.y,waleWonia2});
                zwracanyProject ny[] = {point[edges[i][0]],point[edges[i][1]]};
                if (ny[0].czyZa == 1 && ny[1].czyZa == 1 && (((ny[0].x.x > 0 && ny[0].x.x < WIDTH) || (ny[0].x.y > 0 && ny[0].x.y < HEIGHT)) && ((ny[1].x.x > 0 && ny[1].x.x < WIDTH)  || (ny[1].x.y > 0 && ny[1].x.y < HEIGHT))  )) {
                    
                    for (int p =0; p < 2; p++) musztarda[iloscElementow+p] = ny[p].x;
                    iloscElementow+=2;
                }
            }
        }

        for (int i=0;i<iloscElementow;i+=2) SDL_RenderDrawLine(ren,musztarda[i].x,musztarda[i].y,musztarda[i+1].x,musztarda[i+1].y );
    

        //kolejnosc

        int nk[amountOfCubes];
        float odleglosc[amountOfCubes+1];
        byte czyJuzByl[amountOfCubes];
        odleglosc[amountOfCubes] = 100;

        for (int j = 1; j < amountOfCubes; j++) {
            czyJuzByl[j] = 0;
            odleglosc[j] =  (fabsf(cubes[j].vec.z - camPos.z) + fabsf(cubes[j].vec.x - camPos.x) + fabsf(cubes[j].vec.y - camPos.y));
            nk[j] = amountOfCubes;
        }

        for (int k = 1; k < amountOfCubes; k++) {
            for (int i = 1; i < amountOfCubes; i++) if (odleglosc[i] < odleglosc[nk[k]] && !czyJuzByl[i]) nk[k] = i;
            czyJuzByl[nk[k]] = 1;
        }
        //koniec kolejnosc

        //render każdej kostki
        for (int jjj = amountOfCubes-1; jjj > 0; jjj--) {
            int j = nk[jjj];

            Vec3 cubeFor[8];
            zwracanyProject point[8];
            byte czySciana[6] ={1,1,1,1,1,1};
            for (int k = 0; k < 8; k++) {
                cubeFor[k] = cubeE[k];
                cubeFor[k].x+=cubes[j].vec.x; cubeFor[k].y+=cubes[j].vec.y; cubeFor[k].z+=cubes[j].vec.z;
            }
            for (int k = 0; k < 8; k++) point[k] = project(cubeFor[k],camPos);

            for (int i = 1; i < amountOfCubes; i++) if (j!=i) {
        
                for (int o1 = 0; o1 < 6; o1++){
                    if (cubes[i].vec.x+np[o1][0] == cubes[j].vec.x && cubes[i].vec.y+np[o1][1] == cubes[j].vec.y && cubes[i].vec.z+np[o1][2] == cubes[j].vec.z) {
                        czySciana[o1] = FALSE;
                    }
                }
            }
            
            for (int i = 0; i < 6; i++) {
                float sumOdleglosci = (abs(cubes[j].vec.z - camPos.z) + abs(cubes[j].vec.x - camPos.x) + abs(cubes[j].vec.y - camPos.y));
                if (sumOdleglosci < 30) {
                    zwracanyProject punkty4[4] = {point[cubeWalls[i][0]], point[cubeWalls[i][1]],point[cubeWalls[i][2]],point[cubeWalls[i][3]]};

                    byte cl[3];
                    for (int k = 0; k < 3; k++) {
                        if (((int)cubes[j].c[k]) - 50 < 0) cl[k] = 0;
                        else cl[k] = cubes[j].c[k] - 50;
                    }
                    if (fillState) if (czySciana[i]) fill(punkty4,cl);
                }
            }

            for (int i = 0; i < 12; i++) {
                float sumOdleglosci = (abs(cubes[j].vec.z - camPos.z) + abs(cubes[j].vec.x - camPos.x) + abs(cubes[j].vec.y - camPos.y));
                if (sumOdleglosci < 30) fortniteGames(point[edges[i][0]],point[edges[i][1]],j,cubes[j].c);
            }
        }
        //koniec każdej kostki

        skokPredkosc+=skokPrzyspieszenie/2.0f;

        byte info = czyKolizjaOdwort((Vec3){0,-skokPredkosc*0.01f,0},2);
        if (info) {
            skokPrzyspieszenie-=0.4f;
            if (camPos.y -  skokPredkosc*0.01f >  punktOdniesienia.y) {
                czySmiec
                camPos.y = punktOdniesienia.y;
                skokPredkosc = 0; skokPrzyspieszenie =0;
                czyObiektDoOdbicia = TRUE;
            }
            else camPos.y-=skokPredkosc*0.01f;
            
        }
        else czySmiec


        punktOdniesieniaF();


        newCube();
        counterFPS++;

        SDL_RenderPresent(ren);
        
        SDL_Delay(msTime);
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}