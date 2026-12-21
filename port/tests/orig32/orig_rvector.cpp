#include "bvser.h"
#include "statvalues.h"
#include "../rvector_fixture.h"

namespace rvector {
using bvser32::Word;
using bvser32::Slot;
using Vector=stats32::Vector<stats32::Text>;
static U type,indexed,element;
static void Init() {
    bvser32::Redirect();
    Call(0xb5ea60);
    Call(0x1068a30);
    element=bvser32::Lookup(0x152f5a8);
    type=bvser32::Lookup(0x1535450);
    Check(element && type==0x1937c00 && Word(type+8)==16 && Word(type+0x14) && Word(type+0x1c));
    U name=Call(Slot(type,3),{0,type});
    Check(Call(0xb5c9c0,{},{name})==type && !Call(Slot(type,7),{0,type}));
    indexed=Call(Slot(type,6),{0,type});
    Check(indexed==type+0x64);
    std::printf("%s %d\n",reinterpret_cast<const char*>(name),int(Word(type+12)));
}
static void Finish() {
    U raw[26]{};
    Call(0xb5cb00,{0,P(raw)});
    raw[0]=Word(type);
    raw[25]=Word(indexed);
    Check(Call(Slot(type,2),{0,P(raw)},{0})==P(raw) && raw[0]==0x131f4a4);
    Call(0x109ea20);
    Call(0x109ea50);
    Check(Word(type)==0x131f4a4 && Word(0x18f8480)==0);
}
static stats32::Text& Element(Vector& v,U i) {
    U ref[2]{},copy[2]{};
    Check(Call(Slot(indexed,0),{0,indexed},{P(ref),P(&v),i})==P(ref));
    Check(ref[0]==P(v.begin+i) && ref[1]==element);
    Check(Call(0x560800,{ref[0],0,0,0,P(copy)})==P(copy));
    Check(copy[0]==ref[0] && copy[1]==ref[1]);
    return v.begin[i];
}
static void RoundTrip(FILE* f,U n) {
    Vector data{},other{};
    auto size=[&] { return Call(Slot(indexed,1),{0,indexed},{P(&data)}); };
    {
        bvser32::Writer out(f);
        for (trial=0;trial<n;++trial) {
            U length=(trial*11)%17;
            if (trial%2) Call(Slot(indexed,2),{0,indexed},{P(&data),length});
            else Call(0x560410,{0,0,0,0,0,P(&data)},{length});
            Check(size()==length);
            for (U j=0;j<length;++j) {
                auto s=Sample(trial,j);
                Call(0x405770,{0,P(&Element(data,j))},{P(s.data()),U(s.size())});
            }
            if (trial==1) Call(0x560d50,{0,P(&data)},{58});
            if (trial%2) {
                Call(0x560830,{P(&data),0,P(&other)});
                Check(!size());
                Call(0x5608c0,{P(&other),0,P(&data)});
            }
            U ref[]{P(&data),type};
            stats32::Text text{};
            Call(Slot(type,4),{0,type},{P(&text),P(ref)});
            Lexical(stats32::Take(text),&data,length);
            out.Write(type,&data);
        }
    }
    std::rewind(f);
    {
        bvser32::Reader in(f);
        for (trial=0;trial<n;++trial) {
            in.Read(type,&data);
            U length=(trial*11)%17;
            Check(size()==length);
            for (U j=0;j<length;++j) {
                auto& t=Element(data,j);
                Check(std::string(t.c_str(),t.size)==Sample(trial,j));
            }
        }
    }
    Call(Slot(indexed,2),{0,indexed},{P(&data),0});
    if (data.begin) Call(0xbbc8a0,{},{P(data.begin)});
}
} // namespace rvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return rvector::Run(argc>1?unsigned(std::atoi(argv[1])):512,"rvector32.tmp");
}
