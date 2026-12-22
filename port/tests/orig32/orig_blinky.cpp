#include "bvser.h"
#include "script_state.h"
#include "sim_unit_map.h"
#include "../blinky_fixture.h"
#include <vector>

namespace blinky {
using bvser32::Word;
constexpr U ring=0x152a4a0;
struct Original {
    script32::State vm;
    U view[0x500/4]{},entities[5][0x200/4]{};
    unitmap32::DB<5> map;

    Original() {
        Word(0x18ca63c)=P(view);
        view[0x60/4]=P(map.head);
        view[0x64/4]=map.size;
        for (U i=0;i<5;++i) {
            entities[i][0x1a8/4]=map.nodes[i].key=ids[i];
            map.nodes[i].value=i==3?0:P(entities[i]);
        }
        Call(0x1066560);
        Call(0x1089fd0);
        auto entry=Word(0x1528298);
        auto text=[&](U offset) { return reinterpret_cast<const char*>(Word(entry+offset)); };
        Metadata(text(4),text(8),text(12));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    ~Original() { Word(0x18ca63c)=0; }
    void Tick(const char* script,bool direct) {
        Verify(!vm.Run(script));
        Verify(!vm.Top());
        if (direct) Call(0xa09300,{P(entities[1])},{Bits(10.f),Bits(20.f),Bits(30.f)});
        std::vector<U> items;
        for (U p=Word(ring+4);p!=ring;p=Word(p+4)) {
            auto owner=Word(p+8);
            Verify(owner && items.size()<8);
            Entry(Word(owner-8+0x1a8),Word(p+16)&255,Word(p+20),Word(p+24),
                  Word(p+28),Word(p+32),Word(p+36));
            items.push_back(p);
        }
        // The image's ring teardown unlinks the sentinel. The fixture owns
        // the detached snapshot and frees its nodes after dropping the links.
        Call(0x10bbc80);
        Verify(Word(ring)==ring && Word(ring+4)==ring);
        for (auto& entity:entities) entity[2]=0;
        for (U p:items) Call(0xefe003,{},{p});
    }
};
} // namespace blinky

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return blinky::Run<blinky::Original>(argc,argv);
}
