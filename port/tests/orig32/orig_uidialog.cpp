#include "ui_dialog.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    uidialog::Redirect();
    return uidialog::Run<uidialog::Original>(argc,argv);
}