#pragma once
#include "animcontrol_fixture.h"

namespace uifeedback {
using U=std::uint32_t;
using floats::Bits;
using scmtest::Check;
inline void Emit(U x) { std::printf("%x,",x); }
inline void Expired(U id) { std::printf("-%x,",id); }
inline constexpr const char* script=R"(
    local loads=0
    function import(name)
        assert(name=='/lua/ui/game/commandresources.lua')
        loads=loads+1
        if kind==1 then return {commandTextureParams={ren_CommandFeedbackTechnique='TestMarker'}} end
        if kind==2 then return {commandTextureParams={}} end
        return {}
    end
    local add=AddCommandFeedbackBlip
    assert(add(false,.25)==nil)
    local plain=add({Position={x,1,z},MeshName='unit.scm',TextureName='image.dds',
                    BlueprintId='unused',AnimName='ignored',UniformScale=scale},.5)
    local animated=add({Position={z,2,x},MeshName='',TextureName='',BlueprintId='prop',
                        AnimName='clip.sca',UniformScale=scale},.25)
    local stay=add({Position={x,3,z},BlueprintId='prop',AnimName=''},0)
    local manual=add({Position={x,4,x},BlueprintId='prop'},-1)
    local defaults=add({Position={z,5,z},MeshName='unit.scm',TextureName='image.dds'},.5)
    assert(plain==base+1 and animated==base+2 and stay==base+3 and manual==base+4 and defaults==base+5)
    assert(AddCommandFeedback('badge.dds',scale,12345.75,x,3,z,1.5,0.875,.5)==6)
    assert(AddCommandFeedback('badge.dds',0.5,-1,z,0,x,turn,-1,1)==7)
    assert(loads==1)
    RemoveCommandFeedback()
    RemoveCommandFeedback(nil)
)";

template<class Test> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):256;
    Test::Setup();
    for (U k=0;k<n;++k) {
        scmtest::trial=k;
        animtest::Generate(k);
        Test d(k);
        d.Run("assert(AddCommandFeedbackBlip({},.5)==nil and AddCommandFeedback('badge.dds',1,123,0,0,0)==0)");
        d.Begin(k*7919u+12,0.25f*float(1+k%6));
        char init[150];
        std::snprintf(init,sizeof init,"x=%d;z=%d;scale=%d/16;base=0;kind=%u;turn=%d/32",
                      int(k%93)-50,int(k%97)+4,int(k%24)+1,k%3,int(k%75)-12);
        d.Run(init);
        d.Run(script);
        d.Show();
        d.Step(.25f);
        d.Show();
        d.Run("RemoveCommandFeedback(base+4.875);RemoveCommandFeedback(base+4)");
        if (k&1) d.Run("RemoveCommandFeedback(base+1)");
        d.Step(.25f);
        d.Show();
        d.Step(.125f);
        d.Show();
        d.Step(1);
        d.Run("RemoveCommandFeedback(base+3)");
        d.Show();
        std::puts("");
    }
    Test::Done();
    return 0;
}
} // namespace uifeedback
