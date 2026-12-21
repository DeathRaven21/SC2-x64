#include "sim_fields.h"
#include "entity_catch.h"
#include "height_map.h"
#include "../simresume_fixture.h"
#include <algorithm>

namespace simresume {
using namespace bvser32;

void Handlers() {
    U info=0x14af140;
    Check(Word(info)==0x19930522 && Word(info+12)==2);
    U frame[48]{};
    for (U i=0;i<2;++i) {
        U block=Word(info+16)+20*i,entry=Word(block+16);
        U handler=i?0x877119:0x87711f;
        Check(Word(block+12)==1 && Word(entry)==8 && Word(entry+12)==handler);
        Check(Word(entry+4)==(i?0x151cc4c:0x151cc68));
        Check(entitycatch32::InvokeCatch(handler,P(frame+48))==0x877125);
    }
}

struct Original {
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d(i);
            simfields::World w(d,false);
            w.Populate(d);
            Check(!w.state.Run(d.Gate().c_str()));
            Writer a(f);
            auto pos=std::ftell(f);
            Call(0x87e820,{},{w.sim,P(&a)});
            Check((std::ftell(f)==pos)==d.Skip());
            if (d.Skip()) Call(0x87e820,{},{w.sim,P(&a)});
            Check(std::ftell(f)>pos && !w.state.Top() && !w.state.Run(d.Verify().c_str()));
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d(i);
            terrain32::Map heights(64,32);
            simfields::World w(d,true);
            w.map[0]=P(&heights);
            std::fill_n(heights.Data(),65*33,std::uint16_t(d.Elevation()));
            Check(!w.state.Run(d.Post().c_str()));
            Reader a(f);
            U session[0xa0/4]{};
            session[0x9c/4]=P(&a);
            Call(0x876d10,{0,P(session)},{w.sim});
            Check(!w.state.Top() && !w.state.Run("if status~=2 then failed() end"));
            auto range=heights.Range(0,0,1);
            Check(range.low==d.Elevation() && range.high==d.Elevation());
            w.Validate(d);
        }
    }
};
} // namespace simresume

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    simfields::Register();
    simresume::Handlers();
    int rc=anires::Run<simresume::Original>(argc>1?std::atoi(argv[1]):128,"simresume32.tmp");
    simfields::Finish();
    return rc;
}
