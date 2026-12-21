#include "imageout_fixture.h"

static void Apply(const char* name,U f,U initial) {
    ImageExport9 x{Create9,Memory9,Wide,File9,Cube9};
    ImageExport10 y{Create10,Memory10,File10};
    auto fmt=ImageFormat(f);
    x.Surface(&surf,name,fmt);
    x.Cube(&cube,name);
    y.Surface(&surface10,name,fmt);
    y.Cube(nullptr,name);
    x.Texture(&tex,name,fmt,nullptr);
    y.Texture(&texture10,name,fmt,nullptr);
    for (int k=0;k<4;++k) {
        gpg::MemBuffer<char> out;
        if (initial) out=gpg::AllocMemBuffer(initial);
        auto* before=out.mBegin;
        if (k==0) x.Texture(&tex,name,fmt,&out);
        if (k==1) x.ToDDS(&tex,out);
        if (k==2) y.Texture(&texture10,name,fmt,&out);
        if (k==3) y.ToDDS(&texture10,out);
        Dump(out.mBegin,out.Size(),before);
    }
}
#include "imageout_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 10); }
