#include "user_selection.h"
#include "taskcounts.h"
#include "../userhealth_fixture.h"

namespace userhealth {
using bvser32::Word;

struct NativeView {
    struct Ring {
        Ring *prev=this,*next=this;
        void Unlink() {
            next->prev=prev;
            prev->next=next;
            prev=next=this;
        }
        void Join(Ring& channel) {
            Unlink();
            next=&channel;
            prev=channel.prev;
            prev->next=channel.prev=this;
        }
    };
    struct Item {
        U* methods=nullptr;
        Ring link;
        NativeView* owner=nullptr;
        U index=0;
    };
    script32::State vm;
    orders32::Unit units[2];
    U view[0x18/4]{};
    Ring channel;
    U spare[2]{},scriptState=P(vm.wrapper);
    U methods[1]{P(reinterpret_cast<void*>(Notify))};
    Item items[4];
    U current=0,action=0;

    static void __thiscall Notify(Item* item,U unit) {
        auto& view=*item->owner;
        HealthCheck(unit==view.current);
        HealthCheck(!view.vm.Run(logListener[item->index]));
        if (item->index==0) {
            if (view.action==1) item->link.Unlink();
            if (view.action==2) view.items[1].link.Unlink();
            if (view.action==3) view.items[3].link.Join(view.channel);
        }
    }
    NativeView() {
        HealthCheck(P(&channel)==P(view)+0x18 && P(&scriptState)==P(view)+0x28);
        Word(0x18ca63c)=P(view);
        HealthCheck(!vm.Run(script));
        for (U i=0;i<2;++i) {
            units[i].Init(1+i);
            orders32::Attach(vm,units[i],names[i]);
        }
    }
    ~NativeView() {
        for (auto& u:units) orders32::Detach(u);
        Word(0x18ca63c)=0;
    }
    void Start(U mask) {
        HealthCheck(!vm.Run("result=''"));
        for (U i=0;i<4;++i) {
            auto& item=items[i];
            item.link.Unlink();
            item.owner=this;
            item.methods=methods;
            item.index=i;
            if (mask&(1u<<i)) item.link.Join(channel);
        }
    }
    void Emit(U i,bool loss,U edit) {
        const int top=vm.Top();
        current=units[i].Address();
        action=edit;
        Call(loss?0xab7d30:0xab7eb0,{0,current});
        HealthCheck(vm.Top()==top);
    }
    std::string Result() { return blueprint32::Result(vm); }
};

void Handler() {
    U info=0x144e978,block=Word(info+16),entry=Word(block+16);
    HealthCheck(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
    HealthCheck(Word(entry)==9 && Word(entry+4)==0x151cc68 && Word(entry+12)==0xab7ea3);
    HealthCheck(Call(0xab7ea3)==0xab7e92);
}
} // namespace userhealth

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    Call(0xb5ec70);
    orders32::RegisterUserUnit(true);
    userhealth::Handler();
    return userhealth::Run<userhealth::NativeView>(argc,argv);
}
