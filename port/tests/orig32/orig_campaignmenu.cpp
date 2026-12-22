#include "campaign_menu.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return campaignmenu::Run<campaignmenu::Original>(argc,argv);
}
