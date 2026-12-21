#pragma once
#include "lifebars_fixture.h"

namespace icons {
using U=std::uint32_t;
using floats::Print;
constexpr U palette[]={0xfac143e8,0xeff184ef,0xcb3181e1,0xb251fd33,0xeac182f3};
constexpr U armyColor[]={0xffe10854,0xacb84713,0x7f5e8801,0xdebacf04};
constexpr U width(U id) { return 13+id; }
constexpr U height(U id) { return 30-id; }
struct Sample {
    bool unit,mobile,hovered,selected,teamColors,viewer,allied,paused,stunned,hideBase,faded;
    bool overlay,pauseTexture,stunTexture;
    U flags,owner,layer;
    int tick,damage;
    float fraction,scale,blink,duration;
    gpg::Vector3 position{};
    float viewport[2]{};
    float matrix[16]{};
};

template<class Check> int Run(int argc,char** argv,Check check) {
    floats::Random rng{0x38abf1};
    auto val=[&] { return rng.Value()*.001f; };
    int n=argc>1 ? std::atoi(argv[1]) : 2048;
    for (int i=0;i<n;++i) {
        Sample t{};
        t.unit=i%11!=10;
        t.mobile=i%7!=2;
        t.hovered=i&1;
        t.selected=i&2;
        t.flags=((i&4)?8:0)|((i&8)?16:0)|((i&16)?64:0);
        t.teamColors=i&32;
        t.owner=(i/64)%4;
        t.viewer=i%13!=9;
        t.allied=i%3!=1;
        t.paused=i&256;
        t.stunned=i&512;
        t.hideBase=i%5==2;
        t.faded=i%5==3;
        t.overlay=i%3==0;
        t.pauseTexture=i%7!=3;
        t.stunTexture=i%7!=4;
        constexpr U layers[]={1,2,4,8,16,0,3,32,64};
        t.layer=layers[(i/3)%9];
        t.tick=30+(i%71);
        t.damage=i%3!=2?t.tick-i%8:0;
        t.fraction=float(i%9)*.125f;
        t.scale=i%7==0 ? 1.f : i%11==0 ? .75f : 1.25f;
        t.blink=i%13==0 ? .2f : .6f;
        t.duration=i%17==0 ? .1f : .5f;
        t.viewport[0]=i%2 ? 1279.f : 640;
        t.viewport[1]=i%2 ? 721.f : 480;
        t.position={val(),val(),val()};
        for (int j=0;j<4;++j) t.matrix[j*5]=1;
        if (i%3) {
            t.matrix[0]=.37f;
            t.matrix[5]=-.61f;
            t.matrix[11]=.25f;
            t.matrix[1]=-.11f;
            t.matrix[13]=val();
            t.matrix[14]=2;
        }
        Print(U(i));
        check(t);
        std::puts("");
    }
    return 0;
}
} // namespace icons
