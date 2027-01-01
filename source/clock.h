// Keep the Win32 message pump responsive while the next absolute frame slot is pending.
static int theme,still,previousFrame=-1,precision,oldHover;
static double untilFeedback,closeSpan,closeFrom,openFrom;
static I64 frequency;
static H frameTimer;
static int rate=60,timerKind,armed,legacy;
static Rect desktop;
static double cachedAt;
typedef struct {int calls;double start,end,last,worst;} SampleLog;
static SampleLog ingress,egress;
static int opening,testing;
static double clockNow(void){
    I64 n=0;
    if(!frequency || !QueryPerformanceCounter(&n))return (double)GetTickCount64();
    return (double)n*(1000.0/frequency);
}
static void refreshScreen(void){
    // DEVMODEW: size at byte 68, current frequency at byte 184.
    struct DisplayMode {W name[32];unsigned short spec,driver,size,extra;
                        U32 fields;Byte config[108];U32 hz,tail[8];};
    struct DisplayMode mode={.size=sizeof(struct DisplayMode)};
    _Static_assert(sizeof(struct DisplayMode)==220 && __builtin_offsetof(struct DisplayMode,hz)==184,"DEVMODEW");
    int hz=EnumDisplaySettingsW(0,0xffffffffu,&mode)?(int)mode.hz:0;
    if(hz<24 || hz>1000){
        H dc=GetDC(0);
        hz=dc?GetDeviceCaps(dc,116):0;
        if(dc)ReleaseDC(0,dc);
    }
    rate=hz>=24 && hz<=1000?hz:60;
    if(!SystemParametersInfoW(48,0,&desktop,0))
        desktop=(Rect){0,0,1920,1080};
    cachedAt=clockNow();
}
static void createClock(void){
    // synchronization timer, TIMER_MODIFY_STATE | SYNCHRONIZE.
    frameTimer=CreateWaitableTimerExW(0,0,2,0x100002);
    timerKind=frameTimer?2:0;
    if(!frameTimer){
        frameTimer=CreateWaitableTimerExW(0,0,0,0x100002);
        if(frameTimer)timerKind=1;
    }
}
static void recordStep(SampleLog *log,double now){
    if(log->calls && now-log->last>log->worst)log->worst=now-log->last;
    if(!log->calls)log->start=now;
    log->last=now;log->end=now;log->calls++;
}
static W *timingLine(W*p,const W*title,SampleLog s){
    p=add(p,title);
    if(s.calls<2 || s.end<=s.start)return add(p,L"等待动画完成");
    p=number(p,(U32)((s.calls-1)*1000./(s.end-s.start)+.5));
    p=add(p,L" 次/秒，最长间隔 ");
    U32 tenth=(U32)(s.worst*10+.5);
    p=number(p,tenth/10);p=add(p,L".");p=number(p,tenth%10);
    return add(p,L" 毫秒");
}
static void timingDialog(void){
    W info[480];
    W*p=number(add(info,L"主屏刷新率目标  "),rate);
    p=add(p,L" Hz\n调度方式  ");
    p=add(p,still?L"减少动态效果":timerKind==2?L"高精度等待计时器":timerKind==1?L"标准等待计时器":L"兼容定时器");
    p=timingLine(p,L"\n\n最近滑入  ",ingress);
    p=timingLine(p,L"\n最近滑出  ",egress);
    add(p,L"\n\n以上统计程序处理动画的节奏。实际显示帧率受 Windows 合成和显示器影响。\n模型旋转独立运行，目标为 60 帧/秒。");
    MessageBoxW(hwnd,info,L"动画诊断",0x40040);
}
static void stopTick(void){
    if(frameTimer && armed)CancelWaitableTimer(frameTimer);
    armed=0;legacy=0;KillTimer(hwnd,1);
    if(precision){timeEndPeriod(1);precision=0;}
}
static void fallbackClock(void){
    if(frameTimer){
        CancelWaitableTimer(frameTimer);CloseHandle(frameTimer);frameTimer=0;
    }
    timerKind=0;armed=0;
    if(shown && !legacy){SetTimer(hwnd,1,still?80:10,0);legacy=1;}
}
static void armClock(void){
    if(!shown)return;
    if(!frameTimer || still){
        if(!legacy){SetTimer(hwnd,1,still?80:10,0);legacy=1;}
        return;
    }
    double now=clockNow(),next;
    if(closing)next=following(closingAt,now,rate);
    else if(opening)next=following(opened,now,rate);
    else next=following(opened+IN_MS,now,60);
    // Subtract elapsed work time, never add it to the frame period.
    I64 due=-(I64)((next-now)*10000.+.5);
    if(due>=0)due=-1;
    if(!SetWaitableTimer(frameTimer,&due,0,0,0,0)){fallbackClock();return;}
    armed=1;
}
static void startTick(void){
    if(!still && !precision)precision=timeBeginPeriod(1)==0;
}
static void pump(void){
    Msg m;
    for(;;){
        if(shown && armed && frameTimer){
            U32 result=MsgWaitForMultipleObjectsEx(1,&frameTimer,0xffffffffu,0x04ff,4);
            if(result==0){armed=0;tick();continue;}
            if(result!=1){fallbackClock();continue;}
            for(int i=0;i<32 && PeekMessageW(&m,0,0,0,1);i++){
                if(m.msg==0x12)return;
                TranslateMessage(&m);DispatchMessageW(&m);
            }
        }else{
            if(GetMessageW(&m,0,0,0)<=0)return;
            TranslateMessage(&m);DispatchMessageW(&m);
        }
    }
}
