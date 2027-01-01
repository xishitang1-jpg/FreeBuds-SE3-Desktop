#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "protocol.h"
#include "render.h"
static int push(Reader*r,Byte*p,int n,Levels*l){
    int result=0;
    for(int i=0;i<n;i++){int k=feed(r,p[i],l);if(k)result=k;}
    return result;
}
static void seal(Byte*p,int n){unsigned c=check(p,n-2);p[n-2]=c>>8;p[n-1]=c;}
int main(){
    Byte frame[]={0x5a,0,0x14,0,1,8,1,1,0x61,2,3,0x61,0x61,0x5d,3,3,0,0,0,4,2,0x14,0x0a,0xba,0x5c};
    Byte lid[]={0x5a,0,6,0,0x2b,0x5f,1,1,0,3,5};
    Reader r={0}; Levels l={{-1,-1,-1}};
    assert(check(query,12)==0xfbb9);
    assert(push(&r,frame,8,&l)==0 && push(&r,frame+8,17,&l)==1);
    assert(l.v[0]==97 && l.v[1]==97 && l.v[2]==93);
    assert(push(&r,lid,11,&l)==2);
    lid[8]=1;seal(lid,11);assert(push(&r,lid,11,&l)==3);
    frame[5]=0x27;assert(!push(&r,frame,25,&l));
    frame[11]=0;frame[12]=19;frame[13]=255;seal(frame,25);
    assert(push(&r,frame,25,&l)==1 && l.v[0]==-1 && l.v[1]==19 && l.v[2]==-1 && statusOf(l)==NO_CASE);
    frame[10]=100;seal(frame,25);assert(!push(&r,frame,25,&l));
    static Pixel pixels[776*652];
    for(int i=0;i<9;i++){
        l=i==READY?(Levels){{100,98,76}}:i==NO_CASE?(Levels){{-1,18,-1}}:(Levels){{-1,-1,-1}};
        render(l,i,1,i*20);scaleTo(pixels,776,652);
        if(i==READY || i==NO_CASE || i==UNPAIRED){
            char name[32];sprintf(name,"test%d.bgra",i);FILE*f=fopen(name,"wb");
            fwrite(pixels,sizeof(Pixel),776*652,f);fclose(f);
        }
    }
    puts("SE 3 frame, CRC, events, unavailable values and UI tests passed");
}
