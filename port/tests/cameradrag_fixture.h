#pragma once
#include "maui_host.h"

namespace mauitest {
struct DragPlan {
    U n;
    bool absolute,second,freeCamera,autoReset;
    int startX,startY;
    float left,top,width,height;
    explicit DragPlan(U i) : n(i),absolute(i&1),second(i&2),freeCamera(i&4),autoReset(i&8),
        startX(int(i*7%1637)-500),startY(int(i*23%1200)-300),
        left(float(int(i%89)-32)+.875f),top(-.125f-float(i%33)),
        width(501.125f+float(i%83)),height(305.5f+float(i%73)) {
        if (i%5==0) { startX=700;startY=480; }
        if (i%5==1) { startX=-100;startY=-70; }
        if (i%5==2) { startX=-101;startY=-70; }
    }
    float X(U phase) const { return float(int((n+13*phase)%337)-49)+.875f; }
    float Y(U phase) const { return float(int((3*n+7*phase)%243)-3)+.125f; }
    const char* Name() const { return n&2?"WorldCamera":"Camera-With-A-Long-Name"; }
};
inline void Window(U head,int* p) {
    std::printf(" w%u",head);
    p[0]=head?-1800:-100;p[1]=head?905:-70;p[2]=head?-500:700;p[3]=head?2100:480;
}
inline void Scroll(float x,float y,bool keyboard) {
    std::printf(" s%x,%x,%d",Bits(x),Bits(y),int(keyboard));
}
inline void Pointer(int x,int y) { std::printf(" p%d,%d",x,y); }
inline void ShowPointer(bool active,int dx,int dy,int cx,int cy,bool dirty,bool visible,bool reset) {
    std::printf(" a%d:%d,%d/%d,%d/%d%d%d",int(active),dx,dy,cx,cy,int(dirty),int(visible),int(reset));
}
inline void Focus(float x,float y,float z,float fx,float fy) {
    std::printf(" f%x,%x,%x/%x,%x",Bits(x),Bits(y),Bits(z),Bits(fx),Bits(fy));
}
inline bool Hit(float x,float y) {
    std::printf(" h%x,%x",Bits(x),Bits(y));
    return x>0 && x<=203 && y>=7;
}
template<class Host> int DragCases(int argc,char** argv) {
    Host host;
    U n=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        DragPlan p(i);
        host.Begin(p);
        host.Show();
        for (U j=1;j<=5;++j) {
            host.Step(int(i*19%153)-int(j*20),int(i*31%71)-int(j*15),j==2);
            if (j%2 || j==4) host.Move(p.X(j),p.Y(j));
            host.Show();
        }
        host.End(i/8%3);
        host.Show();
        host.Mini(p);
        for (U j=1;j<=6;++j) {
            U mask=(i+j*3)%16;
            host.FocusAt(p.X(j),p.Y(j),mask,j);
        }
        host.Close(i/5%3);
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
