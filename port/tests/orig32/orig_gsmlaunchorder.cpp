#include "bvser.h"
#include "../gsmlaunchorder_fixture.h"

namespace gsmlaunchorder {
struct Original {
    struct Node { U before[8]{},id=0,token=0; };
    std::vector<Node> nodes;
    explicit Original(Trial t):nodes(t.Size()) {}
    std::vector<U> Order(Trial t,U budget) {
        std::vector<Node*> pointers(t.Size()+1);
        for (U i=0;i<t.Size();++i) {
            nodes[i].id=t.Id(i);
            nodes[i].token=t.Token(i);
            pointers[i]=&nodes[i];
        }
        U first=P(pointers.data());
        Call(0xae1a60,{},{first,first+t.Size()*4,budget,t.i&1?0xc91020u:0xad6bd0u});
        Check(!pointers.back());
        std::vector<U> result;
        for (U i=0;i<t.Size();++i) result.push_back(pointers[i]->token);
        return result;
    }
};
} // namespace gsmlaunchorder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return gsmlaunchorder::Run<gsmlaunchorder::Original>(argc,argv);
}
