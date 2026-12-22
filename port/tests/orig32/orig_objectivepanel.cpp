#include "objective_panel.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    objectivepanel::Prepare();
    return objectivepanel::Run<objectivepanel::Original>(argc,argv);
}