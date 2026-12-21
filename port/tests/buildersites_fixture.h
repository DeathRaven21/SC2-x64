#pragma once
#include "aniresource_fixture.h"
#include "buildoccupancy_fixture.h"
#include <algorithm>
#include <memory>

namespace buildersites {
using anires::Check;
using anires::U;
using placement::Pos;
using placement::Vector3;

inline void Show(U x) { std::printf("%x ",x); }
inline void ShowSite(Pos pos,U selected) {
    Show(selected);
    Show(std::uint16_t(pos.x));
    Show(std::uint16_t(pos.z));
}
inline void ShowPointer(std::string text,const void* target) {
    if (!target) {
        Check(text=="NULL");
    } else {
        const std::string prefix="[RUnitBlueprint at 0x";
        Check(text.compare(0,prefix.size(),prefix)==0);
        char* end;
        Check(std::strtoull(text.c_str()+prefix.size(),&end,16)==reinterpret_cast<std::uintptr_t>(target));
        Check(std::string(end)=="]");
        text=prefix+"<address>]";
    }
    std::printf("%s ",text.c_str());
}

template<class Test> void Fill(Test& driver,U i) {
    anires::sequence=i;
    driver.Clear();
    occupancy::Query s(i);
    if (i%8==0) {
        std::fill(std::begin(s.heights),std::end(s.heights),256);
        s.active=false;
        s.start={6,0,6};
        s.primary={1,1,15,0,0,-50,50};
    }
    driver.Begin(s);
    driver.Nearest(s.start);
    if (i%8==0) {
        driver.Set({6,6},1);
        driver.Set({5,5},1);
        driver.Nearest(s.start);
        driver.Clear();
    }
    for (U j=0;j<(i*17)%44;++j) {
        Pos pos{std::int16_t(s.Next()%13),std::int16_t(s.Next()%13)};
        driver.Set(pos,1+s.Next()%2);
        if (j%4==2) driver.Set(pos,1+s.Next()%2);
        if (j%5==0) {
            driver.Remove(pos);
            driver.Remove(pos);
        }
    }
    driver.Nearest(s.start);
    driver.Nearest({float(s.Next()%17),1,float(s.Next()%17)});
    driver.Block();
    driver.Nearest(s.start);
    driver.Dump();
    // Include signed inputs and colliding keys without querying out-of-map heights.
    driver.Clear();
    for (U j=0;j<i%23;++j) {
        Pos pos{std::int16_t(s.Next()),std::int16_t(s.Next())};
        driver.Set(pos,s.Next()%2);
        if (j%3==2) driver.Remove(pos);
    }
    if (i%3) {
        driver.Set({3,4},0);
        driver.Set({2,10004},1);
        driver.Set({-1,0},1);
    }
    driver.Dump();
    driver.Pointer(i%3!=0);
}
} // namespace buildersites
