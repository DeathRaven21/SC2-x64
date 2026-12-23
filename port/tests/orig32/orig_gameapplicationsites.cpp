#include "bvser.h"
#include "vector_unwind.h"
#include "../gameapplicationsites_fixture.h"

namespace appsites {
using vector32::Read;
struct Original {
    U head[3]{P(head),P(head),0},data[3]{0,P(head),0};
    static void Verify() {
        bvser32::Redirect();
        // MSVC uses a zero adjective catch descriptor for this range.
        auto info=Read(Read(0xca4a26)+1);
        Check(Read(info)==0x19930522 && Read(info+12)==1);
        auto block=Read(info+16),entry=Read(block+16);
        Check(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8));
        Check(Read(entry+12)==0xca4a8a);
        Check(Read(0xca4aa0)+0xca4aa4==0x9d74b0);
        Check(Read(0xca4ab0)+0xca4ab4==0xf0dc2a);
    }
    void Push(U id) { Call(0x9d6850,{0,P(&id)},{P(data),P(head)}); }
    U At(U index) const {
        U node=head[0];
        for (U i=0;i<index;++i) {
            Check(node!=P(head));
            node=Read(node);
        }
        return node;
    }
    void Copy(U at,const Original& source,U first,U last,bool wrapper) {
        if (wrapper) Call(0xca47a0,{},{P(data),At(at),source.At(first),source.At(last)});
        else Call(0xca4a20,{},{P(data),At(at),source.At(first),source.At(last),0});
    }
    void Dump() const {
        U prior=P(head),node=head[0];
        Show(data[2]);
        for (U n=0;n<data[2];++n) {
            Check(node!=P(head) && Read(node+4)==prior);
            Show(Read(node+8));
            prior=node;
            node=Read(node);
        }
        Check(node==P(head) && head[1]==prior);
    }
    ~Original() {
        while (data[2]) {
            U next=0;
            Call(0x9d74b0,{0,0,0,0,P(data),P(&next)},{head[0]});
            Check(next==head[0]);
        }
        Check(head[0]==P(head) && head[1]==P(head));
    }
};
} // namespace appsites

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return appsites::Run<appsites::Original>(argc,argv);
}
