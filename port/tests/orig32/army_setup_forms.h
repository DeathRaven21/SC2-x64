#pragma once
#include "fresh_script.h"

namespace freshscript {
// Register the same simulation globals, in startup order, in every case
// that constructs ArmySetupLuaBindings in the native script VM.
template<class Trial,class Play>
int ArmyCases(int argc,char** argv,std::initializer_list<U> forms,Play play) {
    return Cases<Trial>(argc,argv,forms,play,{
        0x107db40,0x107dbc0,0x107dbd0,0x107dc20,0x107dc30,0x107dc40,0x107dc50,
        0x107dc60,0x107dc70,0x107dc80,0x107dc90,0x107dca0,0x107dcb0,0x107dcc0,
        0x107dcd0,0x107dce0,0x107dd70,0x107dd80,0x107dd90,0x107dda0,
        0x107ddb0,0x107ddc0,0x107ddd0,0x107dde0,0x107de10});
}
} // namespace freshscript
