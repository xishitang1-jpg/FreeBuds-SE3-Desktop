// All I/O stays on one background thread. Enumeration is cache-only.
static H hwnd,wake;
enum {TRAY=0x8001, STATE, BATTERY, OPEN, POP};
static H (*first)(Search*,Device*);
static int (*next)(H,Device*),(*done)(H);
static int matchName(const W* name){
    const W *a=L"huaweifreebudsse3",*b=L"freebudsse3";
    int i=0,j=0;
    for(int k=0;k<248 && name[k];k++){
        W c=name[k];
        if(c==' ' || c=='-' || c=='_')continue;
        if(c>='A' && c<='Z')c+=32;
        i=(i>=0 && a[i]==c)?i+1:-1;
        j=(j>=0 && b[j]==c)?j+1:-1;
    }
    return (i>=0 && !a[i]) || (j>=0 && !b[j]);
}
static int locate(U64 *address,U32 *error){
    Search s={sizeof(Search),1,1,0,1,0,0,0};
    Device d={.size=sizeof(Device)};
    H it=first(&s,&d);
    if(!it){*error=GetLastError();return *error==259?UNPAIRED:NO_BT;}
    int status=UNPAIRED;
    do{
        d.name[247]=0;
        if((d.auth || d.remembered) && matchName(d.name)){
            status=OFFLINE;
            if(d.connected){*address=d.addr;status=READING;break;}
        }
        d.size=sizeof(Device);
    }while(next(it,&d));
    done(it);
    return status;
}
static void report(int state,U32 err){
    static int previous=-1;static U32 last;
    if(state!=previous || err!=last)PostMessageW(hwnd,STATE,state,err);
    previous=state;last=err;
}
static U64 channel(U64 address,int direct,U32 *err){
    // Resolve the Serial Port service by UUID, or use the documented channel 1.
    Bth b={.family=32,.addr=address};
    if(direct)b.port=1;
    else b.service=(Guid){0x1101,0,0x1000,{0x80,0,0,0x80,0x5f,0x9b,0x34,0xfb}};
    U64 fd=socket(32,1,3);
    if(fd==~0ULL){*err=WSAGetLastError();return fd;}
    if(connect(fd,&b,sizeof(b))==0)return fd;
    *err=WSAGetLastError();closesocket(fd);return ~0ULL;
}
static U32 session(U64 fd){
    static Reader stream;stream.used=0;
    static Byte data[2048];
    U64 until=GetTickCount64()+8000,request=0;
    int pendingOpen=0;
    for(;;){
        U64 now=GetTickCount64();
        if(now>=until)return 10060;
        if(now>=request || WaitForSingleObject(wake,0)==0){
            for(int i=0;i<(int)sizeof(query);){
                int n=send(fd,query+i,sizeof(query)-i,0);
                if(n<=0)return WSAGetLastError();
                i+=n;
            }
            request=now+30000;
        }
        Timeout timeout={0,500000};FDs set={1,{fd}};
        int n=select(0,&set,0,0,&timeout);
        if(n<0)return WSAGetLastError();
        if(!n)continue;
        n=recv(fd,data,sizeof(data),0);
        if(n<=0)return n?WSAGetLastError():10054;
        Levels l;
        for(int i=0;i<n;i++){
            int type=feed(&stream,data[i],&l);
            if(type==1){
                until=GetTickCount64()+45000;
                report(statusOf(l),0);
                U32 packed=(l.v[0]+1)|((l.v[1]+1)<<8)|((l.v[2]+1)<<16);
                PostMessageW(hwnd,BATTERY,packed,pendingOpen);
                pendingOpen=0;
            }else if(type>=2){
                pendingOpen=(type==2);
                request=GetTickCount64()+450;
            }
        }
    }
}
static U32 worker(H unused){
    (void)unused;
    H dll=LoadLibraryExW(L"bthprops.cpl",0,0x800);
    if(!dll){report(NO_BT,GetLastError());return 1;}
    first=GetProcAddress(dll,"BluetoothFindFirstDevice");
    next=GetProcAddress(dll,"BluetoothFindNextDevice");
    done=GetProcAddress(dll,"BluetoothFindDeviceClose");
    if(!first || !next || !done){report(NO_BT,127);return 1;}
    static U64 wsa[64];
    int init=WSAStartup(0x202,wsa);
    if(init){report(NO_BT,init);return 1;}
    int failures=0;
    for(;;){
        U64 addr=0;U32 err=0;
        int state=locate(&addr,&err);
        if(state!=READING){
            report(state,err);failures=0;WaitForSingleObject(wake,1800);continue;
        }
        if(!failures)report(READING,0);
        U64 fd=channel(addr,0,&err);
        if(fd==~0ULL)fd=channel(addr,1,&err);
        if(fd!=~0ULL){
            failures=0;
            err=session(fd);
            closesocket(fd);
        }
        if(failures<5)failures++;
        report(RETRY,err);
        WaitForSingleObject(wake,failures==1?1800:failures*2500);
    }
}
