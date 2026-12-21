#pragma once
#include "manip_probe.h"

namespace maniptest {
inline constexpr auto setup=R"lua(
local r=({'ENERGY','MASS','RESEARCH'})[1+k%3]
local bone=k%2==0 and 'joint_2' or 2
if k%7==0 then
    manip=CreateStorageManip(unit,bone,r)
elseif k%7==1 then
    manip=CreateStorageManip(unit,bone,r,-.5,0,1.75)
elseif k%7==2 then
    manip=CreateStorageManip(unit,bone,r,.125,.25,.5,1,2)
else
    manip=CreateStorageManip(unit,bone,r,-.5,.375,1,(k%13-6)/8,3,-1.5)
end
assert(getmetatable(manip)==moho.StorageManipulator)
result='ok'
)lua";
inline float Value(U i) { return float(int((i*397)%991)-491)*.0625f; }
struct Sample {
    unsigned long long capacity[3]{};
    float stored[3]{};
    bool building,missing;
    explicit Sample(U k,U j) {
        building=j<3 || j==12;
        missing=j==6 || j==13;
        for (U i=0;i<3;++i) {
            capacity[i]=((k+i*7)%39)+1;
            if (j==5) capacity[i]=0;
            if (j==14) capacity[i]=~0ull-9;
            if (j==15) capacity[i]=(1ull<<44)+1234567;
            stored[i]=j==10 ? float(capacity[i]):Value(k+73*i+7*j);
        }
    }
};
} // namespace maniptest
