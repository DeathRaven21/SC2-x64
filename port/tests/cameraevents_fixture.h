#pragma once
#include "camerafocus_fixture.h"

namespace camfocus {
struct Shake {
    Vector3 origin;
    float radius,maximum,minimum,seconds;
};
struct Shot { U launcher,projectile;float timeout; };

template<class Driver> void Handoff(Driver& d,const Trial& t) {
    Shake tremors[]={{t.point,25,1,.25f,.8f},{t.Unit(1),10,.5f,0,.2f},
                     {t.Unit(2),16,t.n&1?2.f:1.f,.5f,.5f}};
    Shot events[]={{104,103,.1f},{100,105,.5f},{100,103,(t.n%4)*.125f},{100,103,2}};
    d.Enable(t.n%5!=0);
    if (t.n%11) d.Select(t.n%3 ? 3 : 1,0,true);
    d.Apply(tremors,events,t.n%13!=0);
    d.Show();
    d.Advance(.125f);
    d.Expire(3);
    d.Advance(.125f);
    d.Advance(.0625f);
    d.Advance(.0625f);
    d.Advance(.125f);
    d.Advance(.125f);
    d.Next();
    d.Show();
}
} // namespace camfocus
