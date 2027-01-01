extern const Byte spin[];
static float sq(float x){return x*x;}
static float absf(float x){return x<0?-x:x;}
static float sat(float x){return x<0?0:x>1?1:x;}
static float root(float x){return __builtin_sqrtf(x);}
static int read16(const Byte*p){return p[0]+p[1]*256;}
static void shadow(float cx,float w,int dark){
    int x0=(int)(cx*2);
    for(int j=-17;j<=17;j++)for(int i=(int)(-w*3.2f);i<w*3.2f;i++){
        float v=sat(1-sq(j/17.f)-sq(i/(w*3.2f)));
        Pixel *p=&scene[418+j][x0+i];
        *p=mix(*p,(Pixel){12,8,5,255},(int)(v*v*v*(dark?120:32)));
    }
}
static void displayModel(int frame,int dark){
    static Pixel palette[256];
    if(!palette[255].a)for(int g=0;g<256;g++){
        float v=(251-g)*.054f+1.1f;
        palette[g]=(Pixel){sat((g+v*1.35f)/255)*255,g,sat((g-v*.86f)/255)*255,255};
    }
    double t=frame*.020943951023931955;
    float c=cos(t),s=sin(t);
    shadow(118-32*c+8*s,16,dark);shadow(118+32*c+8*s,16,dark);
    shadow(278,22+17*sq(c),dark);
    const Byte*idx=spin+4*frame;
    const Byte*p=spin+read16(idx)+65536*read16(idx+2);
    for(int y=180;y<416;y++){
        for(;;){
            int x=read16(p);p+=2;if(x==65535)break;
            int n=read16(p);p+=2;
            Pixel*d=&scene[y][104+x];
            while(n--){
                int value=*p++;
                if(value)*d=palette[value];
                else{int a=*p++*64; *d=mix(*d,palette[*p++],a);}
                d++;
            }
        }
    }
}
