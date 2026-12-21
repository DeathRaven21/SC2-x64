#include "sti_strings.h"

namespace stistr {
using namespace sti32::strings;

struct Original {
    U type;
    Original() {
        bvser32::Redirect();
        Call(0xb5ea60);
        type=Register();
        for (U k=0;k<6;++k) Check(!Word(type+0x48+4*k));
        PrintType();
        Call(0x60b650,{type});
        Check(!Word(type+0x50) && !Word(type+0x5c));
        Call(0x60b660,{type});
        Enable(type);
        PrintType();
        U ref[2]{};
        Call(0x60bc60,{},{P(ref)});
        Check(ref[0] && ref[1]==type && Call(0x611740,{},{P(ref)})==ref[0]);
        auto& m=*reinterpret_cast<RawMap*>(ref[0]);
        Fill(m,13);
        Call(0x60bd00,{},{ref[0]});
        Call(0x60bd00,{},{0});
        RawMap placed{};
        Check(Call(0x60bd40,{},{P(ref),P(&placed)})==P(ref) && ref[0]==P(&placed) && ref[1]==type);
        Fill(placed,9);
        Call(0x60bdc0,{},{P(&placed)});
        Check(!placed.head && !placed.count);
        Check(Call(0x60bd40,{},{P(ref),0})==P(ref) && !ref[0] && ref[1]==type);
    }
    ~Original() {
        U data[25]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x60e560,{0,P(data)},{0});
        Check(data[0]==0x131f4a4);
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x60dee0,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4);
        Finish();
    }
    void PrintType() {
        U name=Call(Slot(type,3),{0,type});
        Check(name && Call(0xb5c9c0,{},{name})==type);
        Check(!Call(Slot(type,6),{0,type}));
        std::printf("%s %u ",reinterpret_cast<const char*>(name),Word(type+12));
        for (U k=0;k<6;++k) std::printf("%u",unsigned(bool(Word(type+0x48+4*k))));
        std::puts("");
    }
    void Erase(RawMap& m,U i) {
        auto expected=Expected(i);
        while (!expected.empty()) {
            U n=U(expected.size()),k=(7*i+3)%n,span=1+(i+n)%(n-k);
            U first=Word(m.head);
            for (U j=0;j<k;++j) Call(0x60cbe0,{0,0,P(&first)});
            U last=first;
            for (U j=0;j<span;++j) Call(0x60cbe0,{0,0,P(&last)});
            U result=0;
            Check(Call(0x60cfd0,{0,0,0,0,P(&m),P(&result)},{first,last})==P(&result));
            Check(result==last);
            auto begin=std::next(expected.begin(),k);
            expected.erase(begin,std::next(begin,span));
            Verify(m,expected);
        }
    }
    void Save(FILE* f,U n) {
        std::vector<RawMap> maps(n);
        bvser32::Writer a(f);
        for (U i=0;i<n;++i) {
            auto& m=maps[i];
            Init(m,i);
            Fill(m,i);
            if (i&1) Call(0x60b5f0,{},{P(&a),P(&m),1,0});
            else a.Write(type,&m);
            Raw(f,i);
            for (U j=0;j<3;++j) {
                U owner[2]{};
                Shared p{j==2 ? 0:P(&m),0};
                if (j==1) Call(0x610e30,{P(&p),P(owner),0,0,0,P(&a)});
                else Check(Call(j==0 ? 0x6109a0:0x6113d0,{P(&p),P(owner)},{P(&a)})==P(&a));
            }
        }
        for (U i=0;i<n;++i) {
            Erase(maps[i],i);
            Drop(maps[i],i);
        }
    }
    void Load(FILE* f,U n) {
        RawMap m{};
        Init(m,1);
        Fill(m,4);
        bvser32::Reader a(f);
        Shared previous{};
        for (U i=0;i<n;++i) {
            if (i&1) Call(0x60b460,{},{P(&a),P(&m),1,0});
            else a.Read(type,&m);
            Verify(m,Expected(i));
            U ref[]{P(&m),type};
            reftest::Text result;
            Call(Slot(type,4),{0,type},{P(&result),P(ref)});
            Print(std::string(reftest::Data(result),result.size),m.count);
            Call(0x60b460,{},{P(&a),P(&m),1,0});
            Verify(m,Expected(i));
            U owner[2]{};
            Shared one{1,1},two{},copy{};
            Call(0x609c70,{P(&one)});
            Check(!one.ptr && !one.control);
            Check(Call(0x610810,{P(owner),P(&one),0,0,P(&a)})==P(&a));
            Call(0x610e20,{P(owner),P(&two)},{P(&a)});
            Check(one.ptr && one.ptr==two.ptr && one.control && one.control==two.control);
            Verify(*reinterpret_cast<RawMap*>(one.ptr),Expected(i));
            for (U fn:{0x611430,0x6114a0,0x60d8b0}) Check(Call(fn,{P(&one)})==one.ptr);
            Shared owned{};
            auto before=Word(one.control+4);
            Call(0x611780,{P(&owned),P(&one)});
            Check(owned.ptr==one.ptr && owned.control==one.control && Word(one.control+4)==before+1);
            Call(0x6124c0,{P(&owned)});
            Check(Word(one.control+4)==before);
            Call(0x611400,{P(&one),0,0,0,P(&copy)});
            Check(copy.ptr==one.ptr && copy.control==one.control);
            Call(0x6114f0,{P(&previous),P(&copy)});
            Release(copy);
            Check(Call(0x611250,{},{P(&a),P(&two),P(owner)})==P(&a));
            Check(!two.ptr && !two.control);
            Release(one);
        }
        Release(previous);
        Call(0x60bf10,{P(&m)});
        Verify(m,{});
        Drop(m,0);
    }
};
} // namespace stistr

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<stistr::Original>(argc>1 ? std::atoi(argv[1]) : 256,"stistrings32.tmp");
}
