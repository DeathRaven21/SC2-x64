#include "statvalues.h"
#include "script_state.h"
#include "../researchbuff_fixture.h"
#include <cstring>
#include <vector>

namespace researchbuff {
static U& Word(U address) { return *reinterpret_cast<U*>(address); }
static auto& Text(U address) { return *reinterpret_cast<stats32::Text*>(address); }
struct Original {
    static constexpr U map=0x18f473c;
    script32::State ui;
    const U mode;
    explicit Original(U i):mode(i%3) {
        if (mode==0) Check(Call(0xc02e30,{},{map})==map);
        if (mode==1) Check(Call(0xc03130,{0,0,0,0,map})==map);
        if (mode==2) Call(0xc034f0,{0,0,0,0,map});
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        Check(Call(0xc03420)==0xffffffffu/48 && Call(0xc03ae0)==0xffffffffu/48);
    }
    ~Original() {
        if (mode==0) Call(0xbf84d0,{},{map});
        if (mode==1) Call(0xc02e90,{map});
        if (mode==2) Call(0xc03330,{map});
        Check(!Word(map+4) && !Word(map+8) && !ui.Top());
    }
    U Size() const { return Word(map+8); }
    U End() const {
        U it=0;
        Call(0xc02ec0,{P(&it),map});
        Check(it==Word(map+4) && it==Call(0xc03570,{map}));
        Check(Call(0xc03320,{map})==it+4 && Call(0xc035d0,{map})==it+8);
        return it;
    }
    U Begin() const {
        U it=0;
        Call(0xc03160,{P(&it),map});
        Check(it==Word(End()));
        return it;
    }
    void Insert(U k,U value) {
        Check(!ui.Run(Source(k,value).c_str(),"@buff"));
    }
    void Pair(const std::string& a,const std::string& b) {
        const char* args[]{a.c_str(),b.c_str()};
        stats32::Text values[2]{};
        Check(Call(0xc03df0,{},{P(values),P(args)})==P(values));
        StringPair(stats32::Take(values[0]),stats32::Take(values[1]));
    }
    std::string Expand(const std::string& key) {
        U input[7]{};
        stats32::Text result{};
        stats32::Init(Text(P(input)),Template(key).c_str());
        Call(0xc016d0,{},{P(&result),input[0],input[1],input[2],input[3],input[4],input[5],input[6]});
        Check(!ui.Top());
        return stats32::Take(result);
    }
    void Copy(U item,U k) {
        U node[16]{},temp=P(node)+12;
        Check(Call(0xc03f60,{},{temp,item+12})==temp);
        Check(!std::strcmp(Text(temp).c_str(),Text(item+12).c_str()));
        Check(!std::memcmp(reinterpret_cast<void*>(temp+28),reinterpret_cast<void*>(item+40),12));
        Call(0x4267e0,{0,temp+28});
        Check(ui.Top()==1);
        Call(0x426690,{},{ui.Get(),1});
        constexpr U destroy[]{0xc03d20,0xc04060,0xc040b0,0xc040f0};
        auto out=Call(destroy[k%4],{},{P(node)});
        if (k%4==2) Check(out==P(node));
        Check(!Word(temp+28) && !Text(temp).size && Text(temp).capacity==15 && !ui.Top());
    }
    void Dump() {
        auto begin=Begin(),end=End(),root=Word(end+4);
        Check(Call(0xc03cf0,{root})==begin && Call(0xc03cd0,{root})==Word(end+8));
        std::printf("[%u ",Size());
        U i=0;
        for (U it=begin;it!=end;) {
            Check(i<Size());
            Check(Call(0xc03050,{P(&it),0,P(&end)})==1 && !Call(0xc033d0,{P(&it),0,P(&end)}));
            Check(Call(0xc033d0,{P(&it),0,P(&it)})==1 && !Call(0xc03050,{P(&it),0,P(&it)}));
            Check(Call(0xc033e0,{P(&it)})==it);
            for (U offset:{0xc03040u,0xc033c0u}) Check(Call(offset,{P(&it)})==it+12);
            for (U offset:{0xc03100u,0xc03410u}) Check(Call(offset,{it})==it+12);
            Check(Call(0xc030f0,{it})==it+61 && Call(0xc033f0,{it})==it+60);
            Check(Call(0xc03120,{it})==it+8 && Call(0xc03400,{it})==it+4);
            Copy(it,i);
            const char* key=Text(it+12).c_str();
            std::printf("%s:%s ",key,Expand(key).c_str());
            if (i&1) {
                U was=0,old=it;
                Check(Call(0xc03b00,{0,0,P(&it),0,P(&was)})==P(&was) && was==old);
            } else Check(Call(0xc03d70,{0,0,0,0,P(&it)})==P(&it));
            ++i;
        }
        Check(i==Size());
        U it=end;
        for (U k=0;k<i;++k) {
            Check(Call(k&1?0xc033b0:0xc03710,{0,0,0,0,P(&it)})==P(&it));
            std::printf("%s ",Text(it+12).c_str());
        }
        Check(it==begin);
        std::printf("] ");
    }
    void Lookup(const std::string& key) {
        stats32::Text text{};
        stats32::Init(text,key.c_str());
        U low=0,found=0;
        Check(Call(0xc03170,{map,0,0,0,P(&low),P(&text)})==P(&low));
        Check(Call(0xc02fd0,{P(&text),0,0,0,map},{P(&found)})==P(&found));
        std::printf("%s/%s ",low==End()?"-":Text(low+12).c_str(),
                    found==End()?"-":Expand(key).c_str());
        stats32::Take(text);
    }
    void Erase(U first,U last) {
        std::vector<U> nodes;
        for (U it=Begin();it!=End();Call(0xc03d90,{0,0,P(&it)})) nodes.push_back(it);
        nodes.push_back(End());
        U out=0;
        Check(Call(0xc03430,{0,0,0,0,map,P(&out)},{nodes[first],nodes[last]})==P(&out));
        Check(out==nodes[last]);
        std::printf("erase:%s ",out==End()?"-":Text(out+12).c_str());
    }
    void Clear() { Call(0xc03a00,{map}); }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    Call(0x1091590);
    return researchbuff::Run<researchbuff::Original>(argc,argv);
}
