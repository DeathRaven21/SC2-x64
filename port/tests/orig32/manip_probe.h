#pragma once
#include "anipose.h"
#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "../manip_probe.h"

namespace maniptest {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Resource : scm32::Resource {
    Resource() { Check(Load("rig.scm")); }
    ~Resource() { Drop(); }
};

struct OriginalRig {
    static inline U type=0;
    U k;
    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1};
    unit32::Unit unit;
    U sim[0xb70/4]{0x1381b24},actor[6]{pose.p,0,0,0,P(actor)+16,P(actor)+16};
    U m=0,u=unit.Obj();

    static void Register() {
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        scripttask32::Setup();
        scm32::Prepare();
        pose32::RegisterTypes();
        unit32::RegisterUnits(false,false,true);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x1075660,0x1075680,0x1075780,0x1075700,0x107fdd0}) Call(f);
    }
    static void Descriptors() {
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        for (U f:{0x10756c0,0x1075740,0x1075750,0x1075760,0x1075770,0x107fdf0,0xb661b0}) Call(f);
    }
    static void Cleanup(U deleting) {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(deleting,{0,P(temp)},{0});
        Check(temp[0]==0x131f4a4);
    }
    static void Unregister() {
        for (U f:{0x10aa660,0x10aa780,0x10aa720,0x10aa690,0x10aa6c0,0x10aa5d0,
                  0x10aa570,0x10aa4b0,0x10aa240,0x10aa600,0x10a4040}) Call(f);
        pose32::UnregisterTypes();
        scripttask32::Finish();
    }
    explicit OriginalRig(U i):k(i) {
        Call(0x795830,{u});
        Word(u)=0x13759e4;
        Call(0x4fb060,{},{u+8});
        unit32::SetupEntity(u+8,true);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(u+0x1ac)=P(sim);
        Word(u+0x82c)=P(actor);
        Word(u+0x78)=mesh.mesh;
    }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,u,Lookup(0x1541984));
        cmdlist32::Bind(a,reading,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,reading,P(actor),Lookup(0x154a9e4));
    }
    U New() {
        U ref[2]{},other[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        Call(Slot(ref[0]+16,1),{0,ref[0]+16},{P(other)});
        Check(ref[0]==other[0] && ref[1]==other[1]);
        return ref[0];
    }
    void CreateRig(const char* source) {
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        blueprint32::Run(vm,"unit={} k="+std::to_string(k));
        scripttask32::Attach(vm,u+8,"unit");
        blueprint32::Run(vm,source);
        m=actor[5]-0x44;
        Check(m==actor[4]-0x44 && Word(m+0x70)==P(actor) && Word(m+0x74)==P(sim));
    }
    void Finish() {
        blueprint32::Run(vm,"moho.manipulator_methods.Destroy(manip)");
        Check(actor[4]==P(actor)+16 && actor[4]==actor[5]);
        std::printf(" %s",blueprint32::Result(vm).c_str());
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace maniptest
