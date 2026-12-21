#include "bdf.h"
#include "../bdf_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    SetImport(0x10c5464, (void*)Counter);
    SetImport(0x10c5468, (void*)Frequency);
    HookJump(0xf0124c, (void*)fopen);
    HookJump(0xf04eea, (void*)fread);
    HookJump(0xf00d0b, (void*)fclose);
    if (argc > 1 && !strcmp(argv[1], "--archives")) return CheckArchives();
    return Run(argc > 1 ? atoi(argv[1]) : 200);
}
