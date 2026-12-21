#include "unitfire.h"
namespace unitfire {
// 0x4041f0 folds recent releases into the free set at a save. Restore
// the original pools at each checkpoint so later allocations match the
// original save policy while the original units fight uninterrupted.
struct Saved : Driver {
    U pools=0;
    Saved() {
        for (U f:{0x401020,0x401170,0x4022f0,0x403660,0x403a30,0x1078390,0xb661b0}) Call(f);
        // This isolated VM does not run the normal simulation GC steps.
        // Collect between complete battles, outside the scripted impact.
        blueprint32::Run(vm,"collectgarbage('stop')");
        pools=bvser32::Lookup(0x154e360);
        Check(pools && Word(pools+8)==12);
    }
    void Checkpoint() {
        auto* file=std::tmpfile();
        Check(file);
        {
            bvser32::Writer a(file);
            a.Write(pools,database+3);
        }
        long size=std::ftell(file);
        std::rewind(file);
        {
            bvser32::Reader a(file);
            a.Read(pools,database+3);
        }
        Check(size>0 && std::ftell(file)==size);
        std::fclose(file);
    }
    void Test(const Sample&) {
        Word(b+0x650)=Raw(float(index%2));
        Word(b+0x7b4)=index&2 ? 1 : 0;
        Battle([this](U,U){ Checkpoint(); });
        blueprint32::Run(vm,"collectgarbage('collect')");
    }
};
} // namespace unitfire
int main(int argc,char** argv) { return RunSpawnFixture<unitfire::Saved>(argc,argv); }
