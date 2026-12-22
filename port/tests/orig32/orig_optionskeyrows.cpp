#include "custom_ai_options.h"
#include "vector_length.h"
#include "../optionskeyrows_fixture.h"

namespace optionskeyrows {
using bvser32::Word;
using stats32::Text;
struct Original {
    U data[3]{},variant;
    customaioptions::Tree rows{P(data),0,0xc67970,0xc686b0,0xc67c80,0xc68390,0xc68640};
    explicit Original(U i) : variant(i%2) {
        Check(Call(0xc66530,{},{P(data)})==P(data));
    }
    ~Original() {
        if (variant) Call(0xc665b0,{P(data)});
        else Call(0xc64810,{},{P(data)});
        Check(!rows.End() && !rows.Size());
    }
    U Size() const { return rows.Size(); }
    static const char* Key(U node) { return reinterpret_cast<Text*>(node+16)->c_str(); }
    static const char* Action(U node) { return reinterpret_cast<Text*>(node+44)->c_str(); }
    void Add(int pos,const std::string& key,const std::string& action,U i) {
        U node[19]{};
        U pair=P(node+3);
        node[3]=U(pos);
        stats32::Init(*reinterpret_cast<Text*>(node+4),key.c_str());
        stats32::Init(*reinterpret_cast<Text*>(node+11),action.c_str());
        U out[2]{};
        if (i%2) Check(Call(0xc66590,{pair,0,0,0,P(out)},{P(data)})==P(out));
        else {
            Check(Call(0xc66c20,{P(data)},{P(out),pair})==P(out));
            Check(out[1]&255);
        }
        if (i%3==0) Call(0xc69190,{},{P(node)});
        else Call(i%3==1?0xc649c0:0xc64a00,{},{pair});
        Check(int(Word(out[0]+12))==pos && key==Key(out[0]) && action==Action(out[0]));
    }
    static void Emit(U node) { Entry(int(Word(node+12)),Key(node),Action(node)); }
    void Dump() { rows.Each(Emit); }
    void Erase(U start,U end) {
        auto p=rows.Erase(start,end);
        if (p==rows.End()) std::printf(" end");
        else Emit(p);
    }
};
} // namespace optionskeyrows
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc68410,0xc68497);
    customaioptions::MapCleanup(0xc684b0,0xc68526);
    auto result=optionskeyrows::Run<optionskeyrows::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    unsigned full[]{0,0,0x4444443};
    Call(0xc67a60,{0,0,0,0,0,P(full)},{0,1,0});
    optionskeyrows::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}
