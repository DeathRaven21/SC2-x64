#pragma once
#include "poseplay_fixture.h"

namespace poseplay {
inline const char* const commands[]={
    "anim_Disable","anim_SkeletalLodBias","anim_DisableSkeletalLOD",
    "anim_DisableSparseSampling","anim_DisableManipulatorInput"
};
inline constexpr float noCamera=-99.f;
inline void ReadCameraPosition(const void* xyz) { Emit(1); Emit(xyz,3); }
inline void ReadViewport(float* origin,float* size) {
    Emit(2);
    origin[0]=7;
    origin[1]=17;
    size[0]=1024;
    size[1]=768;
}
template<class Driver> void Configure(U mask) {
    for (U i=0;i<5;++i) {
        const char* value=i==1 ? (mask&2 ? " 0.125" : " 1") : (mask&(1u<<i) ? " true" : " false");
        Driver::Execute((std::string(commands[i])+value).c_str());
    }
    Driver::Settings();
}
template<class Driver> void TraceBlend(const std::string& path,const std::string& name,bool valid) {
    Check(valid);
    Driver d(path,name,1.f+float(trial%4)*.25f);
    U bones=Get(scmtest::file.data()+44);
    float duration=floats::FromBits(Get(file.data()+12));
    floats::Random rng{0x5efa60+trial};
    for (U i=0;i<bones;++i) {
        U required=(i+trial)%5;
        U flags[3]{2,2,4};
        if (required==0) flags[1]^=2;
        if (required==1) flags[2]|=8;
        if (required==2 && trial%3==1) flags[1]|=4;
        if (required==3) {
            if (trial%3==2) flags[0]|=16;
            flags[1]|=16;
        }
        for (U side=0;side<3;++side) {
            float x[7];
            for (auto& v:x) v=rng.Value()/1024.f;
            d.Bone(side,i,flags[side],x);
        }
    }
    d.Poses(trial%2 ? 6.f : 2.f,4.f);
    d.Skin(-1,1.f);
    d.Skin(int(bones),1.f);
    U channels=binary ? 1+trial%4 : trial%6;
    float weights[]={0,.25f,.5f,.99f,1.f,1.2f,-.125f,.0001f};
    for (U i=0;i<channels;++i) {
        for (U side=0;side<2;++side) {
            float t=(float(i)*.19f+side*.15f)*duration;
            float w=binary ? .75f : weights[(trial/6+i*3+side)%8];
            if (!binary && trial%4==2) w=.25f;
            d.Add(side,{int(i),i%4,-t,t,w,1.f,false});
        }
    }
    d.Merge();
    Configure<Driver>(0);
    Emit(Bits(d.Interpolate(0.f)));
    U tick=100+trial;
    auto snapshot=[&] {
        d.Snapshot(false);
        d.Snapshot(true);
        d.Output();
        Step();
    };
    for (U i=0;i<bones;++i) d.Raw(i);
    for (float total:{0.f,.0001f,.001f,1.f}) d.Sample(0,total);
    Step();
    d.Update();
    snapshot();
    Configure<Driver>(8);
    d.Update();
    snapshot();
    U pass=0;
    for (float distance:{noCamera,-1.f,0.f,1.f,100000.f}) {
        Configure<Driver>(pass==0 ? 0 : (trial+pass)%32);
        if (pass==3) d.Users({{3,tick-1,.5f,true}});
        if (pass==4) d.Users({{3,tick-1,.5f,true},{5,tick,1.f,false}});
        int count=pass==2 ? int(bones/2) : int(bones)+2;
        float f=pass==1 ? 1.25f : .375f;
        d.Mix(distance,1.f,f,count);
        snapshot();
        d.Play(distance,f,count,tick+pass);
        for (U i=0;i<bones;++i) d.Skin(i,pass==0 ? -1.25f : pass*.875f);
        snapshot();
        ++pass;
    }
    Configure<Driver>(1);
    d.Update();
    snapshot();
    Configure<Driver>(0);
    d.Play(noCamera,.625f,int(bones),tick+12);
    for (U i=0;i<bones;++i) d.Skin(i,1.f);
    snapshot();
}

// The eight-army save check restores UCB0021 while its deploy clip is
// active. The door starts later. Its ID sorts below the saved control
// in a new process and above it after the match created 5443 controls.
// Sample the root, each build point and its emitter in parent-first order.
inline constexpr U scaffoldBones[]{0,1,2,4,5,7,8,10,11,13,14,16,17};
inline constexpr char doorName[]="/units/cybran/ucb0021/ucb0021_adoor01.sca";

template<class Driver> void TraceTeam(const std::string& path,const std::string& name,bool valid) {
    Check(binary && valid && trial==0 && Get(scmtest::file.data()+44)>17);
    U length=0;
    Check(std::fread(&length,4,1,stdin)==1 && length>=36 && length<=32u<<20);
    std::vector<char> door(length);
    Check(std::fread(door.data(),1,length,stdin)==length && Get(door.data())==Get("ANIM"));

    // Last samples at 4227, 5914 and 5921, just before each group spawns.
    struct Site { int saved,live; float scale; float position[3]; };
    constexpr Site sites[]{
        {3063,381,.12f, {645.f,19.6953125f,127.f}},
        {5430,856,.055f,{773.f,18.78125f,165.f}},
        {5404,871,.055f,{344.f,19.375f,682.f}}
    };
    for (const auto& site:sites) {
        float time=0,deploy=1;
        for (int step=0;step<5;++step) {
            time+=.1f;
            deploy+=.1f;
            float weight=step ? 1.f : .5f;
            for (int prior:{0,5443}) {
                Driver d(path,name,site.scale);
                // Replay measured IDs without manipulating the engine counter.
                d.Add(0,{site.saved,0,0,deploy,1.f-weight,1.f,false});
                file.swap(door);
                d.Scaffold({site.live+prior,0,0,time,weight,1.f,false},site.position);
                file.swap(door);
            }
        }
    }
}

template<class Driver> int RunBlends(int argc,char** argv) {
    if (argc>1 && std::string(argv[1])=="--team-saves") {
        char input[]="--input";
        char* args[]{argv[0],input};
        return animtest::Run<Driver,TraceTeam<Driver>>(2,args);
    }
    return animtest::Run<Driver,TraceBlend<Driver>>(argc,argv);
}
} // namespace poseplay
