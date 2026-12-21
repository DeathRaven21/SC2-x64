#pragma once
#include "float_fixture.h"

namespace luavectors {
inline void Check(bool condition) { if (!condition) std::abort(); }
inline void Metadata(const char* name,const char* group,const char* help) {
    std::printf("%s|%s|%s\n",name,group,help);
}

enum Shape { XY,XYZ,WXYZ,Point,Rect,RectInt };

template<class VM>
int Run(int count) {
    VM vm;
    vm.Run(R"(
do
local a,b=Vector2(1,'2.5'),Vector(3,4,5)
local m=getmetatable(a)
assert(m==getmetatable(b) and m==__factory_objects[2])
assert(a.x==1 and a.y==2.5 and a.z==nil)
assert(rawget(a,'x')==nil and b.z==5)
a.z=9
b.y=-10
b.x=nil
assert(a[3]==9 and b[2]==-10 and rawget(b,1)==nil)
m.__newindex(b,'x',3,4)
assert(b.x==4 and m.__index(b,'x\000rest')==4)
local function rejects(fn,why,...)
    local ok,msg=pcall(fn,...)
    assert(not ok and string.find(msg,why,1,true))
end
for _,fn in ipairs({m.__index,m.__newindex}) do
    rejects(fn,'Vector expected',true,'x',7)
    for _,key in ipairs({'','xy','X','w','zz',1,false,{}}) do
        rejects(fn,"'x', 'y', or 'z' expected",a,key,7)
    end
end
end
local defaultMeta=getmetatable({})
assert(getmetatable(PointVector())==defaultMeta and getmetatable(Rect())==defaultMeta)
local saved=defaultMeta.__newindex
rawset(defaultMeta,'__newindex',function() error('raw assignment expected') end)
local test=Rect(1,2,3,4)
local test2=PointVector(1,2,3,4,5,6)
rawset(defaultMeta,'__newindex',saved)
assert(test.y0==2 and test2.vy==5)
partial=setmetatable({'-2.25',false,{},[4]='12',px='7.25',vy='bad',x0='-2.99',y1='1.75'},{
    __index=function() error('raw access expected') end})
a=Vector2(nil,42,7)
b=Vector('bad',true)
p=PointVector(1,'2',3,4,5,6,7)
r=Rect(-0.9,12.5,'17',nil)
)");
    for (auto kind:{XY,XYZ,WXYZ,Point,Rect,RectInt}) vm.Print("partial",kind);
    vm.Print("a",XY);
    vm.Print("b",XYZ);
    vm.Print("p",Point);
    vm.Print("r",Rect);
    vm.Print("r",RectInt);
    std::puts("");
    {
        VM second;
        second.Run("assert(__factory_objects==nil) local v=Vector(1,2,3) assert(v.y==2)");
    }
    floats::Random rand{0x504540};
    for (int i=0;i<count;++i) {
        float v[6];
        int r[4];
        for (float& x:v) x=(i&1) ? rand.Finite() : rand.Value();
        for (int& x:r) x=int(rand.Next());
        if (i==0) {
            v[0]=floats::FromBits(0x7f800001);
            v[1]=floats::FromBits(0xff800000);
            v[2]=-0.f;
            v[3]=0x1.000002p31f;
        }
        vm.Set("q",WXYZ,v);
        vm.Set("v2",XY,v);
        vm.Set("v3",XYZ,v);
        vm.Set("point",Point,v);
        vm.Set("rf",Rect,v);
        vm.Set("ri",RectInt,r);
        vm.Run(R"(
assert(getmetatable(q)==getmetatable(v3) and getmetatable(q)==getmetatable(v2))
assert(#v2==2 and #v3==3 and #q==4 and #point==0 and #rf==0 and #ri==0)
a=Vector2(v2.y,v2.x)
b=Vector(q.x,q[4],v3.z)
p=PointVector(point.vx,point.vy,point.vz,point.px,point.py,point.pz)
r=Rect(rf.x1,rf.y1,rf.x0,rf.y0)
)");
        vm.Print("q",WXYZ);
        vm.Print("a",XY);
        vm.Print("b",XYZ);
        vm.Print("p",Point);
        vm.Print("r",Rect);
        vm.Print("r",RectInt);
        vm.Print("ri",Rect);
        vm.Print("ri",RectInt);
        std::puts("");
    }
    return 0;
}
} // namespace luavectors
