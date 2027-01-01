#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "protocol.h"
#include "render.h"
static Pixel a[1164*978],b[1164*978];
int main(void){
    Levels l={{100,98,76}};
    for(int i=0;i<256;i++){
        Pixel p={i,255-i,17,211};Pixel q=pack(lanes(p));assert(!memcmp(&p,&q,sizeof(p)));
    }
    int dpis[]={96,120,144,192,240,288};
    for(int d=0;d<6;d++){
        int w=(dpis[d]*388+48)/96,h=(dpis[d]*326+48)/96;
        dark=d%2;
        partial=0;render(l,READY,1,0);scaleTo(a,w,h);
        for(int i=1;i<300;i+=47){
            partial=1;render(l,READY,1,i);scaleTo(a,w,h);
            partial=0;render(l,READY,1,i);scaleTo(b,w,h);
            assert(!memcmp(a,b,sizeof(Pixel)*w*h));
        }
    }
    puts("DPI tests passed: 100%, 125%, 150%, 200%, 250%, 300%.");
}
