#include "vector_unwind.h"
#include "../graphlines_fixture.h"

namespace linegroups {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
struct Original {
    U refs[owners][3]{};
    U map[3]{};
    U head;
    Original() {
        head=map[1]=Call(0xa2d900);
        Check(head && !W(head) && !W(head+4) && !W(head+8));
        W(head)=W(head+4)=W(head+8)=head;
        *reinterpret_cast<unsigned char*>(head+0x25)=1;
        for (auto& ref:refs) ref[1]=ref[2]=1;
    }
    ~Original() {
        Call(0xa240f0,{P(map)});
        Check(!map[1] && !map[2]);
        for (auto& ref:refs) Check(ref[1]==1 && ref[2]==1);
    }
    static void CheckErrors() {
        vector32::Cleanup(0xa2d940,{0xa2d9bb});
        Check(!std::strcmp(reinterpret_cast<const char*>(0x133bc78),"invalid map/set<T> iterator"));
    }
    U Size() const { return map[2]; }
    U At(U n) const {
        U it=W(head);
        while (n--) {
            Check(it!=head);
            Call(0xa2cba0,{0,0,P(&it)});
        }
        return it;
    }
    void Erase(U first,U last) {
        U out=0,end=At(last);
        Call(0xa2c210,{0,0,0,0,P(map),P(&out)},{At(first),end});
        Check(out==end);
    }
    void Append(U id,U texture,U edge) {
        U key[]{texture,P(refs[id])};
        U lines=Call(0xa2a010,{0,0,P(key),0,0,P(map)});
        Call(0xa2a410,{P(&edge),0,0,0,lines});
    }
    bool Insert(U id,U texture,U edge) {
        U temp[4]{},out[2]{};
        for (U i=0;i<3;++i,++edge) Call(0xa2a410,{P(&edge),0,0,0,P(temp)});
        U key[]{texture,P(refs[id]),0,temp[1],temp[2],temp[3]};
        Call(0xa2c150,{P(map)},{P(out),P(key)});
        Check(out[0]!=head);
        Call(0xa2b2d0,{0,0,0,0,P(temp)});
        Check(!temp[1] && !temp[2] && !temp[3]);
        return (out[1]&255)!=0;
    }
    void Show() {
        Print(Size());
        U it=head;
        for (U i=0;i<Size();++i) {
            Call(0xa2dc20,{0,0,P(&it)});
            Check(it!=head && Call(0xa2dbf0,{P(&it)})==it);
            Print((W(it+16)-P(refs))/12);
            Print(W(it+12));
            for (U p=W(it+24);p!=W(it+28);p+=4) Print(W(p));
        }
        Check(it==W(head));
        for (auto& ref:refs) Print(ref[1]);
    }
};
} // namespace linegroups
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return linegroups::Run<linegroups::Original>(argc,argv);
}
