#include "unit_command.h"
#include "blueprint_types.h"
#include "../unitcommand_fixture.h"

namespace unitcommand {
static U type;
static void Trace(cmd32::Command& cmd) {
    auto& x=cmd.values;
    for (U i=0;i<=20;++i) Word(x[i]);
    Check(x[22]==P(x+26) && x[22]==x[23] && x[24]==x[22]+8 && x[25]==x[22]);
    for (U i=28;i<32;++i) Word(x[i]);
    Check(!x[32]);
}
struct Original {
    static void Init() {
        bvser32::Redirect();
        cmd32::RegisterCommand();
        Call(0xb661b0);
        type=bptest::Describe(0x153cf60,4);
        auto field=[](U p){ return reinterpret_cast<const char*>(bvser32::Word(p)); };
        std::printf("%s",field(type+0x64));
        for (U p=bvser32::Word(type+0x6c);p!=bvser32::Word(type+0x70);p+=8)
            std::printf(" %d=%s",int(bvser32::Word(p)),field(p+4));
        std::puts("");
    }
    static void Finish() {
        U temp[30]{};
        Call(0x41f430,{},{P(temp)});
        temp[0]=bvser32::Word(type);
        Call(bvser32::Slot(type,2),{0,P(temp)},{0});
        Check(temp[0]==0x131f4a4);
        cmd32::ReleaseCommand();
    }
    static void Save(FILE* f,U n) {
        bvser32::Writer writer(f);
        for (U i=0;i<n;++i) {
            U value=Code(i);
            writer.Write(type,&value);
        }
    }
    static void Load(FILE* f,U n) {
        bvser32::Reader reader(f);
        for (U i=0;i<n;++i) {
            U value=0;
            reader.Read(type,&value);
            Check(value==Code(i));
            auto name=reinterpret_cast<const char*>(Call(0x602b60,{value}));
            std::printf("%s %u ",name,Call(0x603420,{value})&255);
            cmd32::Command cmd(value);
            Trace(cmd);
            U orientation[]{Element(i,0),Element(i,1),Element(i,2),Element(i,3)};
            Check(Call(0x602e10,{P(&cmd),P(orientation),0,0,0,0,Element(i,4)},{~i})==P(&cmd));
            Trace(cmd);
            std::puts("");
        }
    }
};
} // namespace unitcommand
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return unitcommand::Cases<unitcommand::Original>(argc>1?std::atoi(argv[1]):256,"unitcommand32.tmp");
}
