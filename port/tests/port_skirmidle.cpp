#include "skirm_idle_native.h"

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return skirmidle::Cases<skirmidle::Native>(argc,argv);
}
