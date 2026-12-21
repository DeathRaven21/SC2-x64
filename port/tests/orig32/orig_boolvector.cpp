#include "bvser.h"
#include "statvalues.h"
#include "../boolvector_fixture.h"

namespace boolvector {
using namespace bvser32;
struct Original {
    U type,indexed;
    U v[5]{};
    Original() {
        Redirect();
        Call(0xb5e520);
        Call(0x1075a80);
        type=Lookup(0x154b12c);
        Check(type==0x1939c18 && Word(type+8)==20 && Word(type+20)==0x71ab50 && Word(type+28)==0x71aa40);
        U name=Call(Slot(type,3),{0,type});
        Check(Call(0xb5c9c0,{},{name})==type && !Call(Slot(type,7),{0,type}));
        indexed=Call(Slot(type,6),{0,type});
        Check(indexed==type+0x64 && !Lookup(0x154b160) && !Call(0x71b770));
        std::printf("%s %d\n",reinterpret_cast<const char*>(name),int(Word(type+12)));
    }
    ~Original() {
        if (v[2]) Call(0xbbc8a0,{},{v[2]});
        for (bool scalar:{true,false}) {
            U raw[26]{};
            Call(0xb5cb00,{0,P(raw)});
            raw[0]=Word(type);
            raw[25]=Word(indexed);
            if (scalar) Call(Slot(type,2),{0,P(raw)},{0});
            else Call(0x71b180,{0,0,0,0,P(raw)});
            Check(raw[0]==0x131f4a4);
        }
        Call(0x10aa930);
        Call(0x10aa960);
        Check(Word(type)==0x131f4a4);
    }
    void Verify(bool fill) {
        Check(Call(Slot(indexed,1),{0,indexed},{P(v)})==Length());
        U first[2]{};
        Check(Call(0x71acb0,{P(first),P(v)})==P(first) && first[0]==v[2] && !first[1]);
        for (U i=0;i<Length();++i) {
            U pos[2]{},ref[2]{};
            Call(0x71ace0,{P(first),0,0,0,P(pos)},{i});
            Check(pos[0]==v[2]+4*(i/32) && pos[1]==i%32);
            Check(Call(Slot(indexed,0),{0,indexed},{P(ref),P(v),i})==P(ref));
            // The indexed slot returns the address of a temporary proxy.
            // Check its identity only and use the explicit cursor for data.
            Check(ref[0] && !ref[1]);
            Check(Call(0x71b150,{P(pos),0,0,0,P(ref)})==P(ref) && ref[0]==P(pos) && !ref[1]);
            if (fill) {
                U mask=1u<<pos[1];
                if (Bit(i)) Word(pos[0])|=mask;
                else Word(pos[0])&=~mask;
            }
            Check(bool(Call(0x71acc0,{P(pos)})&255)==Bit(i));
            Check(bool(Call(0x71ac00,{P(v)},{i})&255)==Bit(i));
        }
    }
    void Save(FILE* file,U n) {
        Writer out(file);
        for (trial=0;trial<n;++trial) {
            Call(0x71abe0,{Length()+5,P(v)});
            Call(Slot(indexed,2),{0,indexed},{P(v),Length()});
            Verify(true);
            U ref[]{P(v),type};
            stats32::Text text{};
            Call(Slot(type,4),{0,type},{P(&text),P(ref)});
            Text(stats32::Take(text),v);
            out.Write(type,v);
        }
    }
    void Load(FILE* file,U n) {
        Reader in(file);
        for (trial=0;trial<n;++trial) {
            in.Read(type,v);
            Verify(false);
        }
    }
};
} // namespace boolvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    abilityvec::Cases<boolvector::Original,1>(argc>1 ? std::atoi(argv[1]):512,"boolvector32.tmp",0);
}
