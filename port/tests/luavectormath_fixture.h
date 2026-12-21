#pragma once
#include "luavectors_fixture.h"

namespace luavectors {
struct Sample {
    float a[3]{},b[3]{},q[4]{1,0,0,0};
    float angle{},magnitude{},cosine{};
};

template<class VM>
int TestMath(int count) {
    VM vm;
    vm.Run(R"(
assert(MATH_Lerp()==nil and MATH_Lerp(1,2)==nil and MATH_Lerp(1,2,3,4)==nil)
assert(MATH_Lerp(1,2,3,4,5,6)==nil and MATH_Lerp('2','4','1')==-2)
assert(MATH_Lerp(2,1,5,-2,6)==0 and MATH_Lerp(6,5,1,4,8)==3)
assert(MATH_IRound(-2.5)==-2 and MATH_IRound(3.5)==4 and MATH_IRound()==0)
assert(VDist2(3,4)==5 and VDist2Sq('3',4)==25)
assert(VDist3({1,2,2},{})==3 and VLengthXZ({3,100,4})==5)
assert(VLengthSq({x=1,y=2,z=3})==0 and VLength(Vector2(3,4))==5)
assert(VMult({1,2,3}).x==0 and VSetMagnitude({1,2,3}).z==0)
assert(VCross({1,0,0},{0,1,0}).z==1 and VDiff({4},{1}).x==3)
assert(QRotate({0,0,0,1},{1,2,3}).z==3)
assert(VRotateAxisAngle({1,0,0},{0,2,0},90).z < -0.99)
local meta=getmetatable(Vector())
function evaluate()
    local s=q[4]
    angles={MATH_IRound(s),MATH_Lerp(s,a.x,b.x),MATH_Lerp(s,a.y,b.y,a.z,b.z)}
    dist3={VDist3(a,b),VDist3Sq(a,b),VDist3XZ(a,b)}
    dist2={VDist2(a.x,a.y,b.x,b.y),VDist2Sq(a.x,a.y,b.x,b.y),VDist3XZSq(a,b)}
    length3={VLength(a),VLengthSq(a),VLengthXZ(a)}
    products={VLengthXZSq(a),VDot(a,b),VPerpDot(a,b)}
    between={VAngleBetween(a,b),VAngleBetween(b,a),VAngleBetween(a,a)}
    rotate=QRotate(q,a)
    cross=VCross(a,b)
    diff=VDiff(a,b)
    sum=VAdd(a,b)
    mult=VMult(a,q.x)
    normal=VNormal(a)
    mag=VSetMagnitude(a,q.y)
    side=VRotateX(q)
    forward=VRotateZ(q)
    up=VRotateY(q)
    axis=VRotateAxisAngle(a,b,q.z)
    assert(getmetatable(axis)==meta and getmetatable(normal)==meta and getmetatable(cross)==meta)
end
)");
    for (unsigned bits:{0u,0x80000000u,1u,0x80000001u,0x00800000u,0x80800000u,
                        0x3f7fffffu,0xbf7fffffu,0x3f800000u,0xbf800000u,
                        0x3f800001u,0xbf800001u,0x7f800000u,0xff800000u,
                        0x7fc01042u,0xffc01042u})
        vm.ArcSine(floats::FromBits(bits));
    std::puts("");
    floats::Random random{0x505de0};
    for (int i=0;i<count;++i) {
        Sample sample;
        for (float& x:sample.a) x=random.Value();
        for (float& x:sample.b) x=random.Value();
        for (float& x:sample.q) x=random.Value()/256;
        sample.angle=random.Value();
        sample.magnitude=random.Value();
        sample.cosine=random.Value()/811;
        if (i%4==3) {
            for (float& x:sample.a) x=random.Finite();
            for (float& x:sample.b) x=random.Finite();
            for (float& x:sample.q) x=random.Finite();
            sample.angle=random.Finite();
            sample.magnitude=random.Finite();
        }
        switch (i%64) {
            case 0: sample={}; break;
            case 1: sample={{1,0,0},{0,1,0},{-.5f,1,2,90},90,-3,1}; break;
            case 2: sample={{0,1,0},{0,-1,0},{1.5f,2,-3,-30},-30,0,-1}; break;
            case 3: sample={{1.e-30f,1.e-30f,-0.f},{1.e-8f,0,0},{.75f,0,0,45},0,1,.5f}; break;
            case 4: sample={{1.e19f,-2.e19f,2.f},{-1.e19f,3.e19f,4},{3.e10f,1,-1,180},.25f,2,-.5f}; break;
            case 5: sample={{1,1,1},{1,1,1},{2.5f,2,-2,57},-.75f,-4,1.0001f}; break;
            case 6: sample={{-1,-1,-1},{1,1,1},{-3.5f,1,-1,15},1.25f,1,-1.0001f}; break;
        }
        vm.ArcSine(sample.cosine);
        vm.Helpers(sample);
        vm.Set("a",XYZ,sample.a);
        vm.Set("b",XYZ,sample.b);
        vm.Set("q",WXYZ,sample.q);
        vm.Run("evaluate()");
        for (auto* name:{"angles","dist3","dist2","length3","products","between","rotate",
                         "cross","diff","sum","mult","normal","mag","side","forward","up","axis"})
            vm.Print(name,XYZ);
        std::puts("");
    }
    return 0;
}
} // namespace luavectors
