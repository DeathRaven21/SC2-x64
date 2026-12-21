#include "ref_view.h"
#include "../costumeerase_fixture.h"

namespace costumeerase {
static U Word(U p) { return *reinterpret_cast<U*>(p); }
static U Black(U p) { return *reinterpret_cast<unsigned char*>(p+0x28); }
struct Original {
    U tree[3]{},release;
    explicit Original(U i) : release(i%2?0x7a7800:0x7a80e0) {
        Check(Call(0x7b04a0,{0,0,0,0,P(tree)})==P(tree));
    }
    ~Original() {
        Call(release,{P(tree)});
        Check(!tree[1] && !tree[2]);
    }
    U Size() const { return tree[2]; }
    void Add(const std::string& s) {
        reftest::Text t;
        t.assign(s.c_str(),s.size());
        U out[2]{};
        Call(0x7b04e0,{P(&t)},{P(tree),P(out)});
        std::putchar((out[1]&255)?'+':'-');
    }
    static void Advance(U& pos) { Call(0x7a87f0,{0,0,P(&pos)}); }
    static void Value(U node) {
        auto& s=*reinterpret_cast<const reftest::Text*>(node+12);
        Show(std::string(reftest::Data(s),s.size));
    }
    void Erase(U first,U last) {
        U a=Word(tree[1]),out=0;
        for (U i=0;i<first;++i) Advance(a);
        U b=a;
        for (U i=first;i<last;++i) Advance(b);
        if (last==first+1) Check(Call(0x7a8290,{},{P(tree),P(&out),a})==P(&out));
        else Check(Call(0x7a81a0,{0,0,0,0,P(tree),P(&out)},{a,b})==P(&out));
        Check(out==b);
        if (out==tree[1]) std::putchar('.');
        else Value(out);
    }
    U Validate(U node,U parent,U depth) const {
        if (node==tree[1]) return 1;
        Check(depth<=Size() && Word(node+4)==parent);
        U left=Word(node),right=Word(node+8);
        if (!Black(node)) Check(Black(left) && Black(right));
        U height=Validate(left,node,depth+1);
        Check(height==Validate(right,node,depth+1));
        return height+Black(node);
    }
    void Dump() const {
        U head=tree[1],root=Word(head+4);
        Check(Black(root));
        Validate(root,head,1);
        if (Size()) {
            Check(Call(0x7a8700,{root})==Word(head));
            Check(Call(0x7a86e0,{root})==Word(head+8));
        } else Check(root==head && Word(head)==head && Word(head+8)==head);
        std::putchar('[');
        U pos=Word(head);
        for (U i=0;i<Size();++i) {
            Check(pos!=head);
            Value(pos);Advance(pos);
        }
        Check(pos==head);
        std::putchar(']');
    }
};
} // namespace costumeerase
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return costumeerase::Run<costumeerase::Original>(argc,argv);
}
