#include <SDL2/SDL.h>
#include <stdio.h>
#include <omp.h>

char np[6][3] = {
    {0,0,1},
    {0,0,-1},
    {1,0,0},
    {-1,0,0},
    {0,-1,0},
    {0,1,0},
};


SDL_Renderer* ren;


typedef unsigned char byte;
typedef struct {SDL_Point x; byte czyZa;} zwracanyProject;


#define WIDTH 800
#define HEIGHT 600

int om[] = {1,-1};

void fill(zwracanyProject c[4],byte color[3]) {

    SDL_Point a[4];
    for (int i = 0; i < 4; i++) {
        a[i] = c[i].x;
        if (c[i].czyZa != 1 || ((c[i].x.x > WIDTH && c[i].x.y > HEIGHT) || (c[i].x.x < 0 && c[i].x.y < 0) )  ) return;
    }

    SDL_Point p[2][2] = { {a[0],a[1]},{a[2],a[3]} };

    for (int z = 0; z < 2; z++) {
        if (p[z][0].x > p[z][1].x ) {
            SDL_Point u = p[z][0];
            p[z][0] = p[z][1];
            p[z][1] = u;
        }
    }


    SDL_Point t1[2][3] = {{p[0][0],p[0][1],p[1][0]},{p[1][0], p[1][1], p[0][1]}};
    SDL_SetRenderDrawColor(ren,color[0],color[1],color[2],0);

    
    int amountOfPoints = 1;

    for (int mmm = 0; mmm < 2; mmm++) {
        int dlugoscX1 = t1[mmm][1].x - t1[mmm][0].x;
        int dlugoscY1 = t1[mmm][1].y - t1[mmm][0].y;


        if (dlugoscX1 < 1 ) return;
        float stepY1 = ((float)dlugoscY1 / (float)dlugoscX1);
        float yCounter = t1[mmm][0].y;

        for (int x = t1[mmm][0].x; x < t1[mmm][1].x; x += 2 ) {
            char d = (stepY1 > 0) ? 1 : -1;

            for (int y2 = 0; y2 <= (int)fabsf(stepY1)*2; y2+=2 ) {
                SDL_RenderDrawLine(ren,x,(int)yCounter+y2*d,t1[mmm][2].x,t1[mmm][2].y);
            }

            yCounter+=stepY1*2;
        }
    }
}


    
