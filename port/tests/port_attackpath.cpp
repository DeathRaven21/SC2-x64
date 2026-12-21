#include "attack_path_host.h"
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return attackPath::Cases<attackPath::Native>(argc,argv);
}
