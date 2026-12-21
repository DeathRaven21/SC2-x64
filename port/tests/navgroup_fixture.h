#pragma once
#include "navsteer_fixture.h"
namespace navgroup {
using namespace navsteer;
struct Case : Data {
    bool route,routeGrid,show,empty,repeat;
    Cell goalCell;
    Case(U i):Data(i) {
        route=Next()%3!=1;
        routeGrid=Next()%2;
        show=Next()%2;
        empty=Next()%4==2;
        repeat=Next()%3==2;
        goalCell=Next()%5==2 ? p : Point(origin.x+Next()%width,origin.z+Next()%height);
    }
};
template<class T> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        Case d(i);
        T t(d);
        std::printf("%u",i);
        t.Slots(d.useSlot);t.Snapshot();
        t.Reset();t.Snapshot();
        t.Set(d.route);t.Snapshot();
        t.Activate();t.Snapshot();
        t.ActivateRoute();t.Snapshot();
        t.Clear();t.Snapshot();
        std::puts("");
    }
    return 0;
}
} // namespace navgroup
