#include "skirm_resource.h"
#include "engine_stats.h"
#include "../skirmspend_fixture.h"

namespace skirmspend {
struct Node {
    Node *left=nullptr,*parent=nullptr,*right=nullptr;
    stats32::Text key{};
    U value=0;
    unsigned char color=1,nil=0;
};
static_assert(sizeof(Node)==48);
struct Original {
    skirmres::Original budgets[3];
    U army[0x350/4]{},table[42]{},econ[33]{},brain[0xe0/4]{},stats[11]{};
    U strategy[0xfc/4]{},bases[2][0xc0/4]{},ptr[1]{P(army)},item[0x60/4]{},bp[0x70/4]{};
    U unit[0x900/4]{},m=P(strategy);
    Node end,nodes[2];
    static inline Original* current=nullptr;
    static U __thiscall Economy(void*) { Value(0xec);return P(current->econ); }
    static U __thiscall Stats(void*) { return P(current->stats); }
    static U __thiscall Brain(void*) { return P(current->brain); }
    explicit Original(Data d) {
        current=this;
        auto* sim=budgets[0].sim;
        sim[0x938/4]=P(ptr);sim[0x93c/4]=P(ptr+1);
        table[7]=P(reinterpret_cast<void*>(Brain));
        table[9]=P(reinterpret_cast<void*>(Economy));
        table[21]=P(reinterpret_cast<void*>(Stats));
        table[41]=0x80ba20;
        army[0]=P(table);army[0x268/4]=P(sim);
        Call(0x402ec0,{0,P(army)+0x100});
        Call(0x8a2f60,{P(econ)});
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));
        econ[0]=P(sim);econ[1]=0;
        econ[8]=256;econ[10]=204;econ[12]=20;
        econ[14]=Bits(d.Energy());econ[15]=Bits(d.Mass());
        brain[0x34/4]=P(army);brain[0xd4/4]=m;
        strategy[0x4c/4]=P(brain);strategy[0x7c/4]=budgets[0].m;
        strategy[0x58/4]=P(&end);strategy[0x5c/4]=d.Count();
        end.nil=1;end.left=end.right=end.parent=&end;
        if (d.Count()) {
            end.left=end.parent=nodes;end.right=nodes+1;
            nodes[0].left=nodes[0].parent=&end;
            nodes[0].right=nodes+1;
            nodes[1].left=nodes[1].right=&end;nodes[1].parent=nodes;
        }
        for (U j=0;j<2;++j) {
            auto& n=nodes[j];
            n.value=P(bases[j]);
            n.key.size=std::strlen(Names[j]);
            if (n.key.size<16) {
                n.key.capacity=15;
                std::memcpy(n.key.small,Names[j],n.key.size+1);
            } else {
                n.key.capacity=n.key.size;
                n.key.heap=const_cast<char*>(Names[j]);
            }
            bases[j][0x44/4]=budgets[j+1].m;
            bases[j][0x6c/4]=Bits(d.Weight(j));
            bases[j][0xa0/4]=Bits(float(j));
            bases[j][0xa8/4]=Bits(3.f);
        }
        for (auto& b:budgets) {
            for (U key=0;key<3;++key) {
                b.Add(key,Mass,.125f,6.f+key);b.Add(key,Energy,.15625f,8.f+key);
            }
        }
        item[0x48/4]=P(bp);
    }
    void Initial() {
        Call(0x965c50,{0,0,0,0,0,m});
        Call(0x965d70,{0,0,0,0,0,m},{P(bases[0])});
    }
    void Query() {
        for (auto* s:{"alpha","Alpha","nothing","reserve-lane-long"}) {
            U p=Call(0x960bd0,{0,0,P(s),0,0,m});
            Value(!p?0:p==P(bases[0])?1:2);
        }
        for (auto x:{0.f,-0.f,1.f,2.f}) {
            float v[3]{x,0,3};
            Value(Call(0x960c70,{m,0,0,0,0,P(v)})&255);
        }
    }
    void Weight(const char* name,float delta) { Call(0x966370,{m,0,P(name)},{Bits(delta)}); }
    void Parameters() {
        Call(0x9662c0,{0,0,0,0,m,Mass},{0,Bits(.25f)});
        Call(0x966320,{0,0,0,0,m,Mass},{0,Bits(1.625f)});
        Call(0x966140,{},{m,0,Mass,Bits(-.0625f)});
        Call(0x966200,{},{m,0,Mass,Bits(-1.5f)});
    }
    void Income(float value) {
        float v[3]{value,value*.63f,13.f};
        Call(0x965e90,{0,0,0,0,m},{P(v)});
    }
    void Beat(float value) {
        econ[2]=Bits(value);econ[3]=Bits(value*.317f);econ[4]=Bits(3.f);
        Call(0x8a3530,{},{P(econ)});
    }
    void Charge(float amount,U type,U mode) {
        float v[3]{amount,amount*.71f,27};
        unit[0x880/4]=mode ? P(bases[mode-1]):0;
        unit[0x884/4]=mode==1 ? P(item):0;
        bp[0x68/4]=type;
        Call(0x965fc0,{},{m,P(v),P(unit)});
    }
    void Show() {
        Value(econ[14]);Value(econ[15]);
        for (auto& b:bases) Value(b[0x6c/4]);
        for (auto& b:budgets) {
            for (U r:{Mass,Energy}) {
                for (U key:{0u,1u,2u,Slush}) Value(CallSSE(0x9548a0,{0,0,0,0,0,b.m},{key,r}));
            }
        }
        for (float e:{.01f,250.f}) Value(Call(0x966420,{0,0,0,0,0,m},{Bits(e)})&255);
    }
    void Print() { Call(0x966400,{},{m}); }
    ~Original() {
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});
        Call(0x80af00,{P(stats)+0x14});
        Call(0x80aed0,{0,0,0,0,P(stats)});
        Call(0x402df0,{0,P(army)+0x100});
        Call(0x8a31b0,{0,P(econ)});
    }
};
} // namespace skirmspend

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmres::Register();
    return skirmspend::Cases<skirmspend::Original>(argc,argv);
}
