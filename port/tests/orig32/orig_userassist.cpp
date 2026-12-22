#include "user_list.h"
#include "spatialtree.h"
#include "../userassist_fixture.h"

namespace userlist {
struct Assistance : Original {
    U sides[2]{},armies[2]{P(sides),P(sides+1)};
    U bp[3][0x60/4]{},ruleV[51]{},rule=P(ruleV);
    U stages[7]{},pods[7]{};
    static inline Assistance* active;
    static U __fastcall Lookup(U,U,const char* name) {
        if (!std::strcmp(name,"PODSTAGINGPLATFORM")) return P(active->stages);
        Check(!std::strcmp(name,"POD"));
        return P(active->pods);
    }
    Assistance() {
        active=this;
        for (auto* set:{stages,pods}) {
            set[4]=P(set+6);
            set[5]=P(set+7);
        }
        ruleV[0xc8/4]=P(reinterpret_cast<void*>(&Lookup));
        view.data[0x30/4]=P(&rule);
        view.data[0x408/4]=P(armies);
        U index=view.Address()+0x68;
        Call(0x532a30,{},{index});
        Call(0x532bf0,{0,128,0,0,index},{128});
        for (U p=Word(index+4);p!=Word(index+8);p+=4)
            if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
    }
    ~Assistance() { Call(0x532ae0,{},{view.Address()+0x68}); }
    void Test(U i) {
        Pods f{i};
        U entries[3][2]{};
        stages[6]=f.Stage();
        pods[6]=f.Drones();
        for (U j=0;j<3;++j) {
            U p=units[j].Address();
            bp[j][0x5c/4]=j;
            Word(p+0x1ac)=P(bp[j]);
            Word(p+0x180)=f.Owner(j)==255?0:armies[f.Owner(j)];
            Word(p+0x678)=f.Builder(j)<3?units[f.Builder(j)].Address()+8:0;
            Byte(p+0x15d)=f.Dead(j);
            Byte(p+0x15c)=f.Building(j);
            float box[]{f.Location(j),2,32,f.Location(j),2,32};
            Call(0x532830,{0x100|f.Owner(j),p,0,0,P(entries[j])},{view.Address()+0x68,P(box)});
        }
        view.data[0x4c0/4]=f.Focus();
        Word(0x18ca63c)=f.Active()?view.Address():0;
        Submit(assistScript);
        for (auto& entry:entries) Call(0x5328a0,{P(entry)});
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    userlist::Prepare({0x108dfa0});
    return userlist::Run<userlist::Assistance>(argc,argv);
}
