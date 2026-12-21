#include "strategy_maps.h"

namespace strategymaps {
using namespace strategy32;
struct Original {
    Tree counts,flags;
    static void Register() {
        Redirect();
        for (U f:{0xb5d550,0xb5e520,0xb5ea60}) Call(f);
        RegisterMaps();
        U a=bptest::Describe(0x1564508,12),b=bptest::Describe(0x15675e0,12);
        Require(Call(0x926ce0)==a && Call(0x974850)==b);
        bptest::ReleaseType(a);
        bptest::ReleaseType(b);
    }
    static void Finish() {
        FinishMaps();
        Call(0x10b8cc0);
        Call(0x10b6a50);
    }
    Original() {
        counts.Init(0x1564508,0x923fa0,0x9243c0);
        flags.Init(0x15675e0,0x96bc50,0x93a7c0);
    }
    ~Original() {
        flags.Destroy();
        counts.Destroy();
    }
    void Seed(U i) {
        auto* file=std::tmpfile();
        Require(file);
        Sample{i}.Fill(file);
        {
            Reader a(file);
            Call(0x9227a0,{},{P(&a),counts.Address(),1,0});
            Call(0x969a40,{},{P(&a),flags.Address(),1,0});
        }
        std::fclose(file);
    }
    void Check(U i) {
        counts.Check(Sample{i}.Seed<Counts>(nullptr,false));
        flags.Check(Sample{i}.Seed<Flags>(nullptr,true));
    }
    void Write(FILE* file,U i) {
        Seed(i);
        Check(i);
        Writer a(file);
        U owner[2]{};
        Regs writer{};
        writer.edi=P(&a);
        if (i&1) {
            Call(0x926a40,writer,{counts.Address(),P(owner)});
            Call(0x974290,writer,{flags.Address(),P(owner)});
        } else {
            Call(0x926bf0,{},{P(&a),counts.Address(),P(owner)});
            Call(0x974690,{},{P(&a),flags.Address(),P(owner)});
        }
    }
    void Read(FILE* file,U i) {
        Seed(i+5);
        Reader a(file);
        U owner[2]{};
        if (i&1) {
            Call(0x9268f0,{P(&a)},{counts.Address(),P(owner)});
            Call(0x9740c0,{P(&a)},{flags.Address(),P(owner)});
        } else {
            Call(0x926bc0,{0,0,0,0,P(&a)},{counts.Address(),P(owner)});
            Call(0x974660,{0,0,0,0,P(&a)},{flags.Address(),P(owner)});
        }
        Check(i);
    }
};
} // namespace strategymaps
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<strategymaps::Original>(argc>1 ? std::atoi(argv[1]):512,"strategymaps32.tmp");
}
