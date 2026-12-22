#pragma once
#include "camerafocus_fixture.h"

namespace camfocus {
template<class Test>
void Coordinates(Test& d,const Trial& t) {
    d.Start(t);
    for (auto* text:{"FastInSlowOut","SLOWINOUT","linear","fastinslowout",
                     "SlowInOut","no match for this one","Linear",""}) d.Mode(text);
    for (bool elevated:{false,true}) {
        d.Hit(404,306,elevated);
        d.Hit(t.point.x*3,t.point.z*2,elevated);
        d.Hit(-200,1300,elevated);
    }
    for (bool mode:{true,true,false,false,true,false}) {
        d.Absolute(mode);
        d.Target();
    }
}
} // namespace camfocus
