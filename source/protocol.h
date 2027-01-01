// FreeBuds SE 3 SPP battery data. No settings commands.
typedef unsigned char Byte;
typedef unsigned int U32;
typedef unsigned long long U64;
typedef struct {int v[3];} Levels;
typedef struct {Byte buf[8192]; int used;} Reader;
enum {SEARCH, UNPAIRED, OFFLINE, READING, READY, RETRY, NO_BT, NO_CASE, NO_DATA};
static const Byte query[]={0x5a,0,9,0,1,8,1,0,2,0,3,0,0xfb,0xb9};
static unsigned short check(const Byte* p, int n) {
    unsigned short v=0;
    while(n--) {
        v ^= *p++ << 8;
        for(int i=0;i<8;i++) v = (v<<1) ^ ((v&0x8000)?0x1021:0);
    }
    return v;
}
static int decode(const Byte *p,int n,Levels *out){
    if(p[3]!=0)return 0;
    if(p[4]==0x2b && p[5]==0x5f && n==11 && p[6]==1 && p[7]==1)
        return p[8]==0?2:3;
    if(p[4]!=1 || (p[5]!=8 && p[5]!=0x27))return 0;
    const Byte *values=0;
    int i=6;
    while(i<n-2) {
        if(i+2>n-2)return 0;
        int tag=p[i++],len=p[i++];
        if(i+len>n-2)return 0;
        if(tag==2 && len==3) values=p+i;
        i+=len;
    }
    if(!values)return 0;
    for(int j=0;j<3;j++){
        int v=values[j];
        // A closed, docked bud reports zero. Preserve a true 0 for the case.
        out->v[j]=(v>100 || (!v && j<2))?-1:v;
    }
    return 1;
}
// Consume one byte at a time. Accept split and coalesced RFCOMM packets.
static int feed(Reader *r,Byte b,Levels *out){
    if(!r->used && b!=0x5a)return 0;
    Byte *p=r->buf;
    p[r->used++]=b;
    if(r->used<3)return 0;
    int n=5+(p[1]<<8)+p[2];
    if(n<8 || n>(int)sizeof(r->buf)){r->used=0;return 0;}
    if(r->used<n)return 0;
    r->used=0;
    if(check(p,n-2)!=((p[n-2]<<8)|p[n-1]))return 0;
    return decode(p,n,out);
}
static int statusOf(Levels l){
    return (l.v[0]<0 && l.v[1]<0 && l.v[2]<0)?NO_DATA:l.v[2]<0?NO_CASE:READY;
}
