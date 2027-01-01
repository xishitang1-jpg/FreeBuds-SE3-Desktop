#include "protocol.h"
#include "platform.h"
#include "render.h"
#include "bluetooth.h"
static const W app[]=L"FreeBuds SE 3",classname[]=L"SE3.Power.Panel.1";
static Tray tray;
static H surface; static Pixel *pixels;
static Point size;
static Levels levels={{-1,-1,-1}};
static int state=SEARCH,shown,closing,dirty=1,online;
static U32 taskbar,errCode;
static double opened,closingAt,disappear,lastPop;
static int forcePresent;
static W* add(W*p,const W*s){while(*s)*p++=*s++;*p=0;return p;}
static W* number(W*p,U32 n){
    if(n>=10)p=number(p,n/10);
    *p++='0'+n%10;*p=0;return p;
}
static W* percentage(W*p,int n){return n<0?add(p,L"–"):add(number(p,n),L"%");}
static const W* label(void){
    switch(state){
    case UNPAIRED:return L"未找到配对记录，请检查耳机名称和蓝牙设置";
    case OFFLINE:return L"已配对，等待电脑连接";
    case READING:return L"正在读取电量";
    case RETRY:return L"未读到电量，稍后重试";
    case NO_BT:return L"无法读取 Windows 蓝牙设备列表";
    case NO_DATA:return L"耳机暂未上报有效电量";
    case READY:case NO_CASE:return L"已连接";
    default:return L"正在查找耳机";
    }
}
static void updateTip(int create){
    W*p=add(tray.tip,L"FreeBuds SE 3\n");
    if(state==READY || state==NO_CASE){
        p=percentage(add(p,L"左 "),levels.v[0]);
        p=percentage(add(p,L"   右 "),levels.v[1]);
        percentage(add(p,L"   盒 (最近) "),levels.v[2]);
    }else add(p,label());
    Shell_NotifyIconW(create?0:1,&tray);
}
#include "motion.h"
static void tick(void);
#include "clock.h"
static void applyTheme(void){
    U32 light=1,len=4;
    if(!theme)RegGetValueW((H)(I64)-2147483647,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",16,0,&light,&len);
    dark=theme?theme==2:!light;dirty=1;
}
static void setFeedback(int n){
    feedback=n;untilFeedback=clockNow()+(n==10?3200:950);dirty=1;
}
static void requestRefresh(void){
    if(online)setFeedback(10);
    SetEvent(wake);
}
static double positionAt(double now){
    if(still)return 1;
    if(closing)return closeFrom*retreat(now-closingAt);
    return openFrom+(1-openFrom)*reveal(now-opened);
}
static void beginClose(double now){
    closeFrom=positionAt(now);closingAt=now;closing=1;opening=0;
    closeSpan=still?0:OUT_MS;
    egress=(SampleLog){0};
}
static void tick(void){
    if(!shown)return;
    double now=clockNow(),elapsed=now-opened;
    if(!closing && !opening && now-cachedAt>=1500)refreshScreen();
    Rect work=desktop;
    Point at={work.r-size.x,work.b-size.y},origin={0},cursor;

    int over=0;
    if(!testing && !closing && (still || elapsed>=IN_MS) && GetCursorPos(&cursor)){
        int x=(cursor.x-at.x)*388/size.x,y=(cursor.y-at.y)*326/size.y;
        if(x>=22 && x<=366 && y>=22 && y<=304){
            over=sq(x-338)+sq(y-50)<=225?3:x>=204 && y>=94?2:1;
            if(disappear<now+1600)disappear=now+1600;
        }
    }
    if(oldHover!=over){oldHover=hover=over;dirty=1;}
    if(feedback && now>=untilFeedback){feedback=0;dirty=1;}
    if(!closing && now>=disappear)beginClose(now);
    if(closing && now-closingAt>=closeSpan){
        if(!still)recordStep(&egress,now);
        stopTick();testing=0;shown=0;ShowWindow(hwnd,0);return;
    }
    int transition=opening||closing;
    if(opening){
        recordStep(&ingress,now);
        if(elapsed>=IN_MS)opening=0;
    }else if(closing)recordStep(&egress,now);
    double amount=positionAt(now);
    Byte alpha=(Byte)(255*opacity(amount)+.5);
    // Use a stable, fully drawn card while moving. Only new telemetry invalidates it.
    int frame=still?0:closing && previousFrame>=0?previousFrame:turnFrame(elapsed);
    int changed=dirty || previousFrame!=frame;
    if(changed){
        partial=!dirty && previousFrame>=0;
        render(levels,state,1,frame);
        scaleTo(pixels,size.x,size.y);
        dirty=0;previousFrame=frame;
    }
    at.y+=(int)((1-amount)*size.y*.42+.5);
    static int previousAlpha=-1,prevX=-100000,prevY=-100000;
    if(forcePresent || changed || previousAlpha!=alpha || prevX!=at.x || prevY!=at.y){
        int moved=0;
        if(!forcePresent && transition && !changed && previousAlpha==alpha)
            moved=SetWindowPos(hwnd,0,at.x,at.y,0,0,0x215);
        if(!moved){
            Blend blend={0,0,alpha,1};
            if(!UpdateLayeredWindow(hwnd,0,&at,&size,surface,&origin,0,&blend,2))dirty=1;
        }
        forcePresent=0;prevX=at.x;prevY=at.y;previousAlpha=alpha;
    }
    armClock();
}
static void show(void){
    int fresh=!shown;
    if(fresh || closing){
        double from=fresh?0:positionAt(clockNow());
        
        applyTheme();refreshScreen();
        openFrom=from;opening=!still;ingress=(SampleLog){0};
        // Prepare before the transition clock starts, including on a cold launch.
        partial=0;render(levels,state,1,0);scaleTo(pixels,size.x,size.y);
        previousFrame=0;dirty=0;opened=clockNow();
    }
    double now=clockNow();
    shown=1;closing=0;disappear=now+10000;lastPop=now;
    startTick();
    if(fresh){
        Point p={desktop.r-size.x,desktop.b},zero={0};
        Blend blend={0,0,0,1};
        UpdateLayeredWindow(hwnd,0,&p,&size,surface,&zero,0,&blend,2);
        ShowWindow(hwnd,4);forcePresent=1;opened=clockNow();
    }
    if(!fresh && opening)dirty=1;
    tick();
}
static void hide(void){
    if(!shown || closing)return;
    beginClose(clockNow());tick();
}

static void replay(void){
    if(still){
        MessageBoxW(hwnd,L"请先取消勾选“减少动态效果”，再试播进出动画。",app,0x40);
        return;
    }
    if(shown){stopTick();ShowWindow(hwnd,0);shown=0;}
    testing=1;show();disappear=clockNow()+1800;
}
static void diagnostic(void){
    W text[400]; W*p=add(text,label());
    if(errCode)p=number(add(p,L"\nWindows 错误码  "),errCode);
    add(p,L"\n\n请让耳机连接这台电脑，关闭其他耳机管理软件。\n设备名应为 HUAWEI FreeBuds SE 3 或 FreeBuds SE 3。\n\n将一只耳机放入充电盒并开盖，等几秒再刷新。\n盒电量取自耳机最近一次上报，合盖后可能不变。\n横线表示该项暂无可靠读数。");
    MessageBoxW(hwnd,text,app,0x40040);
}
static void menu(void){
    H m=CreatePopupMenu();Point pt;
    AppendMenuW(m,0,1,L"查看电量");
    AppendMenuW(m,0,2,L"刷新电量");
    AppendMenuW(m,0,3,L"蓝牙设置");
    AppendMenuW(m,0,4,L"连接诊断");
    AppendMenuW(m,0,11,L"试播进出动画");
    AppendMenuW(m,0,10,L"动画诊断");
    AppendMenuW(m,0x800,0,0);
    AppendMenuW(m,theme==0?8:0,6,L"跟随系统外观");
    AppendMenuW(m,theme==1?8:0,7,L"浅色");
    AppendMenuW(m,theme==2?8:0,8,L"深色");
    AppendMenuW(m,still?8:0,9,L"减少动态效果");
    AppendMenuW(m,0x800,0,0);
    AppendMenuW(m,0,5,L"退出");
    GetCursorPos(&pt);SetForegroundWindow(hwnd);
    int answer=TrackPopupMenu(m,0x102,pt.x,pt.y,0,hwnd,0);
    DestroyMenu(m);PostMessageW(hwnd,0,0,0);
    switch(answer){
    case 1:show();break;
    case 2:requestRefresh();show();break;
    case 3:ShellExecuteW(0,L"open",L"ms-settings:bluetooth",0,0,1);break;
    case 4:diagnostic();break;
    case 5:DestroyWindow(hwnd);break;
    case 6:case 7:case 8:theme=answer-6;applyTheme();show();break;
    case 9:still=!still;stopTick();opening=0;closing=0;opened=clockNow()-IN_MS;dirty=1;show();break;
    case 10:timingDialog();break;
    case 11:replay();break;
    }
}
static I64 proc(H h,U32 msg,U64 wp,I64 lp){
    if(taskbar && msg==taskbar){updateTip(1);return 0;}
    switch(msg){
    case POP:show();return 0;
    case 0x7e:case 0x1a:case 0x31a:applyTheme();refreshScreen();return 0;
    case TRAY:
        if(lp==0x202)show();
        if(lp==0x205)menu();
        return 0;
    case 0x205:menu();return 0;
    case 0x202:{
        int x=(lp&65535)*388/size.x,y=((lp>>16)&65535)*326/size.y;
        if(sq(x-338)+sq(y-50)<=225)hide();
        
        else if(state==OFFLINE || state==UNPAIRED || state==NO_BT)
            ShellExecuteW(0,L"open",L"ms-settings:bluetooth",0,0,1);
        else {requestRefresh();show();}
        return 0;
    }
    case 0x113:if(wp==1)tick();return 0;
    case STATE:
        if(wp==READY || wp==NO_CASE || wp==NO_DATA)return 0;
        feedback=0;online=0;state=(int)wp;errCode=(U32)lp;
        levels=(Levels){{-1,-1,-1}};
        dirty=1;updateTip(0);if(shown)tick();return 0;
    case BATTERY:{
        Levels fresh;
        for(int i=0;i<3;i++)fresh.v[i]=((wp>>(8*i))&255)-1;
        int automatic=(!online || lp) && (!shown || clockNow()-lastPop>2500);
        if(feedback==10)setFeedback(11);
        levels=fresh;state=statusOf(fresh);errCode=0;online=1;
        dirty=1;updateTip(0);
        if(automatic && !testing)show();else if(shown)tick();
        return 0;
    }
    case 0x10:hide();return 0;
    case 2:stopTick();Shell_NotifyIconW(2,&tray);DestroyIcon(tray.icon);PostQuitMessage(0);return 0;
    default:return DefWindowProcW(h,msg,wp,lp);
    }
}
static void fail(void){
    MessageBoxW(0,L"无法创建电量面板，请检查 Windows 桌面环境。",app,0x10);ExitProcess(1);
}
void Entry(void){
    SetProcessDPIAware();
    QueryPerformanceFrequency(&frequency);
    H existing=FindWindowW(classname,0);
    if(existing){
        if(FindWindowW(classname,L"FreeBuds SE 3 · 0.3"))PostMessageW(existing,POP,0,0);
        else MessageBoxW(0,L"请先右键任务栏里的旧版 FreeBuds 图标，选择退出，再启动新版。",app,0x40);
        ExitProcess(0);
    }
    H module=GetModuleHandleW(0);
    Class wc={.proc=proc,.instance=module,.cursor=LoadCursorW(0,(W*)32649),.name=classname};
    if(!RegisterClassW(&wc))fail();
    hwnd=CreateWindowExW(0x8080088,classname,L"FreeBuds SE 3 · 0.3",0x80000000,0,0,1,1,0,0,module,0);
    if(!hwnd)fail();
    H dc=GetDC(0);
    int dpi=GetDeviceCaps(dc,88);if(dpi<96)dpi=96;if(dpi>288)dpi=288;
    size.x=(388*dpi+48)/96;size.y=(326*dpi+48)/96;
    Bitmap b={.size=40,.w=size.x,.h=-size.y,.planes=1,.depth=32};
    H bits=0,bitmap=CreateDIBSection(dc,&b,0,&bits,0,0);
    pixels=bits;surface=CreateCompatibleDC(dc);
    ReleaseDC(0,dc);
    if(!bitmap || !surface || !pixels || !SelectObject(surface,bitmap))fail();
    static Pixel ico[1024];static Byte mask[128];
    for(int y=0;y<32;y++)for(int x=0;x<32;x++)ico[(31-y)*32+x]=premult(icon[y*32+x]);
    tray=(Tray){.size=sizeof(Tray),.hwnd=hwnd,.id=1,.flags=7,.callback=TRAY,
        .icon=CreateIcon(module,32,32,1,32,mask,(Byte*)ico)};
    taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    if(!tray.icon)fail();
    updateTip(1);
    wake=CreateEventW(0,0,0,0);
    if(!wake)fail();
    createClock();
    show();
    H thread=CreateThread(0,0,worker,0,0,0);
    if(!thread)fail();
    CloseHandle(thread);
    pump();
    stopTick();
    if(frameTimer)CloseHandle(frameTimer);
    ExitProcess(0);
}
