#include "campaign_display.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return campaigndisplay::Run<campaigndisplay::Original>(argc,argv);
}