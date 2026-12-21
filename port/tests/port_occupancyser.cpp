#include "occupancyser_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/OccupancyArchive.h"
#include "../src/moho/STIMap.h"

namespace occupancyser {
using namespace Moho;
using namespace gpg;
struct Native {
    STIMap map{8,8};
    BitArray2D ground{8,8},water{8,8};
    Native() {
        OCCUPANCY_RegisterArchive();
        OCCUPANCY_RegisterArchive();
        SER_RunHelpers();
        auto* type=bptest::Describe<BuildOccupancy>();
        Check(RTYPE_Of<BuildOccupancy>()==type);
    }
    void Save(FILE* f,U n) {
        BuildOccupancy grids[]={{map,ground,water},{map,water,ground}};
        for (U i=0;i<n;++i) {
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            for (auto& grid:grids) {
                if (i%6>=3) a.PreRegisterOwned(REF_MakeDynamic(&grid));
                else archive_fields::Field(a,grid);
            }
            for (U j=0;j<3;++j) {
                U k=Pick(i,j);
                archive_fields::TransferUnowned(a,k==2 ? nullptr:grids+k);
            }
            Check(!a.mResets && a.mPointers.size()==2);
        }
    }
    void Load(FILE* f,U n) {
        BuildOccupancy grids[]={{map,water,ground},{map,ground,water}};
        for (U i=0;i<n;++i) {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            for (auto& grid:grids) {
                grid.dirty=(i&1)!=0;
                if (i%6>=3) a.PreRegister(REF_MakeDynamic(&grid));
                else archive_fields::Field(a,grid);
                Check(grid.dirty==bool(i&1));
            }
            Check(&grids[0].ground==&water && &grids[1].ground==&ground);
            for (U j=0;j<3;++j) {
                U k=Pick(i,j);
                auto* p=grids;
                archive_fields::TransferUnowned(a,p);
                Check(p==(k==2 ? nullptr:grids+k));
            }
            Check(a.mPointers.size()==2);
            for (auto& p:a.mPointers) Check(p.mState==kTrackOwned);
        }
    }
};
} // namespace occupancyser

int main(int argc,char** argv) {
    return anires::Run<occupancyser::Native>(argc>1?std::atoi(argv[1]):512,"occupancy64.tmp");
}
