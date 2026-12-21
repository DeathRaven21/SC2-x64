#include "world_idle.h"

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::idleUnits,[](auto rules,unsigned n) {
        worldselect::IdleTests<worldselect::IdleTest>(rules,n);
    });
}
