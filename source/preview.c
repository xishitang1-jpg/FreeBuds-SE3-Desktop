// Side-by-side light/dark motion preview with sample readings.
// Build only for the demo, never linked into the Windows app.
#include <stdio.h>
#include <stdlib.h>
#include "protocol.h"
#include "render.h"
#include "motion.h"
enum {W=582,H=489};
static Pixel layer[W*H],frame[H+1][W*2],desktop[H+1][W*2];
int main(void){
    Levels l={{100,98,76}};
    for(int y=0;y<=H;y++)for(int x=0;x<W*2;x++){
        int t=(x*2+y)*256/(4*W+H);
        Pixel c1=mix((Pixel){255,227,194,255},(Pixel){99,60,52,255},t);
        Pixel c2=mix((Pixel){251,211,218,255},(Pixel){65,31,22,255},t);
        desktop[y][x]=mix(c1,c2,y*256/H);
    }
    for(int k=0;k<390;k++){
        U64 ms=(k*1000)/60+600;
        double visible=ms<6000?1:ms<6250?retreat(ms-6000):0;
        if(ms>=6500){ms-=6500;visible=reveal(ms);}
        int rise=(int)((1-visible)*H*.42+.5);
        double fade=opacity(visible);
        for(dark=0;dark<2;dark++){
            render(l,READY,1,turnFrame(ms>6000?6000:ms));scaleTo(layer,W,H);
            for(int y=0;y<=H;y++)for(int x=0;x<W;x++){
                int tx=x+W*dark;
                Pixel bg=desktop[y][tx];
                Pixel c=(y>=rise && y-rise<H)?layer[(y-rise)*W+x]:(Pixel){0};
                float w=1-c.a*fade/255.;
                frame[y][tx]=(Pixel){bg.b*w+c.b*fade,bg.g*w+c.g*fade,bg.r*w+c.r*fade,255};
            }
        }
        fwrite(frame,1,sizeof(frame),stdout);
    }
}
