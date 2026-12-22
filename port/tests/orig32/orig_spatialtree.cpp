#include "spatialtree.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    // Match the additional native test with a live entry at destruction.
    tree::U db[37]{},slot[2]{};
    tree::Check(Call(0x532a30,{},{P(db)})==P(db));
    Call(0x532710,{P(slot)},{P(db),P(db),0x400});
    tree::Check(slot[0]);
    Call(0xa8fd80,{P(db)});
    // The PC destructor releases its list without writing back to the
    // pending handle. Keep just the scalar evidence here. The x64 owner's
    // existing check requires the handle to detach before the tree dies.
    tree::Check(!db[1] && !db[2] && !db[3] && !db[35] && !db[36]);
    tree::Check(slot[0]==P(db));
    return tree::Run<tree::Original>(argc>1 ? std::atoi(argv[1]) : 4096);
}
