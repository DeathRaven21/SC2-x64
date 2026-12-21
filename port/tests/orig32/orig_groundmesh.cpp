#include "ground_decals.h"

namespace groundmesh {
void Test(const Sample& s) {
    geo32::Tree tree(40,12,10);
    geo32::Node node{{{-3,-1,-3},{3,1,3}},1,1,0,8,0,8};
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
    if (nil[0]==P(nil)) std::printf("empty");
    else {
        auto group=nil[0],decal=Word(Word(group+0x48));
        Check(Word(group+0x4c)==Word(group+0x48)+4);
        Show(reinterpret_cast<void*>(group+12),12);
        Show(reinterpret_cast<void*>(decal+0x94),60);
        Show(reinterpret_cast<void*>(Word(decal+0xd0)),Word(decal+0xd4)*2);
        Show(reinterpret_cast<void*>(Word(decal+0xd8)),Word(decal+0xdc)*(s.normal?40:24));
    }
    Call(0x9cf1c0);
    tree.root=nullptr;
}
} // namespace groundmesh
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    groundmesh::Prepare();
    return groundmesh::Run(argc,argv,groundmesh::Test);
}
