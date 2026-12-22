#pragma once
#include <iterator>
#include "root_plan.h"
#include "../commandplan_fixture.h"
#include <cstring>

namespace commandplan {
using namespace rootplan32;
using namespace bvser32;

struct Descriptor {
    U descriptor,size,vft,construct,alternate,remove,load,path,alias;
    U lookup,bindNew,bindBoth;
    bool stackReader=false,versioned=false;
    U baseReader=0;
    bool stackWriter=false,needsOwner=false;
};
struct DefaultBindings {
    static void Start() { rootplan32::Register(); }
    static void Finish() { rootplan32::Finish(); }
    template<class A> static void Bind(A&,bool) {}
};
template<class Plans,class Bindings=DefaultBindings> struct Original {
    inline static constexpr auto& descriptions=Plans::descriptions;
    inline static U types[std::size(descriptions)]{};
    Context context;
    squad32::Platoon platoon;
    unit32::Unit units[2];
    U sim=0x1381b24;
    static void Register() {
        Bindings::Start();
        Plans::Register();
        for (U k=0;k<std::size(descriptions);++k) {
            auto& d=descriptions[k];
            auto t=types[k]=bptest::Describe(d.descriptor,d.size);
            U slots[26]{};
            Require(Call(d.lookup)==t);
            Call(d.bindNew,{P(slots)});
            Call(d.bindNew+16,{P(slots)});
            Require(slots[18]==Word(t+0x48) && slots[21]==Word(t+0x54) && slots[23]==Word(t+0x5c));
            if (d.bindBoth) {
                U copy[26]{};
                Call(d.bindBoth,{P(copy)});
                Require(!std::memcmp(copy,slots,sizeof slots));
            }
            U ref[2]{},buffer[256]{};
            // Neural plans consult the training flag and transport plans
            // restore the platoon flag, even on a blank instance.
            U owner[0x140/4]{};
            auto prepare=[&] { if (d.versioned || d.needsOwner) Word(ref[0]+0x1c)=P(owner); };
            Require(d.size<=sizeof buffer);
            Call(Word(t+0x48),{},{P(ref)});
            Require(ref[0] && ref[1]==t && Word(ref[0])==d.vft);
            prepare();
            Call(Word(t+0x50),{},{ref[0]});
            Call(Word(t+0x54),{},{P(ref),P(buffer)});
            Require(ref[0]==P(buffer) && ref[1]==t && buffer[0]==d.vft);
            prepare();
            Call(Word(t+0x5c),{},{ref[0]});
            Call(slots[18],{},{P(ref)});
            Require(ref[0] && ref[1]==t);
            prepare();
            Call(slots[20],{},{ref[0]});
            bptest::ReleaseType(t);
        }
    }
    static void Finish() {
        Plans::Finish();
        Bindings::Finish();
    }
    static U New(Case d) {
        auto& desc=descriptions[d.Kind()];
        U out[6]{};
        if (desc.construct) {
            Call(d.i&16?desc.alternate:desc.construct,{0,0,0,0,0,P(out)},{0,0,0,P(out)});
            Require(out[4]==1);
        } else Call(Word(types[d.Kind()]+0x48),{},{P(out)});
        Require(out[0] && out[1]==types[d.Kind()]);
        Require(Word(out[0])==desc.vft && !Word(out[0]+12) && !Word(out[0]+16));
        return out[0];
    }
    void Fields(U p,Case d,bool read) {
        auto slot=[&](U offset,U v) {
            if (read) Require(Word(p+offset)==v);
            else Word(p+offset)=v;
        };
        auto link=[&](U offset,U i) {
            U n=d.Unit(i),target=n ? units[n-1].Obj():0;
            if (read) Require(Word(p+offset)==(target?target+4:0));
            else Call(0x65a020,{p+offset,target});
        };
        slot(28,platoon.p);
        slot(32,P(&sim));
        slot(60,d.i+7);
        slot(36,d.i%17);
        Plans::Fields(p,d,read,slot,link);
    }
    template<class Archive> void BindAll(Archive& a,Stage& stage,bool read) {
        context.BindContext(a,read,stage);
        cmdlist32::Bind(a,read,P(&sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,read,platoon.p,Lookup(0x154199c));
        for (auto& u:units) cmdlist32::Bind(a,read,u.Obj(),Lookup(0x1541984));
        Bindings::Bind(a,read);
    }
    void Direct(U a,U item,bool read,Case d) {
        auto& desc=descriptions[d.Kind()];
        U version=d.Version(Word(types[d.Kind()]+12));
        if (desc.baseReader && d.Body()) {
            // The expansion bridge has inlined read callbacks and a separate
            // pair of wrappers passing the archive in ESI.
            U path=d.Body()==1 ? desc.path:d.Body()==2 ? desc.alias:desc.baseReader;
            if (read) Call(path,{0,0,0,0,a},{item});
            else if (d.Body()==3) Call(desc.baseReader+0x40,{},{item,a});
            else Call(path+0x40,{a,item});
        } else if (d.Body()==0 || d.Body()==3) {
            U save=desc.load+(desc.baseReader ? 0x50:desc.versioned ? 32:16);
            Call(read ? desc.load:save,{},{a,item,version,0});
        } else {
            U fn=d.Body()==1?desc.path:desc.alias;
            // Most versioned wrappers take the archive on the stack.
            // The air guard save wrapper instead reads it from EDI.
            if (desc.versioned) Call(fn+(read?0:16),{version,item,0,0,0,a},{a});
            else if (desc.stackReader) {
                if (read) Call(fn,{item},{a});
                else Call(fn+16,{a,item});
            } else {
                if (read) Call(fn,{a,item});
                else if (desc.stackWriter) Call(fn+16,{item},{a});
                else Call(fn+16,{item,0,0,0,0,a});
            }
        }
    }
    void Write(FILE* file,U i) {
        Case d{i,U(std::size(descriptions))};
        Stage stage;
        U root=Create(),child=New(d),owner[2]{};
        context.Fill(root,stage,platoon.p,P(&sim),d.Parent());
        Fields(child,d,false);
        Word(child+40)=d.Direct()?P(&context.outside):root+60;
        if (!d.Direct()) Call(0x408780,{child,Word(root+12)},{1});
        Writer a(file);
        BindAll(a,stage,false);
        if (d.Direct()) Direct(P(&a),child,false,d);
        auto save=[&] { Require(Call(0x84b700,{P(owner),root},{P(&a)})==P(&a)); };
        if (!d.StageFirst()) save();
        a.Write(stageType,&stage);
        if (d.StageFirst()) save();
        stage.Destroy();
        if (d.Direct()) Call(descriptions[d.Kind()].remove,{},{child});
        Call(0x901550,{},{root});
    }
    void Read(FILE* file,U i) {
        Case d{i,U(std::size(descriptions))};
        Stage stage;
        U root=0,child=0,owner[2]{};
        Reader a(file);
        BindAll(a,stage,true);
        if (d.Direct()) Direct(P(&a),child=New(d),true,d);
        auto load=[&] { Require(Call(0x84b690,{P(owner),0,0,0,0,P(&a)},{P(&root)})==P(&a)); };
        if (!d.StageFirst()) load();
        a.Read(stageType,&stage);
        if (d.StageFirst()) load();
        Require(root && Word(root+12));
        if (!d.Direct()) child=Word(Word(root+12)+16);
        Require(child && Word(child)==descriptions[d.Kind()].vft);
        Fields(child,d,true);
        if (d.Direct()) {
            Require(Word(child+40)==P(&context.outside));
            Call(descriptions[d.Kind()].remove,{},{child});
        } else {
            Require(Word(child+40)==root+60 && Word(child+16)==root && (Word(child+20)&255));
            Call(0x408210,{0,0,0,0,root});
        }
        context.Verify(root,stage,platoon.p,P(&sim),d.Parent());
        stage.Destroy();
        Call(0x901550,{},{root});
        for (auto& u:units) Require(!Word(u.Obj()+4));
    }
};
} // namespace commandplan
