#include "entity_archive.h"
#include "attacker_tasks.h"
#include "unit_weapon.h"
#include "../beamser_fixture.h"

namespace beamser {
using namespace bvser32;
struct Original : entityarchive32::World {
    weaponunit32::Weapon weapon;
    U effect[0x44/4]{0x136dcd4},fx=P(effect),w=weapon.Obj();
    U beam=Lookup(0x154dc24),weak=Lookup(0x1547058),receiver=Lookup(0x1545e8c),task=0;
    static void Setup() {
        entityarchive32::RegisterEntity();
        for (U f:{0x1068810,0x1068a10,0x1069070,0x1069090,0x10690b0,0x10690d0,0x10690f0,0x1069120,
                  0x1067ab0,0x1067ad0,0x106fe10,0x106fe30,0x106fe70,0x106fe90,0x107c620}) Call(f);
        attacker32::RegisterTypes();
        attacker32::RegisterTasks();
        for (U f:{0x1080980,0x1077dd0,0x1077df0,0x1077e20,0x1077e60,0x1077f60,0x1077f80,0xb661b0}) Call(f);
    }
    Original() {
        Check(!taskcounts32::Count(0x75abd0));
        U counter=0;
        Check(Call(0x75a260,{},{P(&counter)})==P(&counter) && taskcounts32::Count(0x75abd0)==1);
        Call(0x75a280);
        Check(!taskcounts32::Count(0x75abd0));
        Check(beam==Call(0x75a2a0) && Word(beam+8)==0x300);
        Check(Word(beam+16)==0x7591b0 && Word(beam+24)==0x759340 && Word(beam+80)==0x75b2e0);
        Check(Word(beam+28)==0x759410 && Word(beam+20)==0x759420);
        Check(Word(weak+8)==8 && Word(weak+12)==1 && Word(weak+20)==0x75ad40 && Word(weak+28)==0x75ad10);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x7590c0,{0,beam})),"CollisionBeamEntity"));
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x75a460,{0,weak})),"WeakPtr<IEffect>"));
        for (U descriptor:{beam,weak}) {
            U copy[26]{};
            Call(0xb5cb00,{0,P(copy)});
            copy[0]=Word(descriptor);
            Call(Word(copy[0]+8),{0,P(copy)},{0});
            Check(copy[0]==0x131f4a4 && !copy[11] && !copy[15]);
        }
        task=attacker32::NewTask(receiver);
    }
    ~Original() { Call(Word(receiver+0x50),{},{task}); }
    void BindActors(U a,bool reading) {
        Bind(a,reading);
        U refs[][2]{{fx,Lookup(0x154c5f8)},{task,receiver},{w,Lookup(0x1545264)}};
        for (auto& ref:refs) {
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void DropBeam(U p,bool heap,U i) {
        Word(p+0x190)=Allocate(0x50000000);
        if (!heap) Call(0x758750,{},{p});
        else if (i&1) Call(0x75b2e0,{},{p});
        else Call(0x75c560,{0,p+0x34},{1});
        Check(!taskcounts32::Count(0x75abd0) && !Word(task+36) && Word(head)==head);
        Check(!effect[1] && !Word(w+0x14));
    }
    static float& Float(U p) { return *reinterpret_cast<float*>(p); }
    void Fill(U p,const Data& d) {
        for (U off=0x2c8;off<=0x2f4;off+=4) Check(Word(p+off)==(off==0x2f0?1u:0u));
        Check(!(Word(p+0x2f8)&65535));
        Word(p+0x190)=d.Id();
        Word(p+0x1d8)=1;
        if (d.Listen()) Call(0x69a3b0,{p+0x2c8,task+0x20});
        Float(p+0x2d0)=Scalar(d.i);
        Word(p+0x2d4)=U(d.Number(1));
        Float(p+0x2d8)=Scalar(d.i+7);
        if (d.Effect()) Call(0x74d1a0,{p+0x2dc,fx});
        if (d.Weapon()) Call(0x75aed0,{p+0x2e4,w});
        for (U k=0;k<3;++k) Word(p+0x2ec+4*k)=U(d.Number(k+2));
        Word(p+0x2f8)=U(d.Enabled())+256*U(d.Monitor());
    }
    void Verify(U p,const Data& d) {
        Check(taskcounts32::Count(0x75abd0)==1 && Word(p)==0x13713b4 && Word(p+0x1a4)==sim && Word(p+0x190)==d.Id());
        Check(Word(p+0x2c8)==(d.Listen()?task+36:0) && Word(task+36)==(d.Listen()?p+0x2c8:0));
        Check(Float(p+0x2d0)==Scalar(d.i) && Word(p+0x2d4)==U(d.Number(1)) && Float(p+0x2d8)==Scalar(d.i+7));
        Check(Word(p+0x2dc)==(d.Effect()?fx+4:0) && Word(p+0x2e4)==(d.Weapon()?w+0x14:0));
        Check((Word(p+0x2f8)&65535)==U(d.Enabled())+256*U(d.Monitor()));
        for (U k=0;k<3;++k) Check(Word(p+0x2ec+4*k)==U(d.Number(k+2)));
        U slot=p+0x2dc,ref[2]{},input[]{slot,weak};
        U index=Call(0x75a6a0,{0,weak});
        Check(index==weak+0x64 && Call(0x75a6b0,{0,weak})==index);
        Check(Call(0x75a6c0,{0,index},{slot})==U(d.Effect()));
        Call(0x75a6f0,{0,index},{P(ref),slot,0});
        Check(ref[0]==(d.Effect()?fx:0) && ref[1]==Lookup(0x154c5f8));
        reftest::Text result;
        Call(0x75a520,{0,weak},{P(&result),P(input)});
        d.Lexical(reftest::Data(result));
        U link[2]{},other[2]{},head=Word(task+36);
        Call(0x69a3b0,{P(link),task+32});
        Call(0x69a3b0,{P(other),task+32});
        Call(0x75a1f0,{0,P(link)});
        Check(Word(task+36)==P(other) && other[1]==head);
        Call(0x75a1f0,{0,P(other)});
        Check(Word(task+36)==head);
    }
    void Extras(U a,U p,U i,bool reading) {
        U owner[2]{};
        U recipient=Word(p+0x2c8),effectPtr=Word(p+0x2dc);
        if (recipient) recipient-=4;
        if (effectPtr) effectPtr-=4;
        if (reading) {
            U result=~0u;
            Call(0x75b480,{P(owner),0,0,0,a,P(&result)});
            Check(result==recipient);
            result=~0u;
            if (i&1) Call(0x75b520,{P(owner),a,0,0,0,P(&result)});
            else Call(0x75c010,{P(owner),0,0,0,a,P(&result)});
            Check(result==effectPtr);
        } else {
            Check(Call(0x75b4f0,{P(owner),recipient},{a})==a);
            if (i%3==0) Check(Call(0x75b530,{P(&effectPtr),P(owner)},{a})==a);
            else if (i&1) Call(0x75b8a0,{P(&effectPtr),P(owner),0,0,0,a});
            else Check(Call(0x75c080,{P(owner),effectPtr},{a})==a);
        }
    }
    void Save(FILE* f,U i) {
        Data d{i};
        alignas(8) U raw[0x300/4]{};
        U p=P(raw);
        Check(Call(0x758650,{},{p,sim})==p);
        Fill(p,d);
        Verify(p,d);
        {
            Writer wri(f);
            U a=P(&wri),owner[2]{},ref[]{p,beam},dynamic[2]{};
            BindActors(a,false);
            if (i&1) Call(0x75b310,{p,0,0,0,P(dynamic)});
            else Call(0x75bba0,{},{P(dynamic),p});
            Check(dynamic[0]==p && dynamic[1]==beam);
            if (i%3==1) Call(0xb66e90,{0,0,0,0,0,a},{P(ref),2,P(owner)});
            else {
                U result[2]{};
                Call(0x759260,{0,0,0,0,0,a},{p,P(result)});
                Check(result[0]==1);
                Call(0xb67050,{P(ref),0,0,0,0,a});
                Call(0x759420,{},{a,p,U(d.Version()),P(owner)});
                Extras(a,p,i,false);
            }
        }
        DropBeam(p,false,i);
    }
    void Load(FILE* f,U i) {
        Data d{i};
        U p=0;
        {
            Reader r(f);
            U a=P(&r),owner[2]{};
            BindActors(a,true);
            if (i%3==1) {
                U info=Call(0xb66610,{},{a,P(owner)});
                p=Word(info);
                Check(p && Word(info+4)==beam);
                Word(info+16)=2;
            } else {
                U result[6]{};
                Call(0x759340,{},{a,U(d.Version()),P(owner),P(result)});
                Check(result[0] && result[1]==beam && result[4]==1);
                p=result[0];
                Call(0xb668c0,{0,0,0,0,0,a},{P(result)});
                Call(0x759410,{},{a,p,U(d.Version()),P(owner)});
                Extras(a,p,i,true);
            }
            Verify(p,d);
        }
        DropBeam(p,true,i);
    }
};
} // namespace beamser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    beamser::Original::Setup();
    int rc=entityser::Run<beamser::Original>(argc>1?std::atoi(argv[1]):512);
    for (beamser::U f:{0x10ac600,0x10ac5d0,0x10ac5a0,0x10ac6f0,0x10ac750,0x10ac540}) Call(f);
    attacker32::ReleaseTasks();
    attacker32::ReleaseTypes();
    scripttask32::Finish();
    return rc;
}
