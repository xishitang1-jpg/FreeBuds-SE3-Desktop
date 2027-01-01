// Compact orthographic software renderer for the ceramic SE 3.
// Coordinate system: X right, Y toward camera, Z up. All distances are DIPs.
typedef struct {float x,y,z;} V;
static V plus(V a,V b){return (V){a.x+b.x,a.y+b.y,a.z+b.z};}
static V sub(V a,V b){return (V){a.x-b.x,a.y-b.y,a.z-b.z};}
static V mul(V a,float k){return (V){a.x*k,a.y*k,a.z*k};}
static V cross(V a,V b){return(V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float sq(float x){return x*x;}
static V unit(V a){return mul(a,1.0f/__builtin_sqrtf(sq(a.x)+sq(a.y)+sq(a.z)+1e-16f));}
static float absf(float x){return x<0?-x:x;}
static float sat(float x){return x<0?0:x>1?1:x;}
static float bell(float x){x=sat(1-.22f*x*x);return x*x*x*x;}
static float root(float x){return __builtin_sqrtf(x);}
#define PI 3.141592653589793
enum {HEAD,STEM,GRILL,LIP,CONTACT,MIC,BOX,FACE};
typedef struct {V p,n;} Vertex;
typedef struct {Vertex v[76][80];int rows,cols,material;} Mesh;
static Mesh body,stem,grill,rim,topMic,base,port,box,face;
static float super(float s){return s<0?-root(-s):root(s);}
static void normals(Mesh*m){
    int n=m->cols;
    for(int r=0;r<m->rows;r++)for(int c=0;c<n;c++){
        V side=sub(m->v[r][(c+1)%n].p,m->v[r][(c+n-1)%n].p);
        V along=sub(m->v[r+(r+1<m->rows)][c].p,m->v[r-(r>0)][c].p);
        m->v[r][c].n=unit(cross(side,along));
    }
}
static void ell(Mesh*m,int id,V o,V extent,int a,int b){
    m->rows=a;m->cols=b;m->material=id;
    for(int r=0;r<a;r++)for(int c=0;c<b;c++){
        double v=(r/(double)(a-1)-.5)*(PI-.001),u=c*(2*PI/b);
        V p={cos(v)*cos(u),cos(v)*sin(u),sin(v)};
        m->v[r][c].p=plus(o,(V){extent.x*p.x,extent.y*p.y,extent.z*p.z});
        m->v[r][c].n=unit((V){p.x/extent.x,p.y/extent.y,p.z/extent.z});
    }
}
static void model(void){
    body.rows=42;body.cols=56;body.material=HEAD;
    for(int r=0;r<body.rows;r++)for(int c=0;c<body.cols;c++){
        double u=c*(2*PI/body.cols),v=-PI/2+.0001+2.71*r/(body.rows-1);
        float e=sin(v), k=cos(v)*(1-.09f*e);
        body.v[r][c].p=(V){1+19*e,15.8*k*cos(u),21.8-2.3*e+16.4*k*sin(u)};
    }
    normals(&body);
    // A separate speaker surround and dark grille.
    ell(&rim,LIP,(V){18.15,0,19.72},(V){.84,6.57,6.80},16,40);
    ell(&grill,GRILL,(V){18.75,0,19.72},(V){.68,5.64,6.03},16,40);
    ell(&topMic,MIC,(V){-.7,0,38.25},(V){2.25,1,.37},10,18);
    stem.rows=26;stem.cols=36;stem.material=STEM;
    for(int r=0;r<stem.rows;r++)for(int c=0;c<stem.cols;c++){
        double a=(r<13?(r-12):r-13)*(PI-.002)/24, u=c*(2*PI/stem.cols);
        float f=cos(a);
        stem.v[r][c].p=(V){-4.3+6.65*f*cos(u),-8.65+6.75*f*sin(u),(r<13?-35:21.8)+4.4*sin(a)};
    }
    normals(&stem);
    ell(&base,CONTACT,(V){-4.3,-8.65,-37.5},(V){5.95,5.95,2.35},12,32);
    ell(&port,MIC,(V){-4.3,-8.65,-39.72},(V){2.4,1,.43},10,14);
    ell(&face,FACE,(V){-4.3,-15.19,13},(V){2.15,.39,7.2},14,28);
    box.rows=65;box.cols=80;box.material=BOX;
    for(int r=0;r<box.rows;r++)for(int c=0;c<box.cols;c++){
        double a=(r/(double)(box.rows-1)-.5)*(PI-.000002),u=c*(2*PI/box.cols);
        float s=sin(a),k=cos(a);
        float x=super(cos(u)),y=super(sin(u));
        box.v[r][c].p=(V){48*super(k)*x,22.4*root(k)*y,48*super(s)};
    }
    normals(&box);
}
// Build a single layer of camera-facing surfaces before shading.
enum {SS=4, WIDTH=284*SS, HEIGHT=118*SS};
typedef struct {float x,y,d;V n,p;} Project;
typedef struct {float depth;int m;V n,p;} Sample;
static Sample samples[HEIGHT][WIDTH];
static Project lattice[76][80];
static void triangle(Project a,Project b,Project c,int m){
    float dx=b.x-a.x, dy=b.y-a.y, ex=c.x-a.x, ey=c.y-a.y, area=dx*ey-ex*dy;
    if(absf(area)<.00001)return;
    int left=a.x, right=a.x, top=a.y, bottom=a.y;
    if((int)b.x<left)left=b.x;
    if((int)c.x<left)left=c.x;
    if((int)b.x>right)right=b.x;
    if((int)c.x>right)right=c.x;
    if((int)b.y<top)top=b.y;
    if((int)c.y<top)top=c.y;
    if((int)b.y>bottom)bottom=b.y;
    if((int)c.y>bottom)bottom=c.y;
    if(left<0)left=0;
    if(top<0)top=0;
    if(right>=WIDTH)right=WIDTH-1;
    if(bottom>=HEIGHT)bottom=HEIGHT-1;
    float f=1/area;dx*=f;dy*=f;ex*=f;ey*=f;
    for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++){
        float px=x+.5f-a.x,py=y+.5f-a.y;
        float v=px*ey-py*ex,w=py*dx-px*dy,u=1-v-w;
        if(v<-.00005f || w<-.00005f || u<-.00005f)continue;
        Sample *s=&samples[y][x];
        float d=u*a.d+v*b.d+w*c.d;
        if(s->depth>=d)continue;
        s->depth=d;s->m=m;
        s->n=plus(plus(mul(a.n,u),mul(b.n,v)),mul(c.n,w));
        s->p=plus(plus(mul(a.p,u),mul(b.p,v)),mul(c.p,w));
    }
}
typedef struct {V ex,ey,ez,origin;} Pose;
static V apply(Pose*t,V p){return plus(plus(mul(t->ex,p.x),mul(t->ey,p.y)),mul(t->ez,p.z));}
static V camera(V p){return (V){p.x,.99595f*p.y+.08988f*p.z,.99595f*p.z-.08988f*p.y};}
static V turn(V p,float c,float s){return (V){c*p.x-s*p.y,s*p.x+c*p.y,p.z};}
static Pose pose(double angle,int side){
    float c=cos(angle),s=sin(angle);
    if(!side)return (Pose){camera((V){c,s,0}),camera((V){-s,c,0}),camera((V){0,0,1}),(V){226,0,0}};
    float a=side*.914f,b=.4057f,tilt=.122f;
    V x={a*.9925f,b*.9925f,-tilt}, y={-side*b,.914f,0},z={a*tilt,b*tilt,.9925f};
    V o=camera(turn((V){-side*30.5f,0,0},c,s));
    return(Pose){camera(turn(x,c,s)),camera(turn(y,c,s)),camera(turn(z,c,s)),plus(o,(V){66,0,-2})};
}
static void project(Mesh*m,Pose*t){
    int cols=m->cols;
    for(int i=0;i<m->rows;i++)for(int j=0;j<cols;j++){
        Vertex v=m->v[i][j];
        V p=plus(t->origin,apply(t,v.p)),n=apply(t,v.n);
        lattice[i][j]=(Project){SS*p.x,SS*(59-p.z),p.y,n,v.p};
    }
    for(int i=1;i<m->rows;i++)for(int j=0;j<cols;j++){
        int k=(j+1)%cols;
        Project a=lattice[i-1][j],b=lattice[i-1][k],c=lattice[i][k],d=lattice[i][j];
        if(a.n.y<-.02 && b.n.y<-.02 && c.n.y<-.02 && d.n.y<-.02)continue;
        triangle(a,b,c,m->material);triangle(a,c,d,m->material);
    }
}
extern const Pixel mark[];
static Pixel shade(Sample*s){
    V n=unit(s->n);float x=n.x,y=n.y,z=n.z;
    V p=s->p;
    float panel=bell((x+.44f-.11f*z)*9)*bell((z-.23f)*1.35f)
              +.51f*bell((x-.58f)*14)*bell(z*1.4f)+.56f*bell((z-.54f)*16)*bell((x+.15f)*1.55f);
    float edge=1-sat(y);
    float lum=229+20*z-9*x-69*edge*edge-34*sq(sat(-z)) + panel*(s->m==BOX?24:48) + 37*bell((y-.1f)*11);
    float v=0;
    switch(s->m){
    case HEAD:{
        float a=(p.z-21.6f)*.22f;
        if(p.y>0 && absf(a)<1.05f && absf(p.x+1.0f-1.85f*a*a)<.92f)lum=21+13*z+9*panel;
        if(p.y<-5)lum-=62*bell((p.x+4.3f)/7)*bell((p.z-10)/8);
        if(absf(p.x-5.6f)<.09f)lum-=15;
        break;
    }
    case STEM:
        lum-=67*bell((p.z-7)/9)*sat((p.y+13)*.1f);
        if(p.z<-35.5 && p.z>-36.05)lum-=48;
        break;
    case FACE:lum-=14;break;
    case GRILL:lum=19+11*y+7*z+6*panel;break;
    case MIC:lum=19+6*y;break;
    case CONTACT:lum=45+119*sq(sat(y))+85*panel;break;
    case LIP:lum=106+67*y+62*panel;break;
    case BOX:{
        float ax=absf(p.x);
        if(p.y>0 && ax<15.3f && absf(p.z)<4.2f){
            int u=(int)((p.x+15.3f)*10),k=(int)((4.2f-p.z)*10);
            if(u>=0 && u<306 && k>=0 && k<84)lum-=62*mark[k*306+u].a/255.f;
        }
        float gap=absf(p.z-19);
        if(gap<.78f)lum-=74*sat((.8f-gap)*2.1f);
        if(p.y>0 && ax<20 && gap<1.66f){
            float q=sq(gap/1.66f)+sq(ax>18?(ax-18)/2:0);
            if(q<1)lum=195+18*q-(p.z-19)*9;
        }
        if(p.y>0 && sq(p.z+36.5f)+sq(p.x)<1.32f)lum=89;
        if(p.y<0 && ax<19.7f && p.z>12 && p.z<19)lum=141+30*(p.z-12)/7;
        break;
    }}
    v=(251-lum)*.054f+1.1f;
    return(Pixel){sat((lum+v*1.35f)/255)*255,sat(lum/255)*255,sat((lum-v*.86f)/255)*255,255};
}
static void studio(double angle){
    for(int j=0;j<HEIGHT;j++)for(int i=0;i<WIDTH;i++)samples[j][i].depth=-110;
    for(int side=-1;side<=1;side+=2){
        Pose t=pose(angle,side);
        project(&body,&t);project(&stem,&t);project(&rim,&t);project(&grill,&t);
        project(&topMic,&t);project(&base,&t);project(&port,&t);project(&face,&t);
    }
    Pose t=pose(angle,0);project(&box,&t);
}
