#pragma once

// SC2_CA_U01, seed 73531. Unit 1048578 is moving at tick 170 and
// projectile 268435582 crosses its path on the next simulation beat.
// The horizontal poses come from the open-path steering test. Heights
// come from the two campaign samples at tick 171.
namespace u01shot {
constexpr float movingX=576.654846f,movingZ=451.887726f,movingY=110.015076f;
constexpr float loadedX=576.743774f,loadedZ=452.174225f,loadedY=110.014755f;

template<class Box>
struct Sweep {
    using Vec=decltype(Box::center);
    Box shape{};
    Vec offset{0,.725f,0},start,end;
    Sweep(float x,float y,float z) {
        shape.center={x,y+.725f,z};
        shape.axis[0]={-.955062866f,0,.296403468f};
        shape.axis[1]={0,1,0};
        shape.axis[2]={-.296403468f,0,-.955062866f};
        shape.extent={.4f,.725f,.4f};
        const Vec from{575.888977f,110.75219f,452.078064f};
        const Vec speed{25.9621449f,-.52310431f,-14.9633675f};
        const Vec gravity{0,-4.9f,0};
        const Vec to=from+(speed+gravity*.1f+speed)*.05f;
        const Vec margin=(to-from)*.1f;
        start=from-margin;
        end=to+margin;
    }
};
} // namespace u01shot
