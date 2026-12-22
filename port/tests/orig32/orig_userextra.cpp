#include "user_list.h"
#include "../userextra_fixture.h"

namespace userlist {
struct Extra : Original {
    U controller[16]{},bp[3][0x60/4]{},ruleV[51]{},rule=P(ruleV),allowed[7]{},empty[7]{};
    static inline Extra* active;
    static U __fastcall Lookup(U,U,const char* name) {
        return std::strcmp(name,"SELECTABLE")?P(active->empty):P(active->allowed);
    }
    static bool __cdecl Changing(U) { return true; }
    U Cargo() { return view.Address()+0xfc; }
    Extra() {
        active=this;
        for (auto* set:{allowed,empty}) {
            set[4]=P(set+6);
            set[5]=P(set+7);
        }
        ruleV[0xc8/4]=P(reinterpret_cast<void*>(&Lookup));
        view.data[0x30/4]=P(&rule);
        for (U j=0;j<3;++j) {
            bp[j][0x5c/4]=j;
            Word(units[j].Address()+0x1ac)=P(bp[j]);
        }
        view.data[0]=view.data[1]=view.Address();
        Call(0x9c5d40,{0,0,0,0,view.Address()+0x4cc});
        Call(0x9c5d40,{0,0,0,0,Cargo()});
        Call(0x402ec0,{0,driver.Address()+0xe8});
        Word(0x18ca648)=P(reinterpret_cast<void*>(&Changing));
        controller[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(controller);
        Check(!ui.Run(extraInit));
    }
    ~Extra() {
        Word(0x18ca648)=Word(0x18ca5d0)=0;
        Call(0x402df0,{0,driver.Address()+0xe8});
        Call(0x9c2560,{Cargo()});
        Call(0x9c2560,{view.Address()+0x4cc});
    }
    void Summary() {
        U mask=0,head=Word(Cargo()+4);
        for (U p=Word(head);p!=head;Call(0x74dd60,{0,0,P(&p)}))
            for (U j=0;j<3;++j) if (Word(p+16)==units[j].Address()+8) mask|=1u<<j;
        std::printf("%u/%u ",mask,view.data[0x4f0/4]);
    }
    void Test(U i) {
        Choice f{i};
        allowed[6]=f.Allowed();
        for (U j=0;j<3;++j) {
            U p=units[j].Address();
            Byte(p+0x15d)=f.Dead(j);
            Word(p+0x24c)=f.Disabled(j)?4:0;
        }
        Word(0x18ca63c)=f.Active()?view.Address():0;
        if (!f.Active()) {
            Submit(passengerAbsent);
            Summary();
            return;
        }
        Submit(normalSelect);
        Submit(passengerSelect);
        Summary();
        Submit(passengerClear);
        Summary();
        Call(0xa8cc00,{units[1].Address(),view.Address()});
        Submit("count(AddToSessionExtraSelectList(c))");
        Check(!Call(0xab3590));
        Submit("count(ClearSessionExtraSelectList())");
        {
            orders32::Unit expired;
            expired.Init(15);
            Call(0xa8cb40,{0,view.Address()},{expired.Address()});
            U& head=expired.data[2];
            while (head) {
                U link=head;
                head=Word(link+4);
                Word(link)=Word(link+4)=0;
            }
        }
        Submit(i&1 ? "count(ClearSessionExtraSelectList())" :
                     "count(RemoveFromSessionExtraSelectList(c))");
        Summary();
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    userlist::Prepare({0x108dff0,0x108e000,0x108e010,0x108e020,0x108e030,0x108e050});
    return userlist::Run<userlist::Extra>(argc,argv);
}
