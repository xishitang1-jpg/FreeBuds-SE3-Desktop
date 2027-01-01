// Build a 5 second transparent turntable from our 3D models at 60 samples/sec.
// Each active scanline contains (start, length, values[]) spans. 0xffff ends a line.
// White ceramic uses a single intensity with a 2-bit subpixel coverage mask.
#include <stdio.h>
#include <stdlib.h>
#include "protocol.h"
#include "render.h"
#define FRAMES 300
static void put16(FILE*f,unsigned x){fputc(x&255,f);fputc(x>>8,f);}
static void put32(FILE*f,unsigned x){put16(f,x&65535);put16(f,x>>16);}
int main(int argc,char**argv){
    model();
    double a=0;const char*dest=argc>1?argv[1]:"spin.raw";
    FILE*f=fopen(dest,"wb"); if(!f)return 1;
    unsigned offsets[FRAMES];
    for(int i=0;i<FRAMES;i++)put32(f,0);
    for(int i=0;i<FRAMES;i++){
        a=2*PI*i/FRAMES;
        studio(a);
        offsets[i]=ftell(f);
        for(int y=0;y<236;y++){
            Byte buf[568],alpha[568];
            for(int x=0;x<568;x++){
                int g=0,n=0;
                for(int k=0;k<4;k++){
                    Sample*s=&samples[y*2+k/2][x*2+k%2];
                    if(s->depth<=-100)continue;
                    g+=shade(s).g;n++;
                }
                buf[x]=n?(g+n/2)/n:0;alpha[x]=n;
            }
            int x=0;
            while(x<568){
                if(!alpha[x]){x++;continue;}
                int start=x;
                while(x<568 && alpha[x])x++;
                put16(f,start);put16(f,x-start);
                for(int j=start;j<x;j++){
                    int g=buf[j];if(g<1)g=1;
                    if(alpha[j]!=4){fputc(0,f);fputc(alpha[j],f);}
                    fputc(g,f);
                }
            }
            put16(f,65535);
        }
    }
    if(fseek(f,0,SEEK_SET))return 1;
    for(int i=0;i<FRAMES;i++)put32(f,offsets[i]);
    return fclose(f)!=0;
}
