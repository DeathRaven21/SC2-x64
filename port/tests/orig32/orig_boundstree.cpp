#include "calendar.h"
#include "frustum.h"
#include "../boundstree_fixture.h"

namespace tree {
static U __stdcall Millis() { return Ticks; }
static int __cdecl Ignore(void*) { return 0; }

struct Original {
    static constexpr U Tree=0x18ed408;
    U nodes[Slots]{};
    static U* As(U a) { return reinterpret_cast<U*>(a); }
    Original() {
        calendar32::fileTime=116444736000000000ULL+uint64_t(Seconds)*10000000;
        Call(0x10630c0);
        *As(Tree)=0;
    }
    ~Original() {
        Call(0x537690,{0,0,0,0,0,Tree});
        Call(0x1098fb0);
    }
    void Clear() {
        Call(0x537930,{0,0,0,0,0,Tree});
        for (U& slot:nodes) slot=0;
    }
    bool Has(int k) const { return nodes[k]!=0; }
    U Next() { return Call(0x537600); }
    void Add(int k,const Box& b) {
        nodes[k]=Call(0x5376c0,{0,0,0,0,0,P(&b)},{Tree,U(k+1)});
    }
    void Remove(int k) {
        Call(0x537910,{0,Tree,0,0,nodes[k]});
        nodes[k]=0;
    }
    void Update(int k,const Box& b) {
        Call(0x537790,{P(&b),0,0,0,nodes[k]},{Tree});
    }
    void Node(U a,U parent,U index,Digest& h) {
        auto* node=As(a);
        Check(node[9]==parent && ((node[10]>>16)&255)==index);
        h.Data(node,9);
        h.Add(node[10]&0xffff);
        if (node[10]&255) {
            h.Add(node[11]);
            Check(node[11] && node[11]<=Slots && nodes[node[11]-1]==a);
        } else {
            Node(node[11],a,0,h);
            Node(node[12],a,1,h);
        }
    }
    void Show() {
        Digest h;
        if (*As(Tree)) Node(*As(Tree),0,255,h);
        std::printf(" %08x",h.word);
    }
    void Queries(const Box& box,const Obb& obb,const gpg::Sphere& sphere,const gpg::Plane* planes,int n,int i) {
        planes32::Frustum f;
        f.planes.InsertRange(f.planes.mStart,planes,planes+n);
        f.Rebuild();
        if (i%3==0) Call(0x537970,{P(&f)});
        if (i%3==1) Call(0x5379a0,{P(&f),0,0,0,Tree},{P(&sphere)});
        U out[4]{};
        auto emit=[&]() {
            Digest h;
            h.Data(As(out[1]),int(out[2]-out[1])/4);
            std::printf(" %08x",h.word);
            out[2]=out[1];
        };
        Call(0x5379d0,{0,Tree,P(out)},{P(&box)}); emit();
        Call(0x5379f0,{0,Tree,P(out)},{P(&obb)}); emit();
        Call(0x537a10,{0,Tree,P(out)},{P(&sphere)}); emit();
        Call(0x537a30,{0,Tree,P(out)},{P(&f)}); emit();
        Call(0x537a50,{0,P(out),P(&box)}); emit();
        Call(0x537a70,{0,P(out),P(&obb)}); emit();
        Call(0x537a90,{0,Tree,P(out)},{P(&sphere)}); emit();
        std::printf(" %u",Call(0x537ab0,{0,Tree,P(&f)})&255);
        if (out[1]) Call(0xbbc8a0,{},{out[1]});
        Obb local;
        Call(0x538730,{P(&local),P(&box)});
        Digest h;
        h.Data(&local,15);
        auto eq=Call(0x538870,{0,P(&box.low)},{P(&box.high)});
        std::printf(" %08x %u",h.word,eq);
    }
};
} // namespace tree
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    calendar32::Prepare();
    SetImport(0x10c55a8,reinterpret_cast<void*>(tree::Millis));
    HookJump(0xefdfec,reinterpret_cast<void*>(tree::Ignore));
    return tree::BoundsTreeRun<tree::Original>(argc>1 ? std::atoi(argv[1]) : 4096);
}
