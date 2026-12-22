#include "statvalues.h"
#include "../scenecontrols_fixture.h"

namespace scenecontrols {
struct Original {
    U node[count][32]{},children[count][count]{},layers[count]{};
    U scene[4]{0,0,P(layers),P(layers+count)};
    stats32::Text& Name(int i) { return *reinterpret_cast<stats32::Text*>(node[i]+22); }
    ~Original() { for (int i=0;i<count;++i) stats32::Take(Name(i)); }
    void Init(int j,const Item& data) {
        constexpr U types[]{2,3,4,5,9,6,7,10,11,12,13,16,14,15,17,8,18};
        auto* p=node[j];
        p[2]=data.x;p[3]=data.x+data.w;p[4]=data.y;p[5]=data.y+data.h;
        p[10]=p[11]=P(children[j]);p[12]=P(children[j]+count);
        p[21]=types[data.kind];
        p[30]=U(data.visible)|(U(data.skip)<<8)|(U(data.secondary)<<16)|(U(data.enabled)<<24);
        stats32::Init(Name(j),names[j]);
        layers[j]=P(p);
        if (parent[j]>=0) Call(0xb121f0,{0,0,0,0,0,P(p)},{P(node[parent[j]])});
    }
    int Move(int from,U filter,int dx,int dy,float degrees,int align,bool direct) {
        U found=Call(0xb30740,{},{from<0?0u:P(node[from]),filter,U(dx),U(dy),floats::Bits(degrees),U(align),direct});
        if (!found) return -1;
        for (int j=0;j<count;++j) if (P(node[j])==found) return j;
        std::abort();
    }
    void Place(int tip,int target,const View& v,bool below,int align) {
        Call(0xb30b50,{0,P(node[tip])},{P(node[target]),P(&v),below,U(align)});
    }
    void Set(const char* key,bool visible) {
        stats32::Text name{};
        stats32::Init(name,key);
        Call(0xb30c40,{},{P(&name),P(scene),visible});
        stats32::Take(name);
    }
    void Read() {
        for (auto* p:node) std::printf(" %d/%d/%d/%d/%d",int(p[2]),int(p[4]),int(p[3]),int(p[5]),int(p[30]&255));
    }
};
} // namespace scenecontrols
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scenecontrols::Run<scenecontrols::Original>(argc,argv);
}
