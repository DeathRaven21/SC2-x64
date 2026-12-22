#pragma once
#include "terrainview_fixture.h"
#include "groundatlas_fixture.h"

namespace worldmesh {
using mapdata::Check;
using mapdata::Print;
using mapdata::U;

struct Input : mapdata::Reader {
    bool missing=false;
    void* Open(const char* name) override {
        Check(!std::strcmp(name,"entry.win.bdf"));
        return missing ? nullptr : mapdata::Reader::Open(name);
    }
};
inline void Paths(const std::vector<std::string>& paths) {
    Print(U(paths.size()));
    for (auto& path:paths) terrainview::Trace(path.c_str());
}

template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U trial=0;trial<count;++trial) {
        groundmesh::trial=trial;
        Driver host;
        Print(trial);
        host.Trace();
        for (U i=0;i<2;++i) {
            terrainview::Generate(host.input,trial+i);
            Check(host.Load(true));
            host.Trace();
            groundatlas::Generate();
            host.input.data.swap(mapbdf::payload);
            Check(host.Load(false));
            host.Trace();
            if (!i) {
                host.ResetDecals();
                host.Trace();
            }
        }
        if (trial%4==0) {
            host.input.missing=true;
            Check(!host.Load(true));
            host.Trace();
            Check(!host.Load(false));
        } else if (trial%4!=1) {
            host.Unload(trial%4==3);
            host.Unload(false);
        }
        host.Trace();
        std::putchar('\n');
    }
    return 0;
}
} // namespace worldmesh
