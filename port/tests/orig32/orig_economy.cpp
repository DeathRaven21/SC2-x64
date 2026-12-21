#include "economy.h"
#include "blueprint_types.h"
#include "../economy_fixture.h"

namespace economy {
using namespace bvser32;
static U types[4];

struct Original {
    int resource;
    U totals[21];
    static void Init() {
        Redirect();
        econ32::Register();
        Call(0xb661b0);
        types[0]=bptest::Describe(0x153edcc,4);
        types[1]=bptest::Describe(0x153e7ac,12);
        types[2]=bptest::Describe(0x153ccb4,84);
        types[3]=bptest::Describe(0x153ee18,4);
        for (auto t:{types[0],types[3]}) {
            Check(Call(Slot(t,8),{0,t})==t);
            std::printf("%s",reinterpret_cast<const char*>(Word(t+0x64)));
            for (U p=Word(t+0x6c);p!=Word(t+0x70);p+=8)
                std::printf(" %u=%s",Word(p),reinterpret_cast<const char*>(Word(p+4)));
            std::puts("");
        }
    }
    void Write(FILE* file) {
        Writer writer(file);
        writer.Write(types[0],&resource);
        writer.Write(types[2],&totals);
    }
    void Read(FILE* file) {
        Reader reader(file);
        reader.Read(types[0],&resource);
        reader.Read(types[2],&totals);
    }
    static void Finish() {
        for (auto t:{types[0],types[3]}) {
            U temp[30]{};
            Call(0x41f430,{},{P(temp)});
            temp[0]=Word(t);
            Check(Call(Slot(t,2),{0,P(temp)},{0})==P(temp) && temp[0]==0x131f4a4);
        }
        bptest::ReleaseType(types[1]);
        bptest::ReleaseType(types[2]);
        for (auto f:{0x10a45a0,0x10a4570,0x10a4510,0x10a44e0,0x10a4480,0x10a4450,0x10a4440}) Call(f);
        for (auto t:types) Check(Word(t)==0x131f4a4);
    }
};
} // namespace economy

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return economy::Cases<economy::Original>(argc>1?std::atoi(argv[1]):512,"economy32.tmp");
}
