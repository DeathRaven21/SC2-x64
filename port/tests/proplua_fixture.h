#pragma once
#include "freshproduction_fixture.h"

namespace bounded {
using namespace freshproduction;
struct Plan : Request {
    explicit Plan() : Request(1) {
        count=1;focusArmy=0;mask=1;
        teamOptions=R"(
setup0.Civilian=nil setup0.AIPersonality=nil setup0.Human=true
options.UnitCap=100 options.PrebuiltUnits='Off' options.NoRushOption='Off'
)";
        callbacks=std::string(setupUnits)+R"(
function unit:OnCreate() actor=self end
function bound(v,...)
    assert(prop_methods.GetMassValue(actor)==v)
    assert(select('#',prop_methods.AddBoundedProp(actor,...))==0)
end
)";
    }
};
inline constexpr const char* records=R"(
RegisterPropBlueprint{
 BlueprintId='rock',Source='/rocks/rock_prop.bp',ScriptModule='/class.lua',
 Categories={'LAND'},SizeX=1,SizeY=1,SizeZ=1,
 Defense={Health=10,MaxHealth=10},Economy={MassValue=20},
 Footprint={SizeX=1,SizeZ=1,OccupancyCaps=1},
}
)";
inline constexpr const char* expired=R"(
assert(not pcall(prop_methods.GetMassValue,actor))
assert(not pcall(prop_methods.AddBoundedProp,actor,3))
)";
inline constexpr const char* priorities[]={
    "",",nil",",false",",true",",0",",-1",",2",",2.25",",-2.25",",3.5",",-3.5",
    ",'2.75'",",'unranked'",",20",",20",",5",",1.01",",0.1",",-0.75"
};
struct Cases {
    template<class Driver> static void Run(Driver& driver,U count) {
        using armycreate::Show;
        for (U i=0;i<count;++i) {
            float pose[7]={1,0,0,0,float(24+i%60*3),0,float(20+(i/60)%60*3)};
            auto tick=i/37;
            auto mass=float((i*7)%89)*.25f;
            const char* priority=priorities[(i*17+i/11)%std::size(priorities)];
            char text[100];
            std::snprintf(text,sizeof text,"bound(%.2f%s)",mass,priority);
            driver.Add(pose,tick,mass,text);
            auto n=driver.Size();
            Verify(n && n<=1000);
            Show(n); Show(driver.Destroyed());
            driver.Row(0);
            if (i<7 || i%199==0 || i+1==count) {
                for (U j=0;j<n;++j) driver.Row(j);
            }
            if (i==8 || i==117 || i==882 || i==1084) {
                unsigned slot=i==8 ? driver.Last():unsigned(17*i)%n;
                driver.Remove(slot);
                Verify(driver.Size()+1==n);
                for (U j=0;j+1<n;++j) driver.Row(j);
                if (i==8) driver.Expired();
            }
            std::putchar('\n');
        }
    }
};
} // namespace bounded
