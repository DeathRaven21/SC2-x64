#include "ground_decals.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../groundvertices_fixture.h"

namespace groundmesh {
struct Original {
    U v[4]{};
    U At(U i) const { return v[1]+i*76; }
    void Reserve(U n) { Call(0x9d1990,{0,P(v)},{n}); }
    void Append(const RawVertex& row) { Call(0x9d1ad0,{P(v)},{P(&row)}); }
    void Insert(U at,U source) {
        U entry=0;
        Check(Call(0x9d2220,{0,0,0,0,0,P(v)},{P(&entry),At(at),At(source)})==P(&entry));
        Check(entry==At(at));
    }
    void Trace() {
        groundmesh::Trace((v[2]-v[1])/76,(v[3]-v[1])/76,reinterpret_cast<const void*>(v[1]));
    }
    ~Original() {
        Call(0x9d1960,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    static void Limits() {
        vector32::Cleanup(0x9d1990,{0x9d1a76});
        vector32::Cleanup(0x9d2a80,{0x9d2c05,0x9d2c11});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x9d2340);
        Check(vector32::captured);
    }
    void Wide(const Sample& s) {
        geo32::Tree tree(40,12,10);
        geo32::Node node{{{-3,-1,-3},{3,1,3}},1,1,0,U(s.vertices.size()-1),0,U(s.indices.size()/3)};
        tree.root=&node;
        tree.vertices=s.vertices.data();
        tree.stride=sizeof(Vertex);
        tree.indices=s.indices.data();
        trees[1]=1;
        trees[2]=P(&tree);
        data[2]=P(s.vertices.data());
        Info info{};
        info.position=s.position;
        info.size=s.size;
        info.rotation=s.rotation;
        info.order=s.order;
        info.expires=s.expires;
        info.type.capacity=15;
        info.textures[0].capacity=info.textures[1].capacity=15;
        if (s.diffuse) { info.textures[0].size=5; std::strcpy(info.textures[0].small,"D.DDS"); }
        if (s.normal) { info.textures[1].size=5; std::strcpy(info.textures[1].small,"N.dds"); }
        stats32::Vector<Info> input{0,&info,&info+1,&info+1};
        Call(0x9cf3f0,{},{P(&input)});
        Check(nil[0]!=P(nil));
        auto decal=Word(Word(nil[0]+0x48));
        WideTrace(reinterpret_cast<const std::uint16_t*>(Word(decal+0xd0)),Word(decal+0xd4),
                  reinterpret_cast<const void*>(Word(decal+0xd8)),Word(decal+0xdc),s.normal?40:24);
        Call(0x9cf1c0);
        tree.root=nullptr;
    }
};
} // namespace groundmesh
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    groundmesh::Prepare();
    return groundmesh::Cases<groundmesh::Original>(argc,argv);
}
