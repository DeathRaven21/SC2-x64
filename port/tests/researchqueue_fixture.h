#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace researchqueue {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x ",x); }
inline void Event(U observer,U status,U count,U type,bool dirty) {
    Show((observer<<24)|(status<<20)|(type<<16)|(U(dirty)<<15)|count);
}

template<class Driver> int Cases(int n) {
    U seed=0xe84d7b2u;
    auto next=[&] { seed=1664525*seed+1013904223;return seed>>8; };
    for (int i=0;i<n;++i) {
        Driver d;
        Show(i);
        if (!i) {
            for (U j=0;j<502;++j) d.Issue(0,~0u,j,false);
            d.Issue(0,0x02000000,1,false);
            Check(d.Count()==501);
            d.Issue(0,0x02000001,2,true);
            Check(d.Count()==1);
        }
        d.Status();
        d.Clear();
        d.Pop();
        Show(d.RemoveAt(0));
        d.Cancel();
        d.Issue(1,~0u,5,true);
        d.Issue(1,0x05000003,6,false);
        d.Submit(0xff,0xff000001,false);
        d.Submit(0x11,0x10000001,true);
        d.Submit(0x10,0x10000001,false);
        d.Submit(0x10,0x10000001,true);
        d.Submit(0x10,0x10000002,i%2);
        Check(d.Count()==U(2-i%2));
        d.RotateFront();
        Show(d.RotateAt(0));
        U id=0x30000100;
        d.Create(id);
        d.Append(id);
        d.Insert(id,0);
        d.Slice();
        d.Status();
        Show(d.RotateAt(d.Count()-1)); // A duplicate moves its first match.
        Show(d.Rotate(id));
        d.Clear();
        Show(d.Remove(id));
        Show(d.Rotate(id));
        for (U j=0;j<48;++j) {
            U count=d.Count();
            U slot=next()%(count+2);
            U command=count ? d.Id(next()%count):id;
            switch (next()%13) {
            case 0: case 1: case 2:d.Issue(0,~0u,next(),false);break;
            case 3:d.Issue(0,++id,next(),true);break;
            case 4:d.Create(++id);d.Insert(id,-1-int(slot%(count+1)));break;
            case 5:d.Create(++id);d.Append(id);break;
            case 6:d.Pop();break;
            case 7:Show(d.RemoveAt(slot));break;
            case 8:Show(d.RotateAt(slot));break;
            case 9:Show(d.Rotate(command));break;
            case 10:d.RotateFront();break;
            case 11:d.Cancel();break;
            default:Show(d.Remove(command));break;
            }
            if (!(j%6)) d.Status();
        }
        d.Status();
        d.Clear();
        d.Status();
        d.End();
        std::puts("");
    }
    return 0;
}
} // namespace researchqueue
