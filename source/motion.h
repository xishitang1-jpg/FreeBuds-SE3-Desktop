// Timing is in fractional milliseconds. The turntable has an independent 60 Hz clock.
enum {IN_MS=360,OUT_MS=250};
static double reveal(double ms){
    if(ms<=0)return 0;
    if(ms>=IN_MS)return 1;
    double t=ms/IN_MS,k=1-t;
    return 1-k*k*k*(1+2.5*t);
}
static double retreat(double ms){
    if(ms<=0)return 1;
    if(ms>=OUT_MS)return 0;
    double t=ms/OUT_MS;
    return 1-t*t*(2.45-1.45*t);
}
static int turnFrame(double elapsed){
    if(elapsed<=IN_MS)return 0;
    return (int)((U64)((elapsed-IN_MS+.0002)*.06)%300);
}
static double opacity(double amount){
    if(amount<=0)return 0;
    if(amount>=.74)return 1;
    double t=amount/.74;
    return t*(2-t);
}
// Schedule from a fixed origin. A late tick goes directly to the next future slot.
static double following(double base,double now,int rate){
    double dt=now-base+.0002;
    U64 k=dt>0?(U64)(dt*rate/1000.0):0;
    return base+(k+1)*(1000.0/rate);
}
