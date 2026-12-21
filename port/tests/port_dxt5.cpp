#include "dxt5_fixture.h"

struct Output {
    gpg::MemBuffer<char> b;
    U w=111,h=222;
    void Init(U size) { if (size) b=gpg::AllocMemBuffer(size); }
    void Read(const char* p,U size) { ReadDxt5DDS(p,size,b,w,h); }
    void GPU(const char* p,U size) { ReadDxt5D3D10(&dev,Decode,p,size,b,w,h); }
    U Size() const { return U(b.Size()); }
    char* Data() const { return b.mBegin; }
};
static void InvalidInputs() {
    Output out;
    char a[144]="DDS ";
    std::memcpy(a+84,"DXT5",4);
    Store(a+12,1); Store(a+16,1);
    for (U size=0; size<sizeof a; ++size) out.Read(a,size);
    Store(a+12,~0u); Store(a+16,~0u);
    out.Read(a,sizeof a);
    Store(a+12,0);
    out.Read(a,sizeof a);
    Check(!out.Size() && out.w==111 && out.h==222);
    Dxt5Layout layout;
    Check(layout.Set(4,4));
    Check(!CopyDxt5Rows(a,15,layout,out.b));
}
#include "dxt5_script.inc"
int main(int argc,char** argv) {
    InvalidInputs();
    return Run(argc,argv);
}
