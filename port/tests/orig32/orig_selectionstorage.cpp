#include "bvser.h"
#include "statvalues.h"
#include "hud_cleanup.h"
#include "vector_length.h"
#include "../selectionstorage_fixture.h"

namespace selectionstorage {
using bvser32::Word;
struct Original {
    U rows[4]{},units[Units][0x200/4]{};
    static constexpr U offsets[]{12,48,76,104,132};
    static void Initialize() {
        bvser32::Redirect();
        hud32::Cleanup(0xbe83f0,{{0xbe857c,0xbe83d0},{0xbe8673,0xbe83d0}});
        hud32::Cleanup(0xbe8b00,{{0xbe8b7c,0xbe6430}});
        hud32::Cleanup(0xbe8e40,{{0xbe8ed7,0x9cc3a0}});
        hud32::Cleanup(0xbe8ff0,{{0xbe906c,0xbe6430}});
    }
    Original() {
        rows[1]=rows[2]=rows[3]=~0u;
        Call(0xbe8020,{P(rows)});
        Check(!rows[1] && !rows[2] && !rows[3]);
        for (U i=0;i<Units;++i) units[i][0x1a8/4]=i;
    }
    ~Original() {
        Call(0xbe8030,{P(rows)});
        Check(!rows[1] && !rows[2] && !rows[3]);
        for (auto& unit:units) Check(!unit[2]);
    }
    void Reserve(U count) {
        Check((Call(0xbe8290,{0,0,0,0,count,P(rows)})&255)==1);
        Check(Capacity()==count && !Size());
    }
    U Size() { return Call(0xbe8060,{P(rows)}); }
    U Capacity() { return Call(0xbe8190,{0,P(rows)}); }
    U At(U i) { return Call(0xbe8080,{i,P(rows)}); }
    void Push(U id,U mask) {
        U data[Stride/4]{};
        U source=P(data);
        Check(Call(0xbe6390,{},{source})==source);
        for (U i=0;i<Units;++i) if (mask&(1u<<i)) {
            U pair[3]{};
            Call(0x9c5d70,{0,0,0,0,P(pair)},{source,P(units[i])});
        }
        data[10]=id;
        data[11]=mask;
        for (U i=0;i<5;++i)
            stats32::Init(*reinterpret_cast<stats32::Text*>(source+offsets[i]),Label(id,i).c_str());
        Call(0xbe8090,{P(rows)},{source});
        Call(0xbe8da0,{source});
    }
    void Clone(U pos,U src) { Call(0xbe83f0,{},{P(rows),At(pos),At(src)}); }
    void Erase(U first,U last) {
        U it=0,base=At(first);
        Call(0xbe8220,{},{P(rows),P(&it),base,At(last)});
        Check(it==base);
    }
    void DumpRow(U p) {
        U id=Word(p+40),mask=0;
        for (U i=0;i<5;++i) {
            auto& value=*reinterpret_cast<stats32::Text*>(p+offsets[i]);
            Check(Label(id,i)==std::string(value.c_str(),value.size));
        }
        U head=Word(p+4);
        for (U node=Word(head);node!=head;Call(0x9cc9b0,{0,0,P(&node)}))
            mask|=1u<<Word(Word(node+16)-8+0x1a8);
        Check(mask==Word(p+44));Row(id,mask);
    }
    void Dump() {
        auto vector=P(rows);
        U first=0,end=0;
        Call(0xbe8040,{P(&first),vector});Call(0xbe8050,{P(&end),vector});
        Check(first==rows[1] && end==rows[2]);
        Check(Call(0xbe8830,{P(&end),0,P(&first)})==Size());
        U it=0;Call(0xbe8370,{P(&it),first});
        for (U i=0;Call(0xbe8170,{P(&it),0,P(&end)});++i) {
            Check(Call(0xbe8140,{P(&it)})==At(i) && Call(0xbe8380,{P(&it)})==it);
            DumpRow(it);
            if (i%3==0) Call(0xbe8150,{P(&it)});
            else if (i%3==1) Call(0xbe8390,{P(&it)});
            else {
                U saved=0;
                Call(0xbe8160,{P(&saved),0,P(&it)});
                Check(saved==At(i));
            }
        }
        Check(Call(0xbe83a0,{P(&it),0,P(&end)}));
        Call(0xbe83b0,{P(&it)},{first});
        Call(0xbe8860,{P(&it),3});Call(0xbe8870,{P(&it),2});
        Check(it==At(5));
        U result=0;
        Call(0xbe8800,{P(&result),1},{P(&it)});
        Check(result==At(6));
        Call(0xbe8820,{P(&it),first});Check(it==first);
    }
    void Copies(U turn) {
        U data[4*Stride/4]{},base=P(data);
        auto at=[&](U i){return base+i*Stride;};
        constexpr U copy[]{0xbe8bc0,0xbe8ef0,0xbe8fc0};
        Check(Call(copy[turn%3],{0,0,base},{At(0),At(4)})==at(4));
        Call(0xbe8c30,{},{at(0),at(3),at(4),0});
        Call(0xbe88b0,{},{at(1),at(3),at(0)});
        Call(0xbe8bf0,{at(3),0,0,0,0,at(4)},{At(5)});
        for (U i=0;i<4;++i) DumpRow(at(i));
        Call(0xbe8910,{at(0),0,0,0,0,at(4)});
        Call(0xbe88e0,{0,0,At(2)},{at(0),4});
        for (U i=0;i<4;++i) DumpRow(at(i));
        Call(0xbe8ba0,{at(0),0,0,0,0,at(4)});
        Call(0xbe8d90,{base,At(6)});
        DumpRow(base);
        if (turn%2) Check(Call(0xbe8fb0,{0,0,0,0,base})==base);
        else Call(0xbe8fa0,{base});
        for (U fn:{0xbe8d00,0xbe8d30,0xbe8d60}) {
            Call(0x9ca190,{0,base});
            Check(Call(fn,{base},{At(1)})==base);
            Check(Call(fn,{base},{base})==base);
            Check(Word(base+8)==Word(At(1)+8));
            Call(0x9ca100,{0,base});
        }
    }
    static void Limits() {
        Check(Call(0xbe83c0)==0x1999999 && Call(0xbe8850)==0x1999999);
        Check(Word(0xbe8453)==0x1999999);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0xbe8710);
        Check(vector32::captured);
    }
};
} // namespace selectionstorage

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return selectionstorage::Run<selectionstorage::Original>(argc,argv);
}
