#include "user_order.h"
#include "script_state.h"
#include "spatial_entities.h"
#include "../userorders_fixture.h"

namespace userorders {
using bvser32::Word;
struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager*,U* message) {
            Wire(reinterpret_cast<const char*>(message[0]),message[1]-message[0]);
        }
    } manager;
    U send[2]{};
    local32::Driver driver{P(send),1};
    usercmd32::Database db;
    orders32::Unit units[3];
    unitmap32::DB<3> map;
    orders32::View view{db,driver};
    usercmd32::Queue q{units[0].Address()},alt{units[0].Address()},q2{units[1].Address()};
    usercmd32::Queue factory{units[0].Address()};
    static void __cdecl Observe(U vec) {
        Show(0xc01);
        for (U i=Word(vec);i<Word(vec+4);i+=4) Show(Word(Word(i)+0x1a8));
    }
    explicit Original(const Sample& s) : db(s.source) {
        Call(0x7f0970,{P(send),P(&manager)});
        for (U i=0;i<3;++i) {
            units[i].Init(12+i);
            map.nodes[i].key=12+i;
            map.nodes[i].value=units[i].Address();
        }
        units[2].data[0]=0x139f18c;
        view.data[0x60/4]=P(map.head);
        view.data[0x64/4]=3;
        units[0].data[0x680/4]=s.missing?0:q.Address();
        units[0].data[0x684/4]=s.mobile?alt.Address():0;
        units[0].data[0x688/4]=s.missing?0:factory.Address();
        units[1].data[0x680/4]=q2.Address();
        for (auto& entry:units) {
            U object=entry.Address();
            auto get=[&](U offset) { return Call(Word(Word(object)+offset),{0,object}); };
            Show(get(0x08)==object);Show(get(0x0c)==object);
            for (U slot=0x14;slot<=0x28;slot+=4) {
                U result=get(slot);
                Show(!result ? 0 : result==q.Address() ? 1 : result==alt.Address() ? 2 :
                     result==factory.Address() ? 3 : result==q2.Address() ? 4 : 5);
            }
        }
        if (s.initial) {
            U ids[501]{};
            q.Apply(ids,s.initial);
            alt.Apply(ids,s.initial);
            factory.Apply(ids,s.initial);
        }
    }
    void Read(usercmd32::Queue& queue) {
        auto v=queue.Commands();
        Show((Word(v+4)-Word(v))/8);
        U c=queue.Last();
        Show(c?Word(c+0xb0):~0u);
    }
    void Submit(const Sample& s,const Order& o,U k) {
        view.flag=0;
        driver.Set(s.beat+k,0,1);
        view.data[0x4c0/4]=o.observer?~0u:0;
        view.army[0x18c/4]=o.ignore;
        view.army[0x1ec/4]=o.limits;
        float zone[6]{125,121,0,o.radius,3,6};
        std::memcpy(view.army+0x1e4/4,zone,8);
        std::memcpy(view.army+0x1f0/4,zone+3,12);
        std::memcpy(units[1].data+0x80/4,o.position,12);
        orders32::Selection selected;
        for (U i=0;i<o.count;++i) selected.Append(units[i].Address());
        if (o.expired) selected.Append(0);
        cmd32::Command cmd(o.type);
        cmd.values[4]=o.target;
        cmd.values[5]=o.known?o.id:45;
        std::memcpy(cmd.values+6,o.position,12);
        if (o.factory) Call(0xaa17d0,{},{selected.Address(),P(&cmd),o.clear});
        else view.Submit(selected,cmd,o.clear,o.immediate);
        Show(view.flag);Show(selected.data[2]);Show(Word(db.Address()+0xcbc));
        Read(q);Read(alt);Read(q2);Read(factory);
        U c=db.Find((s.source<<24)|k);
        if (c) {
            Show(Word(c+4));Show(Word(c+0xed)&255);
            Show(Call(0xaa69c0,{0,0,c}));Show(Call(0xaa6880,{0,0,0,0,0,c}));
            for (auto& unit:units) Show(Call(0xaa6b70,{},{c,unit.Address()})&255);
            if (k%12==0) {
                Call(0xaa1a30,{0,0,0,0,3,c});
                Show(Call(0xaa69c0,{0,0,c}));
                Call(0xaa1a60,{0,0,0,0,2,c});
                Call(0xaa1ee0,{0,0,0,0,4,c});
                U data[]={31|(43<<16),31|(43<<16)};
                U cells[]={P(data),P(data+2),P(data+2),P(data)};
                float point[]={77,1,-15};
                Call(0xaa1f10,{0,0,0,0,P(point),P(cells)},{c});
                Show(Call(0xaa69c0,{0,0,c}));Show(Call(0xaa6880,{0,0,0,0,0,c}));
                U result=Call(0xaa6920,{0,0,0,0,0,c});
                Show((Word(result+4)-Word(result))/4);
                U target[6]{};
                Call(0xaa6780,{c},{P(target)});
                Show(target[0]);Show(target[3]);
                Call(0x659980,{0,P(target)});
            }
        }
        if (k%12==9 && !s.missing) {
            view.flag=0;
            Call(0xaa2040,{},{selected.Address()});
            Show(view.flag);Read(q);Read(q2);
        }
    }
};
} // namespace userorders

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    spatial32::Prepare();
    clients::Init();
    Call(0x10671e0); // The missing-entity position is initialized to a NaN triple.
    HookJump(0xa3d350,reinterpret_cast<void*>(&userorders::Original::Observe));
    return userorders::Run<userorders::Original>(argc,argv);
}
