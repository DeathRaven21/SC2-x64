#include "../src/moho/PlatoonScout.h"
#include "../src/moho/AiSkirmishIntel.h"
#include "scoutorder_fixture.h"

namespace scoutorder {
struct Native {
    std::vector<Moho::AiSkirmishIntelData> points;
    explicit Native(Trial t) : points(t.Count()) {
        for (U j=0;j<points.size();++j) {
            auto row=t.At(j);
            auto& item=points[j];
            item.mRadar=row.radar;item.mSonar=row.sonar;item.mLOS=row.los;
            item.mPosition={row.p.x,row.p.y,row.p.z};
        }
    }
    void Sort(Trial t) {
        auto p=t.Origin();
        Moho::SortScoutPoints(points,{p.x,p.y,p.z},int(t.Budget()));
    }
    Entry At(U j) const {
        auto& row=points[j];
        auto p=row.mPosition;
        return {row.mRadar,row.mSonar,row.mLOS,{p.x,p.y,p.z}};
    }
};
} // namespace scoutorder

int main(int argc,char** argv) { return scoutorder::Cases<scoutorder::Native>(argc,argv); }
