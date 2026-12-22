#include "blueprint.h"
#include "statvalues.h"
#include "vector_length.h"
#include "../optionsrecords_fixture.h"

namespace optionsrecords {
using bvser32::Word;
using stats32::Text;
static Text& Str(U p) { return *reinterpret_cast<Text*>(p); }
struct Original {
    script32::State vm;
    U values[4]{},keys[4]{};
    Original() {
        bvser32::Redirect();
        blueprint32::Run(vm,script);
    }
    void Insert(int pos,int id,int size) {
        U option[52]{},copy[52]{};
        U v=P(option);
        Call(0xc5e1a0,{},{v});
        stats32::Init(Str(v+4),Name(id).c_str());
        stats32::Init(Str(v+0xa0),Label(id).c_str());
        Word(v+0x4c)=id;
        Word(v+0xcc)=id%3==1;
        blueprint32::Get(P(vm.wrapper),option+25,id%2?"stored":"absent");
        for (int j=0;j<size;++j) {
            int n=id*16+j;
            U choice[16]{},temp[16]{};
            stats32::Init(Str(P(choice)),Label(n).c_str());
            stats32::Init(Str(P(choice)+28),Name(n).c_str());
            choice[14]=n;
            choice[15]=n%2;
            Call(0xc69cb0,{0,0,0,0,0,P(choice)},{P(temp)});
            Call(0xc61530,{},{P(choice)});
            U target=Word(v+0xc0)+(j%3==1?64*j:0);
            Call(0xc66d70,{0,P(temp)},{v+0xbc,target});
            Call(0xc61530,{},{P(temp)});
        }
        Call(0xc69d10,{0,0,0,0,v},{P(copy)});
        Call(0xc66140,{v+0xbc});
        Call(0xc61390,{},{v});
        U result=0;
        Call(0xc66830,{0,0,0,0,0,P(values)},{P(&result),values[1]+pos*208,P(copy)});
        Check(result==values[1]+pos*208);
        Call(0xc61390,{},{P(copy)});
        U row[]{U(id%3),U((id+1)%3),U((id+2)%3)};
        Call(0xc66a40,{0,0,0,0,0,P(keys)},{P(&result),keys[1]+pos*12,P(row)});
        Check(result==keys[1]+pos*12);
    }
    void Erase(int first,int last) {
        U result=0;
        Call(0xc668a0,{},{P(values),P(&result),values[1]+208*first,values[1]+208*last});
        Check(result==values[1]+208*first);
    }
    void Dump() {
        std::printf(" %u/%u",(values[3]-values[1])/208,(keys[3]-keys[1])/12);
        for (auto p=keys[1];p!=keys[2];p+=12)
            std::printf(" %u%u%u",Word(p),Word(p+4),Word(p+8));
        for (auto v=values[1];v!=values[2];v+=208) {
            Item(Str(v+4).c_str(),Str(v+0xa0).c_str(),Word(v+0x4c),Word(v+0xcc)&255);
            std::printf(" %d",int(Call(0x50d8a0,{0,v+0x64})));
            for (U c=Word(v+0xc0);c!=Word(v+0xc4);c+=64)
                Item(Str(c+28).c_str(),Str(c).c_str(),Word(c+56),Word(c+60)&255);
        }
    }
    void Reset() {
        Call(0xc66230,{P(values)});
        Call(0xc66320,{0,0,0,0,P(keys)});
        Check(!values[1] && !values[2] && !values[3] && !keys[1] && !keys[2] && !keys[3]);
        Check(!vm.Top());
    }
};
static void Limit(U function,bool aligned) {
    vector32::captured=false;
    HookJump(0xf0dc2a,aligned?reinterpret_cast<void*>(vector32::CaptureAlignedThrow):
                              reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(function);
    Check(vector32::captured);
    std::puts(vector32::expectedMessage);
}
} // namespace optionsrecords
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace optionsrecords;
    auto result=Run<Original>(argc,argv);
    Limit(0xc66ff0,false);
    Limit(0xc67430,true);
    Limit(0xc677b0,true);
    return result;
}
