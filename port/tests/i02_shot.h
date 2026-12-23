#pragma once

// SC2_CA_I02, seed 73531. Projectile 268435712 targets 1048657 (uil0103)
// in the opening of Unsafe Landing. The first health difference at tick 173
// comes from this 25-point hit. The projectile at tick 171
// is identical in the uninterrupted and restored sessions.
namespace i02shot {
constexpr float movingX=508.201202f,movingZ=691.131348f;
constexpr float loadedX=508.169647f,loadedZ=690.944031f;
constexpr float nextX=508.203003f,nextZ=691.141235f;

constexpr float hit172[]{508.307526f,83.6288223f,691.519104f};
constexpr float hit173[]{508.299286f,83.626358f,691.53064f};

template<class Box>
struct Sweep {
    using Vec=decltype(Box::center);
    Box shape{};
    Vec offset{0,1,0},start,end;
    Sweep(float x,float z,bool next) {
        // Both paths had the same facing on the first step. The second
        // sample uses the next frame of the loaded unit's collision box.
        float axisX=next ? .166764542f : .166019797f;
        float axisZ=next ? .985996723f : .986122429f;
        shape.center={x,83.6171875f,z};
        shape.axis[0]={axisZ,0,-axisX};
        shape.axis[1]={0,1,0};
        shape.axis[2]={axisX,0,axisZ};
        shape.extent={.55f,1,.4f};
        Vec from{505.861572f,83.5775681f,694.929871f};
        Vec speed{23.2892723f,.732981205f,-32.475769f};
        for (int step=0;step<=(next ? 1 : 0);++step) {
            const Vec velocity=speed+Vec{0,-4.9f,0}*.1f;
            const Vec to=from+(velocity+speed)*.05f;
            const Vec margin=(to-from)*.1f;
            start=from-margin;
            end=to+margin;
            from=to;
            speed=velocity;
        }
    }
};
} // namespace i02shot
