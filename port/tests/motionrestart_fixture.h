#pragma once
#include "entityser_fixture.h"
#include "u01_shot.h"
#include "i02_shot.h"

namespace motionrestart {
using namespace entityser;
struct State {
    float x,z,w,y,vx,vz,speed,fx,fz;
};

// Position, quaternion (w,y), motion displacement, navigation speed and
// desired direction for the eight robots at ticks 4000 and 4100. The two
// groups came from a stock launch and the first reload respectively.
constexpr State samples[]{
    {660.366211f,340.937225f,0.00785195269f,-0.999969184f,-0.00496416166f,-0.316080749f,3.16119719f,0.0240547825f,-0.999710679f},
    {655.093567f,343.653809f,0.141023874f,0.990006208f,0.0830775872f,-0.285690695f,2.97524905f,0.290994585f,-0.956724703f},
    {653.213013f,345.487091f,0.120963529f,0.992656946f,0.093511112f,-0.377990246f,3.89385343f,0.214459047f,-0.976733029f},
    {656.845276f,341.042908f,0.0991572738f,0.995071769f,0.0629046485f,-0.312498927f,3.18767285f,0.174472243f,-0.984662116f},
    {652.148438f,341.621338f,0.197064012f,0.980390608f,0.16078642f,-0.383795589f,4.16114521f,0.339637429f,-0.940556407f},
    {658.139954f,344.937134f,0.116571575f,0.993182302f,0.0781933591f,-0.328512341f,3.3769002f,0.337024093f,-0.941496015f},
    {660.48468f,343.564301f,0.0230868366f,0.999733448f,0.0151031641f,-0.326833129f,3.27181888f,0.142306849f,-0.989822626f},
    {658.000244f,347.458008f,0.0844636485f,0.996426582f,0.0488314666f,-0.285965323f,2.90104604f,0.19379729f,-0.98104167f},
    {659.101013f,343.328949f,0.775045991f,0.63190484f,0.293853194f,0.0604177602f,3.f,0.979510605f,0.201392531f},
    {662.965088f,348.721436f,0.881258726f,0.472634196f,0.226502344f,0.143772438f,3.f,0.833025992f,0.553233802f},
    {659.744812f,349.102783f,0.644873977f,0.764288902f,0.305453986f,-0.0471869335f,3.f,0.985740066f,-0.168275133f},
    {664.27948f,347.153717f,0.926129997f,0.377204508f,0.266197473f,0.144974485f,3.f,0.698680818f,0.715433538f},
    {661.47583f,344.531219f,0.82510525f,0.564979017f,0.279700309f,0.108479224f,3.f,0.932334363f,0.361597389f},
    {663.034973f,350.696259f,0.764051139f,0.645155668f,0.295801014f,0.182929963f,3.f,0.985863864f,0.167548329f},
    {665.065552f,349.347473f,0.923664987f,0.383201033f,0.225950986f,0.215477422f,3.f,0.707898736f,0.706313908f},
    {657.664001f,348.432343f,0.689267933f,0.724506557f,0.289895535f,-0.0182414614f,3.f,0.998758256f,-0.049819503f},
};
inline U Bits(float value) {
    U word;
    std::memcpy(&word,&value,sizeof(word));
    return word;
}
inline void Show(U value) { std::printf(" %x",value); }
// The first two graphs contain all eight units. The archive reads them
// in entity database order, while the command uses ascending entity IDs.
constexpr U ids[]{0x100021,0x100019,0x100027,0x100010,0x10000c,0x100028,0x100013,0x100022};
constexpr U commandOrder[]{4,3,6,1,0,7,2,5};
constexpr U registrationOrder[][8]{{6,1,7,5,3,4,2,0},{3,6,1,2,5,7,4,0}};
constexpr float targets[][2]{
    {661.383728f,328.342957f},{658.082764f,332.031189f},{654.588074f,332.224823f},{657.889099f,328.53656f},
    {654.39447f,328.730194f},{665.072021f,331.643951f},{664.878418f,328.149323f},{661.577393f,331.837585f}
};
// Position of the loaded agents after the first 0.1 s navigation tick,
// also observed in the complete stock session on both checkpoints.
constexpr float firstStep[][2]{
    {660.363647f,340.83725f},{655.125671f,343.559113f},{653.243042f,345.391693f},{656.870178f,340.946075f},
    {652.195129f,341.532898f},{658.162109f,344.83963f},{660.487366f,343.464325f},{658.016663f,347.359375f},
    {659.101013f,343.328949f},{662.945679f,348.703339f},{659.751892f,349.105072f},{664.329346f,347.094269f},
    {661.47583f,344.531219f},{663.03894f,350.808655f},{665.069946f,349.348785f},{657.656921f,348.430054f}
};
inline U Count(U i) { return i<2 ? 8 : 1; }
inline U Entry(U i,U j) { return i<2 ? registrationOrder[i][j] : 0; }
inline U Index(U i,U j) { return i<2 ? 8*i+j : i+14; }

// Campaign checkpoints follow the two eight-unit groups. Keep the
// generated samples that follow these two checkpoints in their old order.
constexpr U primeTarget=16,unsafeLanding=17;
inline U Variant(U index) { return index>unsafeLanding ? index-2 : index; }

// Feed the archived unit's actual first step to the segment query. Test
// both sampled terrain heights so the hit depends on horizontal motion.
template<class Intersect> void VerifyShot(float x,float z,Intersect intersect) {
    Check(Bits(x)==Bits(u01shot::loadedX) && Bits(z)==Bits(u01shot::loadedZ));
    for (float y:{u01shot::movingY,u01shot::loadedY}) {
        Check(intersect(u01shot::movingX,y,u01shot::movingZ));
        Check(!intersect(x,y,z));
    }
}

template<class Intersect> void VerifyLanding(float x,float z,bool next,Intersect intersect) {
    if (next) {
        Check(Bits(x)==Bits(i02shot::nextX) && Bits(z)==Bits(i02shot::nextZ));
        Check(intersect(x,z,true,i02shot::hit173));
    } else {
        Check(Bits(x)==Bits(i02shot::loadedX) && Bits(z)==Bits(i02shot::loadedZ));
        Check(intersect(i02shot::movingX,i02shot::movingZ,false,i02shot::hit172));
        Check(!intersect(x,z,false,nullptr));
    }
}

// Single-unit cases vary Y, previous motion, and whether a live agent
// existed when saving. Every case uses the complete Unit pointer reader.
struct Sample : State {
    float vy=0,previous[3]{};
    bool killed=false,active=false;
    U id;
    float goalX=660,goalZ=335,goalY=20,height=20;
    explicit Sample(U index) : State(samples[Variant(index)%16]) {
        if (index==primeTarget) {
            id=1048578;
            active=true;
            x=576.773438f;height=110.014603f;z=452.269745f;
            w=.149894327f;y=-.988701999f;
            vx=-.118560664f;vz=-.382025361f;
            speed=4.f;fx=-.296403468f;fz=-.955062866f;
            goalX=572.5f;goalY=110.f;goalZ=438.5f;
            return;
        }
        if (index==unsafeLanding) {
            id=1048657;
            active=true;
            x=508.153046f;height=82.6171875f;z=690.845398f;
            w=.996576548f;y=.0826753676f;
            vx=.0477875546f;vz=.286035597f;
            speed=2.9f;fx=.164784685f;fz=.986329615f;
            goalX=511.5f;goalY=82.6171875f;goalZ=710.5f;
            return;
        }
        U i=Variant(index);
        active=(i&8)==0;
        id=ids[i%8];
        if (!active) { goalX=665;goalZ=353; }
        if (i>=16) {
            vy=Scalar(i);
            previous[0]=Scalar(i+1);
            previous[1]=Scalar(i+2);
            previous[2]=Scalar(i+3);
            killed=i&32;
        }
    }
};
} // namespace motionrestart
