#include "army_constant.h"
#include "blueprint_types.h"
#include "../armyconstant_fixture.h"

namespace armyconstant {
using namespace bvser32;
static U commandType,constantType;

struct Original {
    U heights[3]{0,33,33},map=P(heights);
    U terrain[2]{P(&map),Lookup(0x1533ab4)};
    U grids[3][9]{};
    Original() {
        for (U i=0;i<3;++i) Call(0x53b890,{},{P(grids[i]),P(&map),1u<<i});
    }
    ~Original() {
        for (auto& grid:grids) Call(0x53cdf0,{0,0,0,0,P(grid)});
    }
    static void Init() {
        Redirect();
        army32::RegisterConstants();
        Call(0xb661b0);
        commandType=bptest::Describe(0x153cbe8,4);
        constantType=bptest::Describe(0x153cc10,0x80);
        Check(!Word(commandType+0x64));
        for (U p=Word(commandType+0x6c);p!=Word(commandType+0x70);p+=8)
            std::printf("%u=%s\n",Word(p),reinterpret_cast<const char*>(Word(p+4)));
    }
    static void Finish() {
        U temp[30]{};
        Call(0x41f430,{},{P(temp)});
        temp[0]=Word(commandType);
        Check(Call(Slot(commandType,2),{0,P(temp)},{0})==P(temp) && temp[0]==0x131f4a4);
        bptest::ReleaseType(constantType);
        army32::ReleaseConstants();
        Check(Word(commandType)==0x131f4a4 && Word(constantType)==0x131f4a4);
    }
    void Save(FILE* f,const Sample& s) {
        U pointers[]={0,0x1000,0x1000+s.trial*0x88,0};
        std::printf("%u ",Call(0x5fe680,{P(pointers)}));
        Writer w(f);
        Call(0xb67050,{P(terrain),0,0,0,0,P(&w)});
        army32::Constants data(s.name.c_str(),s.label.c_str());
        data.index=s.index;
        data.flag=s.flag;
        for (U k=0;k<8;++k) if (s.indices[k]) data.grids[k].grid=P(grids[s.indices[k]-1]);
        U command=s.command;
        w.Write(commandType,&command);
        if (s.trial&1) Call(0x600fc0,{},{P(&w),P(&data),0});
        else w.Write(constantType,&data);
        for (U k=0;k<2;++k)
            Check(Call(k?0x600b50:0x601250,{P(&data.grids[k]),P(&w)},{0})==P(&w));
    }
    void Load(FILE* f,const Sample& s) {
        U command=~s.command;
        army32::Constants data("previous","previous second field");
        army32::Shared extra[2];
        {
            Reader r(f);
            Call(0xb668c0,{0,0,0,0,0,P(&r)},{P(terrain)});
            r.Read(commandType,&command);
            r.Read(constantType,&data);
            for (auto& g:extra) Check(Call(0x6010d0,{},{P(&r),P(&g),0})==P(&r));
        }
        Check(command==s.command && data.index==s.index && data.flag==s.flag);
        Check(s.name==data.name.c_str() && s.label==data.label.c_str());
        for (U k=0;k<8;++k) {
            auto g=data.grids[k];
            Check(bool(g.grid)==bool(s.indices[k]) && bool(g.control)==bool(g.grid));
            if (!g.grid) continue;
            Check(Word(g.grid)==P(&map) && Word(g.grid+32)==1u<<(s.indices[k]-1));
            U count=0;
            for (U j=0;j<8;++j) {
                Check((g.grid==data.grids[j].grid)==(s.indices[k]==s.indices[j]));
                Check((g.control==data.grids[j].control)==(s.indices[k]==s.indices[j]));
                if (g.control==data.grids[j].control) count+=1+(j<2);
            }
            Check(Word(g.control+4)==count);
        }
        for (U k=0;k<2;++k) {
            Check(extra[k].grid==data.grids[k].grid);
            extra[k].Release();
        }
    }
};
} // namespace armyconstant
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return armyconstant::Cases<armyconstant::Original>(argc>1?std::atoi(argv[1]):256,"armyconstant32.tmp");
}
