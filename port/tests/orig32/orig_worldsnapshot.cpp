#include "world_snapshot.h"

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        worldselect::RegisterUnitForms();
        worldselect::SnapshotTests<worldselect::Snapshot>(rules,n);
    });
}
