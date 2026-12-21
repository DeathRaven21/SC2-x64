#include "neural_native.h"
#include <windows.h>

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    neural::Native n;
    n.Init(1,3,2,2);
    bool rejected=false;
    try { n.Weights({1},{1},{1},{1}); } catch (const std::invalid_argument&) { rejected=true; }
    neural::Check(rejected);
    n.Clear();
    rejected=false;
    try { n.Forward(); } catch (const std::logic_error&) { rejected=true; }
    neural::Check(rejected);
    return neural::Cases<neural::Native>(argc,argv);
}
