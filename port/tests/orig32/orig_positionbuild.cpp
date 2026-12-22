#include "ai_placement.h"
#include "position_query.h"
#include "../positionbuild_fixture.h"

namespace positionbuild {
struct Original : aiplacement::Original {
    query32::Query query{P(&self)};
    void Begin(const std::vector<V>& v) { query.Reset();query.Set(v); }
    void AvoidDeposits() { Call(0x856ce0,{0,0,0,0,0,query.p},{target.Obj()}); }
    void AvoidOrigin(V p) { Call(0x856ec0,{0,target.Obj()},{query.p,P(&p)}); }
    void Buildable(int pad,bool) { Call(0x856b30,{0,0,0,0,0,U(pad)},{query.p,target.Obj()}); }
    U invocation=0;
    void Count(bool greater,int limit,float radius,int side) {
        struct Holder { U padding[4]; category32::Category cat; } holder{};
        auto& cat=holder.cat;
        cat.Init();
        cat.helper=P(&sim.rules);
        cat.Add(32);
        U index=invocation++%12;
        if (index<6) cat.Add(1536);
        Call(greater ? 0x856fe0:0x857230,{0,P(&cat)},{query.p,U(limit),placement::Bits(radius),U(side)});
        U copy=0,moved=0,src=query.storage[10]-32+8;
        Call(0x85d900,{0,0,P(&copy)},{src});
        Check(copy && copy!=bvser32::Word(src));
        Call(0x85d900,{0,1,P(&moved)},{P(&copy)});
        Check(!copy && moved);
        Call(0x85d900,{0,2,P(&moved)},{P(&moved)});
        Check(!moved);
        // Exercise the destructor at each nesting depth of the bound category.
        U offsets[]{16,8,8,8,8,0};
        U at=index%6;
        Check((cat.begin!=cat.original)==(index<6));
        Call(0x8570e0+0x30*at,{0,0,0,0,P(&cat)-offsets[at]});
        Check(cat.begin==cat.original && cat.end==cat.original);
    }
    void ShowResult() {
        auto p=query.First<V>();
        std::printf(" %x.%x",placement::Bits(p.x),placement::Bits(p.z));
    }
};
} // namespace positionbuild

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x106d0c0);
    aibrain32::Describe();
    return positionbuild::Cases<positionbuild::Original>(argc,argv);
}
