typedef struct { Byte b,g,r,a; } Pixel;
extern const Pixel card[],digits[],strip[],icon[];
extern double sin(double),cos(double),sqrt(double);
static Pixel scene[652][776];
static Pixel premult(Pixel p){
    int a=p.a;
    p.b=(a*p.b+127)/255; p.g=(a*p.g+127)/255; p.r=(a*p.r+127)/255;
    return p;
}
static Pixel mix(Pixel a, Pixel b, int weight){
    int na=256-weight;
    Pixel p={(a.b*na+b.b*weight)>>8,(a.g*na+b.g*weight)>>8,
             (a.r*na+b.r*weight)>>8,(a.a*na+b.a*weight)>>8};
    return p;
}
#ifdef BAKING
#include "studio.h"
#else
#include "spin.h"
static int dark,hover,feedback,partial;
static void stencil(int x,int y,int w,int h,const Pixel *src,int stride,Pixel color){
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        int a=src[j*stride+i].a;
        if(a)scene[y+j][x+i]=mix(scene[y+j][x+i],color,a+(a>>7));
    }
}
static void rounded(float cx,float cy,float w,float h,float radius,Pixel color){
    for(int y=(int)(cy*2-h-1);y<cy*2+h+1;y++)for(int x=(int)(cx*2-w-1);x<cx*2+w+1;x++){
        float a=absf(x+.5f-2*cx)-w+2*radius,b=absf(y+.5f-cy*2)-h+2*radius;
        if(a<0)a=0;
        if(b<0)b=0;
        int f=256*sat(2*radius+.5f-root(a*a+b*b));
        scene[y][x]=mix(scene[y][x],color,f);
    }
}
static void render(Levels l,int status,double progress,int frame){
    const Pixel *bg=card+dark*652*776;
    if(partial){
        for(int y=180;y<436;y++)for(int x=104;x<672;x++)scene[y][x]=bg[776*y+x];
        displayModel(frame,dark);
        return;
    }
    for(int y=0;y<652;y++)for(int x=0;x<776;x++){
        Pixel a=bg[776*y+x];
        scene[y][x]=a.a==255?a:premult(a);
    }
    displayModel(frame,dark);
    Pixel ink=dark?(Pixel){252,250,250,255}:(Pixel){34,30,28,255};
    Pixel muted=dark?(Pixel){189,182,181,255}:(Pixel){130,120,115,255};
    int index=feedback?feedback:status==READY && hover==2?9:status;
    stencil(142,146,492,40,strip+index*492*40,492,muted);
    if(hover==3){
        for(int y=77;y<124;y++)for(int x=653;x<700;x++)if(sq(y-100)+sq(x-676)<502)
            scene[y][x]=mix(scene[y][x],ink,32);
    }
    for(int i=0;i<3;i++){
        int n=l.v[i],x=i==0?82:i==1?154:278;
        Pixel green=dark?(Pixel){104,218,53,255}:(Pixel){89,192,40,255};
        Pixel color=n<=10?(Pixel){57,58,249,255}:n<=20?(Pixel){15,158,250,255}:green;
        Pixel inside=scene[460][x*2];
        Pixel border=dark?(Pixel){128,122,120,255}:(Pixel){188,181,178,255};
        rounded(x-1,232,28,13.5,4,border);
        rounded(x-1,232,26,11.5,3,inside);
        rounded(x+15,232,1.7f,5.2f,.84f,border);
        if(n>0 && n<=100){
            float w=.24f*n*progress;
            if(w<1)w=1;
            rounded(x-13+w/2,232,w,9.5f,w<4?w/2:2.05f,color);
        }
        if(n<0 || n>100)n=101;
        stencil(2*x-64,484,128,48,digits+((n/10)*48*1280+(n%10)*128),1280,n==101?muted:ink);
    }
}
// Resample only the moving region once the information layer is stable.
static U64 lanes(Pixel p){
    union {Pixel p;U32 w;} a={p};
    return ((U64)a.w | ((U64)a.w<<24)) & 0x00ff00ff00ff00ffULL;
}
static U64 lerp4(U64 a,U64 b,int t){
    return ((a*(256-t)+b*t)>>8)&0x00ff00ff00ff00ffULL;
}
static Pixel pack(U64 a){
    union {U32 w;Pixel p;} v={(U32)(a|(a>>24))};
    return v.p;
}
static void scaleTo(Pixel *dst,int w,int h){
    static int col[1164],oldWidth;
    if(oldWidth!=w){
        for(int x=0;x<w;x++){int sx=((2*x+1)*776*128)/w-128;col[x]=sx<0?0:sx;}
        oldWidth=w;
    }
    int y0=partial?178*h/652:0,y1=partial?438*h/652:h;
    int x0=partial?96*w/776:0,x1=partial?680*w/776:w;
    for(int y=y0;y<y1;y++){
        int sy=((2*y+1)*652*128)/h-128;
        if(sy<0)sy=0;
        int u=sy>>8,v=u<651?u+1:u;
        if(w==776 && h==652){
            for(int x=x0;x<x1;x++)dst[y*w+x]=scene[y][x];
            continue;
        }
        for(int x=x0;x<x1;x++){
            int sx=col[x],a=sx>>8,b=a<775?a+1:a;
            U64 top=lerp4(lanes(scene[u][a]),lanes(scene[u][b]),sx&255);
            U64 bottom=lerp4(lanes(scene[v][a]),lanes(scene[v][b]),sx&255);
            dst[y*w+x]=pack(lerp4(top,bottom,sy&255));
        }
    }
}
#endif
