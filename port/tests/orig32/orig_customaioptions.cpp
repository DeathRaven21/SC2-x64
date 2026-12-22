#include "custom_ai_options.h"
#include "vector_length.h"

namespace customaioptions {
struct Original {
    U range[6]{},selection[18]{};
    Tree a=Tree::Floats(P(range)+0xc);
    Tree b=Tree::Integers(P(selection)+0x3c);
    Original() {
        Check(Call(0xc31dd0,{},{P(range)})==P(range));
        Check(Call(0xc31f00,{},{P(selection)})==P(selection));
    }
    ~Original() {
        if (b.Size()%2) {
            Call(0xc3bd50,{b.object});
            Check(!b.Size() && !Word(b.object+4));
            Call(0xc3bc80,{},{b.object});
        }
        Call(0xc31f90,{},{P(selection)});
        Call(0xc31e20,{},{P(range)});
    }
    void SetBounds(U lo,U hi) { Call(0xc31e80,{P(range),0,0,0,0,0,lo},{hi}); }
    void Set(U n) { Call(0xc31e60,{P(range),0,0,0,0,0,n}); }
    void Bounds() { std::printf(" %08x/%08x/%08x",range[0],range[1],range[2]); }
    void AddName(const std::string& s) { StringCall(0xc32020,P(selection),s); }
    void AddValue(const std::string& s) { StringCall(0xc32090,P(selection),s); }
    int Find(const std::string& s) { return int(StringCall(0xc32100,P(selection),s)); }
    void Select(const std::string& s) { StringCall(0xc321c0,P(selection),s); }
    void Selected() {
        stats32::Text name{};
        std::printf(" %d",int(Call(0xc322d0,{},{P(selection)})));
        Check(Call(0xc32260,{},{P(selection),P(&name)})==P(&name));
        Text(stats32::Take(name));
    }
    void SetDefault(U k,U v) {
        Call(0xc31ea0,{P(range)},{k,v});
        Call(0xc32320,{P(selection)},{k,v});
    }
    void GetDefault(U k) {
        U value=CallSSE(0xc31ec0,{0,0,0,0,0,P(range)},{k});
        std::printf(" %08x/%08x",value,Call(0xc32340,{0,0,0,0,0,P(selection)},{k}));
    }
    void Insert(U k,U v,U at) {
        U pair[]{k,v};
        at%=a.Size()+1;
        U i=a.Insert(at,P(pair)),j=b.Insert(at,P(pair));
        Check(Word(i+12)==Word(j+12) && Word(i+16)==Word(j+16));
        Entry(Word(i+12),Word(i+16));
    }
    void Copy(U how) {
        U value[6]{};
        Check(Call(0xc379e0,{},{P(value),P(range)})==P(value));
        Tree copy=Tree::Floats(P(value)+0xc);
        Check(copy.End()!=a.End());
        std::printf(" %08x/%08x/%08x",value[0],value[1],value[2]);
        std::printf(" copy%u",copy.Size());
        copy.Dump();
        if (!how) Call(0xc31e20,{},{P(value)});
        else Call(how==1?0xc3b970:0xc3d080,{copy.object});
        Check(!Word(copy.object+4) && !copy.Size());
    }
    void Erase(U start,U stop) {
        start%=a.Size()+1;stop%=a.Size()+1;
        if (stop<start) std::swap(start,stop);
        U i=a.Erase(start,stop),j=b.Erase(start,stop);
        Check((i==a.End())==(j==b.End()));
        if (i!=a.End()) Check(Word(i+12)==Word(j+12));
        std::printf(" erase%08x",i==a.End()?~0u:Word(i+12));
    }
    void Dump() const {
        Check(a.Size()==b.Size());
        std::printf(" maps%u",a.Size());
        a.Dump();b.Dump();
    }
};
} // namespace customaioptions

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc3b8e0,0xc3b956,0xc3d080);
    customaioptions::MapCleanup(0xc3e5c0,0xc3e657,0xc40ce0);
    customaioptions::MapCleanup(0xc3e8b0,0xc3e937);
    customaioptions::MapCleanup(0xc40dc0,0xc40e3c);
    customaioptions::MapCleanup(0xc417a0,0xc41827);
    customaioptions::MapCleanup(0xc41840,0xc418b8);
    int result=customaioptions::Run<customaioptions::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    for (unsigned operation:{0xc3e670,0xc3f190}) {
        unsigned full[]{0,0,0x1ffffffeu};
        vector32::captured=false;
        Call(operation,{0,0,0,0,0,P(full)},{0,1,0});
        customaioptions::Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
    return result;
}