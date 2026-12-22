#include "sim_fields.h"

namespace simfields {
struct Original {
    U type=Lookup(0x153feb4);
    Original() {
        Check(Word(type+12)==2 && Word(type+20)==0x877670 && Word(type+28)==0x877650);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d{i};
            World world(d,false);
            world.Populate(d);
            Writer a(f);
            U p=world.sim;
            switch (i%12) {
            case 0: Call(0x88b650,{},{p,P(&a),d.Version()});break;
            case 1: Call(0x885ae0,{d.Version(),P(&a)},{p});break;
            case 2: Call(0x8890e0,{d.Version(),P(&a)},{p});break;
            case 3: case 5: a.Write(type,world.data);break;
            case 9: Check(Call(0x886240,{0,0,0,0,0,P(&a)},{p,0})==P(&a));break;
            case 11: Call(0x8875c0,{},{P(&a),p,0});break;
            default: Call(0x877670,{},{P(&a),p,d.Version(),0});break;
            }
            // Follow the record with aliases to every external root.
            // This exposes pointer indices even for empty task stages.
            auto probe=[&](U fn,U obj,U wrapper=0) {
                U ref[2]{},owner[2]{};
                Call(fn,{},{P(ref),obj});
                Check(ref[0]==obj && ref[1]);
                if (wrapper) {
                    U out[2]{};
                    Check(Call(wrapper,{obj,0,0,0,P(out)})==P(out));
                    Check(out[0]==ref[0] && out[1]==ref[1]);
                }
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
            };
            probe(0x63d110,p,0x88d7b0);
            probe(0x4e4490,world.Field(0x8dc));
            probe(0x54e250,world.Field(0x8cc),0x88d7e0);
            probe(0x5d4940,world.Field(0x8cc)+0x50,0x88d810);
            probe(0x53dac0,world.Field(0x8d0),0x88d840);
            for (U offset:{0x958,0x96c,0x980,0x994}) probe(0x40a940,p+offset);
            U owner[2]{};
            Check(Call(0x885b20,{P(owner),0},{P(&a)})==P(&a));
            Check(!world.state.Top() && !world.state.Run(d.Verify().c_str()));
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record d{i};
            World world(d,true);
            Reader a(f);
            U p=world.sim;
            switch (i%12) {
            case 0: Call(0x88b010,{P(&a)},{p,d.Version()});break;
            case 1: Call(0x885ad0,{d.Version(),p},{P(&a)});break;
            case 2: Call(0x8890d0,{d.Version(),p},{P(&a)});break;
            case 3: case 9: a.Read(type,world.data);break;
            case 11: Call(0x887590,{0,0,0,0,P(&a)},{p,0});break;
            case 5: Check(Call(0x885a90,{P(&a)},{p,0})==P(&a));break;
            default: Call(0x877650,{},{P(&a),p,d.Version(),0});break;
            }
            U owner[2]{};
            for (U object:{p,world.Field(0x8dc),world.Field(0x8cc),world.Field(0x8cc)+0x50,
                           world.Field(0x8d0),p+0x958,p+0x96c,p+0x980,p+0x994,0u})
                Check(Word(Call(0xb66610,{},{P(&a),P(owner)}))==object);
            world.Validate(d);
        }
    }
};
} // namespace simfields

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    simfields::Register();
    int rc=anires::Run<simfields::Original>(argc>1?std::atoi(argv[1]):128,"simfields32.tmp");
    simfields::Finish();
    return rc;
}
