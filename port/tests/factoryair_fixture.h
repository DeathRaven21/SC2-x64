#pragma once
#include "factorymove_fixture.h"

namespace factoryair {
using namespace factorymove;
struct Flight : Scenario {
    bool winged=(index&1)!=0;
    float cruise=4.f+float(index%6),low=1.f,maxTurn=1.5f;
    float startTurn=1.5f,bankFactor=.5f,lift=5.f;
    float gain[8]{1,1,1,1,3,3,3,3};
    bool forward=false;
    float combatTurn=1,tight=1,hoverHeight=0,groundOffset=0;
    // XYZ bounds, density and falling density, three principal moments,
    // then local collision offset, in REntityBlueprint order.
    float hull[11]{2,3,4,1,1,1,1,1,0,0,0};
    Flight() {
        type=2;
        if (supplied) {
            winged=Number()!=0;forward=Number()!=0;
            cruise=Number();low=Number();maxTurn=Number();startTurn=Number();
            bankFactor=Number();lift=Number();combatTurn=Number();tight=Number();hoverHeight=Number();
            for (auto& k:gain) k=Number();
            elevation=Number();groundOffset=Number();wobble=Number();wobbleSpeed=Number();
            for (auto& field:hull) field=Number();
            Check(hull[0]>0 && hull[1]>0 && hull[2]>0 && hull[3]>0 && elevation>0);
            return;
        }
        elevation=4.f+float(index%5);
        speed=cruise;
        if (index%3==2) startTurn=2.f;
    }
};
} // namespace factoryair