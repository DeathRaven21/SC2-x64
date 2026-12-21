#include "aicondthreat_host.h"

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::SIM_RegisterEnums();
    return aicondthreat::Cases<aicondthreat::Native>(argc,argv);
}
