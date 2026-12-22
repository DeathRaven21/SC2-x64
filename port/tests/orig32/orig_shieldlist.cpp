#include "sti_entity_support.h"
#include "unit_runtime.h"
#include "pointer_slot.h"
#include "../shieldlist_fixture.h"

namespace shieldlist {
using namespace bvser32;
struct Proxy {
    U data[0x370/4]{0x138416c};
    Proxy() { data[0x34/4]=0x1384224; }
};
struct Original : sti32::EntitySetup {
    Proxy records[3];
    U type,ptr,list;
    Original() {
        Call(0x1066240);
        unit32::RegisterUnits(false,true,false);
        for (U f:{0x1080f40,0x1080f60,0x1080f80,0x1081120,0x107ffe0,0xb661b0}) Call(f);
        type=Call(0x880780);
        Check(type==Lookup(0x155d0d4));
        for (U obj:{P(records),0u}) {
            U out[2]{};
            Check(Call(0x886b30,{obj,0,0,0,P(out)})==P(out));
            Check(out[0]==obj && out[1]==type);
        }
        ptr=Call(0x8826f0);
        Check(ptr==bptest::Describe(0x155d188,4));
        list=bptest::Describe(0x155d200,12);
        Call(0x885180,{ptr});
        bptest::TestPointerSlot(ptr,type,records,0x885400,0x885410,0x88a6a0);
        U value=P(records),slot[]{P(&value),ptr},ref[]{value,type};
        Check(Call(0x886c90,{P(slot)})==slot[0] && Call(0x88ce00,{},{P(ref)})==value);
        bptest::ReleaseType(ptr);
        bptest::ReleaseType(list);
    }
    ~Original() {
        for (U f:{0x10b1ed0,0x10b1ff0,0x10b1f30,0x10b2170}) Call(f);
    }
    static void Append(U* items,Proxy* obj) {
        U head=items[1],old=Word(head+4),p=P(obj);
        U node=Call(0x868b80,{},{head,old,P(&p)});
        Call(0x868be0,{0,P(items)});
        Word(head+4)=Word(old)=node;
    }
    void Save(FILE* f,U n) {
        Writer a(f);
        for (auto& obj:records) {
            U ref[]{P(&obj),type};
            Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        }
        for (U i=0;i<n;++i) {
            U items[]{0,Call(0x8679b0),0},owner[2]{};
            for (U j=0;j<Count(i);++j) Append(items,Item(records,i,j));
            bptest::Lexical(list,P(items));
            a.Write(list,items);
            Check(Call(0x88a880,{P(owner),P(Item(records,i,7))},{P(&a)})==P(&a));
            Call(0x867770,{P(items)});
        }
    }
    void Load(FILE* f,U n) {
        Reader a(f);
        for (auto& obj:records) {
            U ref[]{P(&obj),type};
            Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
        }
        U items[]{0,Call(0x8679b0),0};
        Append(items,records);
        for (U i=0;i<n;++i) {
            a.Read(list,items);
            Check(items[2]==Count(i));
            U prev=items[1];
            for (U j=0;j<Count(i);++j) {
                U node=Word(prev);
                Check(node!=items[1] && Word(node+4)==prev && Word(node+8)==P(Item(records,i,j)));
                prev=node;
            }
            Check(Word(prev)==items[1] && Word(items[1]+4)==prev);
            U owner[2]{},value=P(records);
            if (i%2) Check(Call(0x8865e0,{P(owner),P(&a),0,0,0,P(&value)})==P(&a));
            else Check(Call(0x88a820,{P(owner),0,0,0,P(&a),P(&value)})==P(&a));
            Check(value==P(Item(records,i,7)));
        }
        Call(0x867770,{P(items)});
    }
};
} // namespace shieldlist

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<shieldlist::Original>(argc>1?std::atoi(argv[1]):512,"shieldlist32.tmp");
}
