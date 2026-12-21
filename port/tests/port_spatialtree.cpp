#include "spatialtree.h"
int main(int argc,char** argv) {
    using namespace Moho;
    SpatialTreeEntry e;
    {
        SpatialTree db;
        db.Resize(80,64);
        e.Attach(db,&db,0x100,{{79,0,0},{80,1,1}});
        tree::Check(e.Attached());
        db.Resize(128,128);
        e.Update({{0,0,0},{1,1,1}});
        db.Resize(64,64);
        tree::Check(!e.Attached());
        e.Attach(db,&db,0x400);
    }
    tree::Check(!e.Attached());
    return tree::Run<tree::Native>(argc>1 ? std::atoi(argv[1]) : 4096);
}
