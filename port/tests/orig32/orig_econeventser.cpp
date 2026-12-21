#include "script_task.h"
#include "unit_runtime.h"
#include "economy_events.h"
#include "pointer_slot.h"
#include "../econeventser_fixture.h"

namespace econeventser {
using namespace bvser32;
struct Original {
    unit32::Unit actor;
    U u=actor.Obj(),head=u+0x878;
    U unit=0,event=0,ptr=0;
    Original() {
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        Call(0x107fdd0);
        simecon32::RegisterEconomy();
        for (U f:{0x8a7000,0x8a7030,0x8a7800,0x8a7060,0x8a7150,0x8a7180,0x8a7860,0x8a71b0}) Call(f);
        unit32::RegisterEconomyEvents();
        Call(0xb661b0);
        unit=Lookup(0x1541984);
        event=bptest::Describe(0x1551cbc,128);
        ptr=bptest::Describe(0x1551f2c,4);
        Check(unit && Call(0x7a9a80)==ptr && Call(0x8a6920)==event);
        Check(Call(0x7a9b40)==Lookup(0x153b904));
        U slot[26]{};
        Call(0xb5cb00,{0,P(slot)});
        Call(0x7a9f90,{P(slot)});
        Check(slot[2]==4 && slot[0x48/4]==0x7a9ff0);
        Call(0x7a9b00,{0,0,0,0,P(slot)});
        Check(slot[0]==0x131f4a4);
        alignas(8) U records[3][32]{};
        for (auto& r:records) {
            r[0]=0x1383e04;
            r[4]=0x1383e0c;
            U ref[2]{},s=P(r)+16;
            Check(Call(Slot(s,0),{0,s})==event);
            Call(Slot(s,1),{0,s},{P(ref)});
            Check(ref[0]==P(r) && ref[1]==event);
        }
        bptest::TestPointerSlot(ptr,event,records,0x7a9fd0,0x7a9fe0,0x7ac4b0);
        Word(head)=Word(head+4)=head;
    }
    ~Original() {
        bptest::ReleaseType(event);
        bptest::ReleaseType(ptr);
        U v[26]{};
        Call(0xb5cb00,{0,P(v)});
        Call(0x8a6a80,{0,0,0,0,P(v)});
        Check(v[0]==0x131f4a4);
        Call(0x8a6ac0);
        unit32::FinishEconomyEvents();
        simecon32::FinishEconomy();
        scripttask32::Finish();
    }
    void Bind(U a,bool reading) {
        U ref[]{u,unit};
        if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,a});
    }
    static float& F(U p) { return *reinterpret_cast<float*>(p); }
    U Make() {
        U result[6]{};
        Call(0x8a7aa0,{0,0,0,0,0,P(result)});
        Check(result[0] && result[1]==event && result[4]==1);
        Word(result[0]+0x50)=u;
        return result[0];
    }
    void Populate(U p,Data d,U j) {
        Word(p+4)=d.IsSet(j);
        Word(p+0x78)=d.Remaining(j);
        Word(p+0x7c)=d.Duration(j);
        for (U k=0;k<3;++k) F(p+0x54+4*k)=d.Amount(j,k);
        if (d.HasRequest(j)) {
            U r=Call(0xefe00e,{},{32});
            Call(0x8a5210,{r});
            Word(p+0x60)=r;
            for (U k=0;k<6;++k) F(r+8+4*k)=d.Amount(j,k+3);
        }
    }
    void Verify(U p,Data d,U j) {
        Check(Word(p+0x50)==u && bool(Word(p+4)&255)==d.IsSet(j));
        Check(Word(p+0x78)==U(d.Remaining(j)) && Word(p+0x7c)==U(d.Duration(j)));
        Check(bool(Call(0x8a6980,{0,p}))==!d.Remaining(j));
        for (U k=0;k<3;++k) Check(F(p+0x54+4*k)==d.Amount(j,k));
        U r=Word(p+0x60);
        Check(bool(r)==d.HasRequest(j));
        if (r) for (U k=0;k<6;++k) Check(F(r+8+4*k)==d.Amount(j,k+3));
    }
    void Clear() {
        while (Word(head)!=head) Call(0x8a7a80,{},{Word(head)-0x48});
        Check(Word(head+4)==head);
    }
    void Save(FILE* file,U i) {
        Data d{i};
        for (U j=0;j<d.Count();++j) {
            U p=Make();
            Populate(p,d,j);
            if ((i+j)&1) Call(0x7a2970,{p,head});
            else Call(0x7a3f30,{p+0x48,head});
        }
        U extra=Make();
        Populate(extra,d,d.Extra());
        U placed[2]{};
        Check(Call(0x7abb00,{extra,0,0,0,P(placed)})==P(placed));
        Check(placed[0]==extra && placed[1]==event);
        {
            Writer w(file);
            U a=P(&w),owner[2]{};
            Bind(a,false);
            if (d.Alias()) {
                U ref[]{Word(head)-0x48,event};
                Call(0xb66e90,{0,0,0,0,0,a},{P(ref),1,P(owner)});
            }
            Call(0x7a1d00,{u,a});
            if (i%3==0) {
                Call(0x7a6ef0,{extra,a},{P(owner)});
                Call(0x7a6f20,{P(owner),a});
            } else {
                Call(i%3==1?0x8a7ac0:0x8a7c20,{extra},{a});
            }
        }
        Clear();
        Call(0x8a7e90,{0,extra+16},{1});
    }
    void Load(FILE* file,U i) {
        Data d{i};
        Reader r(file);
        U a=P(&r),owner[2]{},alias=0;
        Bind(a,true);
        if (d.Alias()) alias=Word(Call(0xb66610,{},{a,P(owner)}));
        Call(0x7a1d90,{},{u,a});
        U j=0;
        for (U n=Word(head+4);n!=head;n=Word(n+4)) {
            Check(j<d.Count());
            Verify(n-0x48,d,j++);
        }
        Check(j==d.Count() && (!d.Alias() || alias==Word(head)-0x48));
        U extra=0;
        if (i%3==0) {
            U end=1;
            Call(0x7a6f50,{P(owner),0,0,0,0,a},{P(&extra)});
            Call(0x7a6f50,{P(owner),0,0,0,0,a},{P(&end)});
            Check(extra && !end);
        } else {
            extra=Make();
            U previous=Call(0xefe00e,{},{32});
            Call(0x8a5210,{previous});
            Word(extra+0x60)=previous;
            Call(i%3==1?0x8a7ab0:0x8a7c10,{extra},{a});
        }
        Verify(extra,d,d.Extra());
        Call(0x8a7a80,{},{extra});
        Clear();
    }
};
} // namespace econeventser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return entityser::Run<econeventser::Original>(argc>1?std::atoi(argv[1]):768);
}
