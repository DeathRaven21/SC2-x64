#pragma once
#include "maui_host.h"

namespace mauitest {
constexpr unsigned viewCount=9;
inline void PrintItem(U i,int head,int priority) {
    std::printf(" %u:%d:%d",i,head,priority);
}
inline void PrintDraw(U head,int row,int col,bool snap,U count) {
    std::printf(" H%u,%d,%d,%d[%u]",head,row,col,snap,count);
}
inline void PrintCapture(int row,int col,bool preview,bool snap,U n) {
    std::printf(" C%d,%d,%d,%d,%u",row,col,preview,snap,n);
}
inline void PrintFrame(int tick,U fraction,U displayed,U seconds,U started,U completed,
                       U time,U rate,U units,bool snap,U sequence) {
    std::printf(" T%d,%08x,%08x,%08x,%u,%u,%08x,%08x,%u,%d,%u",
        tick,fraction,displayed,seconds,started,completed,time,rate,units,snap,sequence);
}
template<class Host> int ViewportCases(int argc,char** argv) {
    Host h;
    h.Run(frameSetup);
    h.Open(1);
    h.Run("window={} function window:OnHide(h) emit(h and 'h' or 'v') return veto end");
    h.Begin();
    U n=argc>1?std::atoi(argv[1]):512,state=0xa00580;
    auto next=[&] { state=state*1664525+1013904223;return state>>12; };
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        h.Run(i&1?"result='' veto=true":"result='' veto=false");
        h.Hide(bool(i&2),int(i%3),int(i%7)-3);
        h.Hide(bool(i&4),int(i%2),int(i%4)-1);
        h.Report();
        U size=i%11;
        if (size>viewCount) size=viewCount;
        for (U j=0;j<size;++j) {
            U id=next()%viewCount;
            int head=int(next()%4)-1,priority=int(next()%5)-2;
            h.Add(id,head,priority);
            if (j%3==2) h.Add(id,head+1,priority);
            if (j%4==3) h.Remove(next()%viewCount);
        }
        if (!(i%11)) for (U j=0;j<viewCount;++j) h.Remove(j);
        h.Report();
        h.Configure(i);
        h.UpdateTime(int(i)-133,float(next()%67)*.015625f,
                     i%19?float(next()%107)*.003125f:0.f);
        h.Show();
        if (i%7==3) h.Show();
        h.Report();
        std::printf(" %s\n",h.Result().c_str());
    }
    h.Finish();
    h.End();
    return 0;
}
} // namespace mauitest
