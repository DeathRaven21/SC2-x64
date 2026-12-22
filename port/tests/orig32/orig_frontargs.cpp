#include "custom_ai_owners.h"
#include "../frontargs_fixture.h"

namespace frontargs {
struct Original {
    unsigned char data[0x5c];
    Original() {
        std::memset(data,0xcc,sizeof data);
        Check(Call(0xc49da0,{},{P(data)})==P(data));
    }
    void Assign(U i,const std::string& a,const std::string& b,const std::string& c) {
        customaiowners::Set(P(data),a);
        customaiowners::Set(P(data)+28,b);
        customaiowners::Set(P(data)+56,c);
        for (U j=0;j<4;++j) data[84+j]=(i>>j)&1;
        customaiowners::Field(P(data)+88)=i*7919;
    }
    void Dump() const {
        using customaiowners::Read;
        State(Read(P(data)),Read(P(data)+28),Read(P(data)+56),data[84],data[85],data[86],data[87],
              customaiowners::Field(P(data)+88));
    }
    ~Original() {
        Call(0xc4b3f0,{},{P(data)});
        for (U i:{0,28,56}) {
            auto& s=*reinterpret_cast<const stats32::Text*>(data+i);
            Check(!s.size && s.capacity==15 && !s.c_str()[0]);
        }
    }
};
} // namespace frontargs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return frontargs::Run<frontargs::Original>(argc,argv);
}