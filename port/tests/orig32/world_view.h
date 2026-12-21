#pragma once
#include "rule_entities.h"
#include "user_selection.h"
#include "taskcounts.h"
#include "../worldselect_fixture.h"

namespace worldselect {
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
    usercmd32::Database db{0};
    orders32::Unit units[3];
    unitmap32::DB<3> map;
    orders32::SelectionView view{db,driver};
    usercmd32::Queue q[3]{usercmd32::Queue(units[0].Address()),usercmd32::Queue(units[1].Address()),usercmd32::Queue(units[2].Address())};
    usercmd32::Queue f[3]{usercmd32::Queue(units[0].Address()),usercmd32::Queue(units[1].Address()),usercmd32::Queue(units[2].Address())};
    U formation[32]{},controller[0x900/4]{},commands[4]{};
    U Selection() { return view.Address()+0x4cc; }
    U sim[0x940/4]{},region[4]{side|(side<<16),area},cost[4]{side|(side<<16),area};
    U pointers[2]{P(region),P(cost)},rs[2]{P(pointers),P(pointers)},cs[2]{P(pointers+1),P(pointers+1)};
    U catalog[5]{0,P(rs),P(rs+2),P(cs),P(cs+2)},owner=P(catalog);
    Original(Data& data,U rules) {
        Word(0x18ca52c)=P(sim);
        sim[0x92c/4]=P(&owner);
        region[3]=P(data.regions.data());
        cost[3]=P(data.costs.data());
        Call(0x7f0970,{P(send),P(&manager)});
        view.data[0x30/4]=rules;
        view.data[0x60/4]=P(map.head);
        view.data[0x64/4]=3;
        for (U i=0;i<3;++i) {
            units[i].Init(i+12);
            units[i].data[0xc/4]=view.Address();
            map.nodes[i].key=12+i;
            map.nodes[i].value=units[i].Address();
        }
        view.data[0x41c/4]=P(formation);
        controller[0x7d0/4]=view.Address();
        driver.Set(42,0,1);
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Apply(const Plan& p) {
        std::memcpy(view.data+0x510/4,p.cursor,12);
        for (U i=0;i<4;++i) {
            U constant[15]{i+42,~0u,0x3f800000};
            constant[7]=Call(0x5b6f60,{0,view.data[0x30/4]},{i});
            constant[14]=15;
            commands[i]=db.Create(P(constant),true,1);
            U target[6]{2};
            std::memcpy(target+3,p.target[i],12);
            Call(0xaa7360,{},{commands[i],2,p.types[i]});
            Call(0xaa72e0,{},{commands[i],2,P(target)});
        }
        for (U i=0;i<3;++i) {
            auto& src=p.units[i];
            auto& data=units[i].data;
            data[0x1ac/4]=Call(0x5b6f60,{0,view.data[0x30/4]},{src.category});
            data[0x288/4]=src.move;
            data[0x28c/4]=src.path;
            data[0x670/4]=src.fire;
            std::memcpy(data+0x80/4,src.position,12);
            data[0x15c/4]=src.dead?0x100:0;
            if (src.queued) {
                data[0x680/4]=q[i].Address();
                for (U j=0;j<src.count;++j) q[i].Add(commands[src.orders[j]],3,~0u);
            }
            if (src.factory) {
                data[0x688/4]=f[i].Address();
                f[i].Add(commands[3],3,~0u);
            }
            if (src.selected) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{Selection(),units[i].Address()});
            }
        }
    }
    U Mask(U selection) {
        U head=Word(selection+4),mask=0;
        for (U p=Word(head);p!=head;Call(0x74dd60,{0,0,P(&p)}))
            mask|=1u<<(Word(Word(p+16)+0x1a0)-12);
        return mask;
    }
    struct Selected {
        U data[3]{};
        U Address() { return P(data); }
        Selected() { Call(0x9c5d40,{0,0,0,0,Address()}); }
        ~Selected() { Call(0x9c2560,{Address()}); }
    };
};
} // namespace worldselect
