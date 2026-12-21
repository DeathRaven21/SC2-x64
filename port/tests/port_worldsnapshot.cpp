#include "worldsnapshot_native.h"

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        worldselect::SnapshotTests<worldselect::Snapshot>(rules,n);
    });
}
