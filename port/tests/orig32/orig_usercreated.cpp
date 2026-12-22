#include "vector_length.h"
#include "vector_unwind.h"
#include "../usercreated_fixture.h"

namespace usercreated {
struct Ring {
    Ring *prev=this,*next=this;
    void Unlink() {
        next->prev=prev;
        prev->next=next;
        prev=next=this;
    }
    void Subscribe(Ring& channel) {
        Unlink();
        next=&channel;
        prev=channel.prev;
        prev->next=channel.prev=this;
    }
};
struct Original {
    struct Listener {
        U* ops=nullptr;
        Ring link;
        Original* owner=nullptr;
        U index=0;
    };
    U units[8]{},v[4]{};
    Ring channel;
    U ops[1]{P(reinterpret_cast<void*>(Receive))};
    Listener items[4];
    static void __thiscall Receive(Listener* item,U* unit) {
        Sent(item->index,*unit);
        if (item->index!=0) return;
        auto& owner=*item->owner;
        switch (trial%4) {
        case 1: item->link.Unlink(); break;
        case 2: owner.items[1].link.Unlink(); break;
        case 3: owner.items[3].link.Subscribe(owner.channel); break;
        }
    }
    static void Setup() {
        vector32::Cleanup(0xa901d0,{0xa9029b});
        Check(Call(0xa90fc0)==0x3fffffff);
        U input[]{14,3,6,88,42};
        for (U fn:{0xa92f70u,0xa937a0u,0xa93d80u,0xa942d0u}) {
            U result[5]{};
            Check(Call(fn,{},{P(input),P(input+5),P(result)})==P(result+5));
            for (U i=0;i<5;++i) Check(result[i]==input[i]);
        }
        U sample[4]{};
        Check(Call(0xa91010,{0,0,0,0,7,P(sample)})&255);
        Check(sample[1] && sample[1]==sample[2] && sample[3]==sample[1]+28);
        Call(0xa91070,{0,0,0,0,P(sample)});
        Check(!sample[1] && !sample[2] && !sample[3]);
    }
    static void Finish() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa910d0);
        Check(vector32::captured);
    }
    Original() {
        Call(0xa90190,{P(v)});
        Call(0xa90960,{P(&channel)});
        Check(Call(0xa90900,{P(&channel)})&255);
        for (U i=0;i<8;++i) units[i]=i;
    }
    ~Original() {
        for (auto& item:items) Call(0xa90970,{P(&item.link)});
        Check((Call(0xa90900,{P(&channel)})&255) && channel.prev==&channel);
        Call(0xa901a0,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    void Reserve(U n) { Call(0xa901d0,{0,P(v)},{n}); }
    U Capacity() const { return Call(0xa90f70,{P(v)}); }
    void Insert(const Step& step) {
        U value=P(units+step.id);
        U source=step.alias?v[1]+step.source*4:P(&value);
        U pos=Call(0xa902c0,{P(v),0,step.at});
        if (pos==v[2] && (trial&1)) Call(0xa902d0,{source,0,0,0,P(v)});
        else {
            U result=0;
            Check(Call(0xa90fd0,{0,0,0,0,0,P(v)},{P(&result),pos,source})==P(&result));
            Check(result==v[1]+step.at*4);
        }
    }
    void Publish(U count) {
        for (U i=0;i<4;++i) {
            items[i].ops=ops;
            items[i].index=i;
            items[i].owner=this;
            if (i<3 && ((trial/4)&(1u<<i))) {
                Call(0xa90910,{P(items+i),P(&channel)});
                Check(!(Call(0xa90900,{P(&channel)})&255));
            }
        }
        U first=0,last=0;
        Call(0xa90f90,{P(&first),P(v)});
        Call(0xa90fa0,{P(&last),P(v)});
        Check(Call(0xa90fb0,{0,P(v)})==count && first==v[1] && last==v[2]);
        for (U i=0;i<count;++i) {
            U current=0;
            Call(0xa90170,{P(&current),0,P(&first)});
            Check(current==Call(0xa90180,{P(v),0,i}));
            U p=*reinterpret_cast<U*>(current);
            std::printf(" %u:",*reinterpret_cast<U*>(p));
            Call(0xa8f610,{0,0,0,0,P(&channel)},{p});
        }
        Check(first==last);
    }
};
} // namespace usercreated
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return usercreated::Run<usercreated::Original>(argc,argv);
}
