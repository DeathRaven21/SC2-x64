#include "../src/moho/DiskPath.h"
#include "diskpath_script.inc"
static void Inspect(const char* s,const char* append) {
    Moho::disk::Path path(s);
    Print(path.Parts());
    Print({path.Generic(),path.Windows(),path.RootName(),path.Filename(),path.Parent().Generic()});
    std::printf("%d%d%d",path.Complete(),!path.RootName().empty(),path.HasRootDirectory());
    auto result=path.Normalized();
    Print({result.Generic(),result.Windows()});
    result.Append(append);
    Print({result.Generic()});
    path.Append(append);
    Print({path.Generic()});
}
int main(int argc,char** argv) {
    return Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
