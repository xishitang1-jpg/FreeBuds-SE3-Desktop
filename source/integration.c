// Offline Win32 stand-ins. Exercise state, timing, and the same SPP session loop.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define select btSelect
#define connect btConnect
#define socket btSocket
#define send btSend
#define recv btRecv
#include "main.c"
static U64 clockMs=100;static int delay,visible,painted,lastAlpha,expected;
static Pixel buffer[582*489];
static int sent,received,openedByLid;
U64 GetTickCount64(void){return clockMs;}
U64 SetTimer(H h,U64 n,U32 ms,H m){delay=ms;return n;}
int KillTimer(H h,U64 n){delay=0;return 1;}
int ShowWindow(H h,int n){visible=n;return 1;}
int SystemParametersInfoW(U32 a,U32 b,H r,U32 c){*(Rect*)r=(Rect){0,0,1920,1040};return 1;}
int UpdateLayeredWindow(H h,H a,Point*at,Point*s,H b,Point*p,U32 c,Blend*m,U32 flags){
    if(at->y==1040 && !m->alpha)return 1;
    assert(s->x==582 && s->y==489 && at->x==1338 && flags==2);
    lastAlpha=m->alpha;painted++;return 1;
}
int Shell_NotifyIconW(U32 a,Tray*t){return 1;}
int PostMessageW(H h,U32 msg,U64 wp,I64 lp){
    if(msg==BATTERY){assert(wp==(98|(98<<8)|(94<<16)));if(lp)openedByLid++;}
    proc(h,msg,wp,lp);return 1;
}
U32 WaitForSingleObject(H h,U32 t){return 258;}
U32 GetLastError(void){return 259;}
int WSAGetLastError(void){return 10061;}
int btSend(U64 fd,const Byte*p,int n,int flags){
    assert(fd==3 && n==14 && !memcmp(p,query,n));sent++;return n;
}
int btSelect(int n,FDs*r,FDs*w,FDs*e,Timeout*t){
    assert(r->count==1 && r->fd[0]==3);clockMs+=500;return 1;
}
int btRecv(U64 fd,Byte*p,int n,int f){
    Byte response[]={0x5a,0,0x14,0,1,8,1,1,0x61,2,3,0x61,0x61,0x5d,3,3,0,0,0,4,2,0x14,0x0a,0xba,0x5c};
    Byte lid[]={0x5a,0,6,0,0x2b,0x5f,1,1,0,3,5};
    if(!received++){memcpy(p,lid,11);memcpy(p+11,response,4);return 15;}
    if(received==2){memcpy(p,response+4,21);return 21;}
    return 0;
}
U64 btSocket(int family,int type,int proto){assert(family==32 && type==1 && proto==3);return 3;}
int btConnect(U64 fd,Bth*b,int n){
    assert(fd==3 && b->addr==123 && n==30);
    if(!expected){assert(b->service.n==0x1101 && b->port==0);return -1;}
    assert(b->port==1 && b->service.n==0);return 0;
}
int closesocket(U64 fd){return 0;}
static H fakeFirst(Search*s,Device*d){
    assert(s->size==40 && !s->inquiry && d->size==560);
    d->auth=1;d->connected=1;d->addr=123;add(d->name,L"HUAWEI FreeBuds SE 3");return (H)1;
}
static int fakeNext(H h,Device*d){return 0;}
static int fakeDone(H h){return 1;}
I64 DefWindowProcW(H h,U32 m,U64 w,I64 l){return 0;}
H ShellExecuteW(H h,const W*a,const W*b,const W*c,const W*d,int e){return 0;}
int SetEvent(H h){return 1;}
H CreatePopupMenu(void){return 0;}
int AppendMenuW(H m,U32 a,U64 b,const W*c){return 0;}
int TrackPopupMenu(H m,U32 a,int b,int c,int d,H h,const Rect*r){return 0;}
int DestroyMenu(H m){return 1;}
static Point mouse;
int GetCursorPos(Point*p){*p=mouse;return 1;}
int SetForegroundWindow(H h){return 1;}
int MessageBoxW(H h,const W*a,const W*b,U32 n){return 1;}
int DestroyWindow(H h){return 1;}
int DestroyIcon(H h){return 1;}
void PostQuitMessage(int i){}
int CloseHandle(H h){return 1;}
static I64 timeQ,dueNext;
static int fakeHz=180,failTimer,moves;
H GetDC(H p){return (H)1;}
int ReleaseDC(H a,H b){return 1;}
int GetDeviceCaps(H d,int index){assert(index==116);return fakeHz;}
int QueryPerformanceCounter(I64*n){*n=timeQ;return 1;}
H CreateWaitableTimerExW(H a,const W*b,U32 flags,U32 rights){return (H)7;}
int CancelWaitableTimer(H a){dueNext=0;return 1;}
int SetWaitableTimer(H h,const I64*d,int step,H a,H b,int resume){
    assert(h==(H)7 && *d<0 && !step);
    dueNext=-*d;return !failTimer;
}
int SetWindowPos(H h,H b,int x,int y,int w,int height,U32 flags){
    assert((flags&0x15)==0x15);moves++;return 1;
}
static void simulatedStep(void){
    assert(dueNext>0 && armed);
    timeQ+=dueNext+200; // 20 us simulated timer delivery delay.
    dueNext=0;armed=0;tick();
}
static int dispatchCount;
U32 MsgWaitForMultipleObjectsEx(U32 n,const H*p,U32 ms,U32 mask,U32 flags){
    assert(n==1 && *p==(H)7 && ms==0xffffffffu && mask==0x04ff && flags==4 && dueNext>0);
    if(!dispatchCount)return 1;
    timeQ+=dueNext+200;dueNext=0;return 0;
}
int PeekMessageW(Msg*m,H h,U32 a,U32 b,U32 flags){
    if(dispatchCount)return 0;
    m->msg=0;return 1;
}
int TranslateMessage(Msg*m){return 1;}
I64 DispatchMessageW(Msg*m){dispatchCount++;return 0;}
int GetMessageW(Msg*m,H w,U32 a,U32 b){assert(!shown && !armed);return 0;}

static void exerciseClock(void){
    stopTick();shown=0;closing=0;still=0;dark=0;theme=0;
    mouse=(Point){0,0};frequency=10000000;timeQ=100000000;
    createClock();
    int monitors[]={60,120,144,165,180,240};
    for(unsigned i=0;i<sizeof(monitors)/sizeof(monitors[0]);i++){
        fakeHz=monitors[i];
        show();
        assert(rate==fakeHz && armed && timerKind==2);
        double prev=0;
        for(int j=0;opening && j<150;j++){
            simulatedStep();double pos=positionAt(clockNow());
            assert(pos>=prev && pos<=1);prev=pos;
            assert(previousFrame==0);
        }
        assert(!opening && prev==1);
        int target=1+(IN_MS*fakeHz+999)/1000;
        assert(ingress.calls==target);
        for(int j=0;j<4;j++)simulatedStep();
        assert(previousFrame==4);
        hide();
        for(int j=0;shown && j<150;j++){
            simulatedStep();double pos=positionAt(clockNow());
            assert(pos<=prev && pos>=0);prev=pos;
        }
        assert(!shown && !armed && !precision && !dueNext);
        assert(egress.calls==1+(OUT_MS*fakeHz+999)/1000);
        printf("Mock %d Hz, entry %d, exit %d steps, max %.3f/%.3f ms\n",fakeHz,ingress.calls,egress.calls,ingress.worst,egress.worst);
    }
    assert(moves);
    fakeHz=180;replay();assert(testing && shown);
    pump();assert(dispatchCount==1);
    assert(!shown && !testing && egress.calls==46 && ingress.calls==66);
    fakeHz=180;show();simulatedStep();
    timeQ+=300000;simulatedStep();
    assert(ingress.worst>30 && dueNext<=55556);
    double from=positionAt(clockNow());hide();
    assert(positionAt(clockNow())==from);
    simulatedStep();from=positionAt(clockNow());show();
    assert(positionAt(clockNow())==from);
    failTimer=1;simulatedStep();assert(legacy && !frameTimer && delay==10);
    stopTick();shown=0;
}
int EnumDisplaySettingsW(const W*d,U32 mode,H blob){
    assert(!d && mode==0xffffffffu);
    assert(((Byte*)blob)[68]==220);
    if(fakeHz==165)return 0;
    memcpy((Byte*)blob+184,&fakeHz,4);
    return 1;
}

int main(void){
    pixels=buffer;size=(Point){582,489};
    first=fakeFirst;next=fakeNext;done=fakeDone;
    U32 err=0;U64 addr=0;
    assert(matchName(L"FreeBuds SE3") && !matchName(L"FreeBuds SE 3 Pro") && !matchName(L"FreeBuds SE2"));
    assert(locate(&addr,&err)==READING && addr==123);
    assert(channel(addr,0,&err)==~0ULL && err==10061);
    expected=1;assert(channel(addr,1,&err)==3);
    assert(session(3)==10054 && sent==2 && openedByLid==1);
    assert(shown && visible && state==READY && levels.v[2]==93);
    while(shown && painted<1100){clockMs+=delay;proc(0,0x113,1,0);}
    assert(!visible && clockMs>=11350 && clockMs<11390 && lastAlpha<65);
    proc(0,TRAY,0,0x202);assert(shown && visible);
    proc(0,STATE,RETRY,10054);assert(levels.v[1]==-1 && errCode==10054);
    proc(0,0x202,0,(75<<16)+507);assert(closing);
    clockMs+=300;tick();assert(!shown);still=1;theme=2;show();assert(shown && dark && !precision);
    proc(0,BATTERY,101|(99<<8)|(77<<16),0);assert(levels.v[0]==100 && levels.v[1]==98 && levels.v[2]==76);
    mouse=(Point){1755,909};clockMs+=11000;tick();assert(shown && hover==2);
    proc(0,0x202,0,(243<<16)+420);assert(feedback==10);
    proc(0,BATTERY,101|(99<<8)|(77<<16),0);assert(feedback==11);
    theme=1;applyTheme();assert(!dark);mouse=(Point){0,0};clockMs+=10500;tick();assert(!shown);
    exerciseClock();
    puts("Offline integration passed: discovery, SPP fallback, read, lid event, animation, timeout, tray, reset and close.");
}
int RegGetValueW(H h,const W*k,const W*n,U32 a,U32*b,H c,U32*d){return 1;}
U32 timeBeginPeriod(U32 ms){return 0;}
U32 timeEndPeriod(U32 ms){return 0;}

int QueryPerformanceFrequency(I64*n){return 0;}
