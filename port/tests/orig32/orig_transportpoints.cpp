#include "bvser.h"
#include "vector_unwind.h"
#include "../transportpoints_fixture.h"

namespace transportpoints {
struct Points {
    U unused=0,first=0,end=0,limit=0;
    U Size() const { return (end-first)/20; }
    void Dump() const {
        Check(Size()<=20);
        Print(Size());
        for (U p=first;p!=end;p+=20) Print(*reinterpret_cast<const Item*>(p));
    }
    void Release() {
        Call(0x6a9f40,{0,0,0,0,P(this)});
        Check(!first && !end && !limit);
    }
};

struct Original {
    static void Setup() {
        vector32::Cleanup(0x6a9d30,{0x6a9dc5});
        vector32::Cleanup(0x6aaa80,{0x6aab6c});
        vector32::Cleanup(0x6aac40,{0x6aaddf,0x6aadeb});
        vector32::LengthError(0x6aaf70);
    }
    static void Exercise(const Sample& d) {
        Points a,b;
        U src=P(d.points.data()),count=d.size;
        Check(Call(0x6a9ee0,{0,0,0,0,d.capacity,P(&a)})&255);
        Check(a.first==a.end && a.limit-a.first==d.capacity*20);
        a.end=Call(0x6ac590,{0,0,0,0,0,src+20*count},{src,a.first});
        Check(a.Size()==count);
        U it=0;
        Check(Call(0x6a9e30,{0,0,0,0,0,P(&a)},{P(&it),a.first+d.index*20,P(&d.points[12])})==P(&it));
        Check(it==a.first+d.index*20);
        a.Dump();
        Check(Call(0x6a9d30,{},{P(&b),P(&a)})==P(&b));
        b.Dump();
        Call(0x6aac40,{},{P(&a),a.first+d.index*20,d.extra,P(&d.points[13])});
        a.Dump();
        Call(0x6aaa80,{0,P(&a)},{32});
        Check(a.limit==a.first+32*20);
        a.Dump();
        Call(0x6ad0c0,{P(&a),0,P(&b)});
        Check(Call(0x6ac560,{0,0,0,0,0,src+a.Size()*20},{src,a.first})==a.end);
        a.Dump();
        Call(0x6ae8e0,{0,P(&d.points[15]),b.first,0,b.end});
        b.Dump();
        Call(0x6a86f0,{0,0,0,0,P(&a)});
        Check(a.end==a.first);
        Call(0x6a86f0,{0,0,0,0,P(&a)});
        a.Release();
        b.Release();
        U tmp=Call(0x6ab010,{0,count});
        Call(0x6aaa20,{tmp});
        U data[12]{},v[]{0,P(data),P(data)+count*4,P(data)+sizeof data};
        Call(0x6ad800,{},{P(v)});
        Check(v[2]==v[1] && v[3]==P(data)+sizeof data);
    }
};
} // namespace transportpoints
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return transportpoints::Run<transportpoints::Original>(argc,argv);
}