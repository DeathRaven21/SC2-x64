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
        flags.type=Lookup(0x15675e0);
        flags.next=0x93a7c0;
        Call(0x96a5a0,{flags.Address()},{0});
        Require(Call(0x967f10,{0,0,0,0,flags.Address()})==flags.Address());
    }
    ~Original() {
        Call(0x967f40,{flags.Address()});
        Require(!flags.words[1] && !flags.words[2]);
        Require(Call(0x967f10,{0,0,0,0,flags.Address()})==flags.Address());
        Call(0x969250,{flags.Address()});
        Require(!flags.words[1] && !flags.words[2]);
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
        auto remaining=Sample{i}.Seed<Counts>(nullptr,false);
        U n=U(remaining.size());
        for (U step=0;step<n && step<i%14;++step) {
            U head=counts.words[1],root=Word(head+4),it=Word(head);
            Require(Call(0x9245c0,{root})==it && Call(0x9245a0,{root})==Word(head+8));
            U pos=(i+step*5)%U(remaining.size());
            auto expected=remaining.begin();
            for (U j=0;j<pos;++j,++expected) Call(0x9243c0,{0,0,P(&it)});
            U next=it,out=0;
            Call(0x9243c0,{0,0,P(&next)});
            // The base map and the int map have identical four-byte
            // payloads in the original. Check both iterator erase paths.
            auto erase=i%2 ? 0x923cb0u:0x96b600u;
            Require(Call(erase,{},{counts.Address(),P(&out),it})==P(&out));
            Require(out==next);
            remaining.erase(expected);
        }
        counts.Check(remaining);
        auto active=Sample{i}.Seed<Flags>(nullptr,true);
        n=U(active.size());
        for (U step=0;step<n && step<i%12;++step) {
            U it=Word(flags.words[1]);
            U pos=(i+step*7)%U(active.size());
            auto expected=active.begin();
            for (U j=0;j<pos;++j,++expected) Call(flags.next,{0,0,P(&it)});
            U next=it,out=0;
            Call(flags.next,{0,0,P(&next)});
            Require(Call(0x96b960,{},{flags.Address(),P(&out),it})==P(&out));
            Require(next==out);
            active.erase(expected);
        }
        flags.Check(active);
    }
};
} // namespace strategymaps
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<strategymaps::Original>(argc>1 ? std::atoi(argv[1]):512,"strategymaps32.tmp");
}
