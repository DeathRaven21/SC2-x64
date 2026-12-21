#include "spatial_entities.h"
#include "../uicontrol_fixture.h"

namespace uicontrol {
struct Node { U self[32]{},definition[27]{},children[n]{}; };
struct Scene {
    Node node[n]{};
    U controls[n]{};
    U Idx(int i) const { return P(&node[i]); }
    int Id(U p) const {
        if (!p) return -1;
        for (int i=0;i<n;++i) if (Idx(i)==p) return i;
        std::abort();
    }
    void Init(int i,Box b,const int* e) {
        auto& a=node[i];
        auto* s=a.self;
        controls[i]=P(s);
        s[2]=b.l; s[3]=b.r; s[4]=b.t; s[5]=b.b;
        s[10]=s[11]=P(a.children);
        s[12]=P(a.children+n);
        s[18]=P(a.definition);
        std::memcpy(a.definition+9,e,56);
        s[27]=std::strlen(names[i]);
        s[28]=15;
        if (s[27]<16) std::memcpy(s+23,names[i],s[27]+1);
        else { s[23]=P(names[i]); s[28]=s[27]; }
        s[30]=1;
    }
    void Arrange(int w,int h,const Box* v) {
        *reinterpret_cast<std::uint8_t*>(0x18cf224)=v!=nullptr;
        if (v) {
            int frame[]={v->l,v->t,v->r-v->l,v->b-v->t};
            std::memcpy(reinterpret_cast<void*>(0x18cf24c),frame,16);
        }
        Call(0xb11eb0,{0,Idx(0)},{U(w),U(h)});
    }
    void Set(int i,Box r,bool move) { Call(0xb12080,{0,Idx(i)},{U(r.l),U(r.t),U(r.r),U(r.b),move}); }
    void Parent(int i,int p) { Call(0xb121f0,{0,0,0,0,0,Idx(i)},{p<0?0:Idx(p)}); }
    void Add(int i,int child) { Call(0xb12220,{0,0,Idx(i)},{Idx(child)}); }
    void Remove(int i,int child) { Call(0xb12290,{0,0,Idx(child),0,Idx(i)}); }
    void Show(int i,bool show,bool flag) { Call(0xb121c0,{0,Idx(i)},{show,flag}); }
    void Rotate(int i,float f) { Call(0xb12110,{Idx(i),0,0,0,0,0,Bits(f)}); }
    int Owner(int i) const { return Id(node[i].self[16]); }
    U Rotation(int i) const { return node[i].self[8]; }
    Box Rect(int i) const {
        auto* s=node[i].self;
        return {int(s[2]),int(s[4]),int(s[3]),int(s[5])};
    }
    int Hit(int i,int x,int y) const { return Call(0xb12120,{0,U(x),U(y)},{Idx(i)})&255; }
    int Visible(int i) const { return node[i].self[30]&255; }
    int Find(const char* s) const {
        U scene[]={0,0,P(controls),P(controls+n)};
        return Id(Call(0xb20fc0,{},{P(scene),P(s)}));
    }
    void Children(int i) const {
        auto& a=node[i];
        for (auto* p=a.children;P(p)<a.self[11];++p) std::printf(":%d",Id(*p));
    }
};
} // namespace uicontrol

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    spatial32::Prepare();
    return uicontrol::Run<uicontrol::Scene>(argc>1?std::atoi(argv[1]):2048);
}
