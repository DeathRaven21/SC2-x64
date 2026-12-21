#pragma once
#include "usermesh_fixture.h"
#include <cmath>

namespace usermesh {
struct UnitDisplay {
    float scale,cutoff[3];
    U immune,sets,materials;
};
static_assert(sizeof(UnitDisplay)==28);
inline UnitDisplay display{};
inline std::array<Data,3> levels;
inline std::vector<Data> clips;
inline const Data* ActiveClip() {
    return trial>=48 && !clips.empty() ? &clips[(trial-48)/24] : nullptr;
}
inline std::string ClipPath() { return std::to_string((trial-48)/24)+".sca"; }

inline void LoadLevel(const Sample& sample,U level) {
    if (levels[level].empty()) sample.GenerateLevel(level);
    else file=levels[level];
}

template<class Driver> int RunLevels(int argc,char** argv) {
    bool animated=argc>1 && !std::strcmp(argv[1],"--clips");
    if (!animated && (argc<2 || std::strcmp(argv[1],"--levels"))) return Run<Driver>(argc,argv);
    _setmode(_fileno(stdin),_O_BINARY);
    for (auto& data:levels) {
        U n=0;
        Check(std::fread(&n,4,1,stdin)==1 && n>=64 && n<=(4u<<20));
        data.resize(n);
        Check(std::fread(data.data(),1,n,stdin)==n);
        Check(Get(data.data())==Get("MODL") && Get(data.data()+4)==7);
    }
    if (animated) {
        Check(std::fread(&display,sizeof display,1,stdin)==1);
        Check(display.scale>0 && std::isfinite(display.scale));
        Check(display.cutoff[0]>0 && display.cutoff[1]>display.cutoff[0] &&
              display.cutoff[2]>display.cutoff[1] && std::isfinite(display.cutoff[2]));
        Check(display.immune<=1 && display.sets>=1 && display.sets<=2 &&
              display.materials>=1 && display.materials<=2);
        U count=0;
        Check(std::fread(&count,4,1,stdin)==1 && count && count<=32);
        clips.resize(count);
        for (auto& data:clips) {
            U n=0;
            Check(std::fread(&n,4,1,stdin)==1 && n>=36 && n<=(1u<<20));
            data.resize(n);
            Check(std::fread(data.data(),1,n,stdin)==n);
            Check(Get(data.data())==Get("ANIM") && Get(data.data()+4)==101);
        }
    }
    Check(std::getc(stdin)==EOF && std::feof(stdin));
    Driver::Setup();
    for (trial=0;trial<48+24*clips.size();++trial) {
        Sample s;
        s.hidden=false;
        s.reduce=0;
        s.force=trial<24 ? -1 : int(trial%3);
        for (int i=0;i<3;++i) {
            s.plane[i]=0;
            s.cutoff[i]=80.f*(i+1);
        }
        s.plane[3]=s.force<0 ? 40.f+80.f*(trial%3) : 40.f;
        if (animated) {
            s.scale=display.scale;
            s.immune=display.immune!=0;
            s.set=trial%display.sets;
            std::copy_n(display.cutoff,3,s.cutoff);
            if (s.force<0) {
                // The final automatic sample in each interval is exactly at
                // the upper cutoff. Only the commander ignores LOD reduction.
                U index=trial%3;
                float lo=index ? s.cutoff[index-1] : 0;
                s.plane[3]=lo+(s.cutoff[index]-lo)*((trial/3+1)/8.f);
                if (s.immune) s.reduce=2;
            }
        }
        if (ActiveClip()) {
            // Hold the root fixed and sample eight times on each of the
            // three detail levels. Only the supplied clip moves the bones.
            std::copy_n(s.start,7,s.end);
            s.tick=1+((trial-48)%24)/3*3;
            s.fraction=.5f;
        }
        std::printf("%04u ",trial);
        Driver::Test(s);
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace usermesh
