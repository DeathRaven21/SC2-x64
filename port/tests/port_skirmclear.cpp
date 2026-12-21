#include "skirm_expansion.h"

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return expansion::Cases<expansion::Native>(argc,argv);
}
