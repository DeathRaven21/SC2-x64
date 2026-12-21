#pragma once
#include "navadvance_fixture.h"
namespace navroute {
using namespace navadvance;
struct Case : Frame {
    B dirs[width*height],packed[width*height*3];
    B modes,routeFlags,position,old,mask;
    Cell cell,targetCell;
    float rx,rz;
    bool motion,field,request,priority,other,add,renew;
    explicit Case(U i) : Frame(i) {
        for (auto& value:dirs) value=B(Next()&31);
        for (auto& value:packed) value=B(Next());
        state=1;direct=false;useSlot=false;hasGroup=Next()%12==1;
        modes=Next()%10;
        position=B(Next()&3);
        routeFlags=B(Next());
        old=B(Next());mask=Next()%16;
        motion=Next()%3!=0;field=Next()&1;request=Next()&1;
        priority=Next()&1;other=Next()&1;add=Next()&1;renew=Next()&1;
        origin=Point(0,0);
        cell=Point(1+Next()%(width-2),1+Next()%(height-2));
        p=cell;
        targetCell=Point(1+Next()%(width-2),1+Next()%(height-2));
        x=float(cell.x)+.125f;z=float(cell.z)+.375f;
        goal[0]=float(targetCell.x)+.125f;goal[1]=float(targetCell.z)+.875f;
        rx=motion?x+delta:goal[0];rz=motion?z+initial:goal[1];
        if (i%7==0) {rx+=35;rz-=15;}
        if (i%11==0) {rx=x;rz=z;}
        if (i%13==0) for(auto& value:dirs)value&=15;
        if (i%4==2) dirs[cell.z*width+cell.x]|=0x80;
        if (i%5==3) for(auto& value:cost)value&=1;
    }
    bool First() const { return modes<4 || modes==9; }
    bool Second() const { return modes>=4 || modes==2; }
    bool Directions(unsigned k) const { return k==2 || (k==1 ? modes!=5 : modes!=0); }
};
template<class T> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):8192;
    for (U i=0;i<count;++i) {
        Case d(i);
        T t(d);
        std::printf("%u",i);
        t.Setup(d);
        t.Advance(d);
        t.After(d);
        std::puts("");
    }
    return 0;
}
} // namespace navroute
