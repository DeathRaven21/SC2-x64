#include "recon_target_host.h"
#include "ai_marker.h"
#include "../nanite_plan_fixture.h"

namespace nanitePlan {
using namespace platoon32;
struct Driver : reconTarget::Original {
    Case plan;
    marker32::Utility utility{sim};
    static U __thiscall Parse(void* rules,Category* out,const char* text) {
        auto& plan=static_cast<Driver*>(porder::Original::current)->plan;
        Check(!std::strcmp(text,"COMMAND, STRUCTURE"));
        std::printf("P ");
        out->Init();out->helper=P(rules);
        for (int i=1;i<N;++i) if (plan.Included(i)) out->Add(32+i);
        return P(out);
    }
    explicit Driver(Case t) : reconTarget::Original(t.Scene()),plan(t) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        Word(sim+0x8f4)=utility.obj;
        auto rally=t.Rally();
        if (t.Marker()) utility.Put(3,rally.x,rally.y,rally.z,"rally");
        Point center{8,4,8};
        std::memcpy(base+0xa0/4,&center,12);
        base[0xac/4]=Bits(t.Radius());
        platoon.At(0xfc)=t.Bound()?P(base):0;
        platoon.At(0x12c)|=1u<<24;
        Word(actor+0x738)=t.CanIssue()?~0u:0;
        Word(actor+0x848)=P(attacker);
        Word(slot+0xb0)=Bits(t.Damage());
        for (int i=1;i<N;++i) {
            auto u=units[i].Obj();
            if (t.Own(i)) Word(u+0x1b0)=army;
            Word(u+0x90)=t.Flag(i)?2:0;
            Word(u+0x18c)=t.Building(i)|(t.Dead(i)<<8);
            Word(u+0x318)=t.Attached(i)?1<<14:0;
            Word(u+0x94)=Bits(t.Health(i));Word(u+0x98)=Bits(100.f);
        }
        Word(root+0x40)=29;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x138596c && !Word(task+0x40));
        Value(platoon.At(0x12c)>>24);Value(Word(task+0x48));
        if (t.Holding()) Call(0x630860,{task+0x40,0,0,0,units[1].Obj()});
        Report();
    }
    int Step() {
        int result=Call(0x8d6490,{0,task});
        Value(result);
        U link=Word(task+0x40);
        Value(link?Word(link-4+0x198):0);
        Report();
        return result;
    }
    void KillPrevious() { Word(units[1].Obj()+0x18c)|=256; }
    void Finish() {
        Close();
        // Superseded orders are still present until the database cleanup beat.
        auto count=Word(db+12);
        for (U i=0;i<count;++i) {
            U c=Call(0x7ebdc0,{0,0,0,0,db},{0x80000000u+i});
            Check(c);
            bool present=false;
            for (auto& q:queues) for (U j=0;j<q.values.Size();++j)
                if (q.values.At(j)==c) present=true;
            if (!present) Call(0x7f3070,{0,c},{1});
        }
    }
};
} // namespace nanitePlan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);
    porder::Prepare();
    spatial32::Prepare();
    int result=nanitePlan::Cases<nanitePlan::Driver>(argc>1?std::atoi(argv[1]):512);
    porder::Finish();
    Call(0x10b6650);
    return result;
}
