#include "../src/moho/UserMeshSight.h"
#include "../src/moho/UserResearch.h"
#include "../src/moho/STIEntityVariable.h"
#include "modelsight_fixture.h"

namespace modelsight {
using namespace Moho;
struct Native {
    STIMap map{width,height};
    UserArmyContext player{0};
    UserArmy armies[4];
    UserMeshSight sight;
    UserEntity entity;
    SSTIEntityVariableData data;
    bool shown,hasModel;

    explicit Native(const Sample& s)
        : sight{player,s.focus,s.local,s.fog},shown(s.shown),hasModel(s.hasModel) {
        for (U i=0;i<4;++i) {
            auto& a=armies[i];
            player.armies.push_back(&a);
            a.mConstant.mIndex=i;
            a.mVariable.mUnknown160=!s.active[i];
            for (U k=0;k<4;++k) if (s.allies[i]&(1u<<k)) a.mVariable.mSets[ALLIANCE_Ally].Add(k);
            if (!s.enabled[i]) continue;
            for (U k=0;k<2;++k) {
                auto& grid=a.mConstant.mGrids[k];
                grid=std::make_shared<CIntelGrid>(map,2<<k);
                for (int z=0;z<grid->Height();++z) for (int x=0;x<grid->Width();++x)
                    grid->Cell(x,z)=s.Value(i,k,z*grid->Width()+x);
            }
        }
        entity.mId={s.id};
        entity.mLayer=ELayer(s.layer);
        entity.mPosition={s.pos[0],s.pos[1],s.pos[2]};
    }
    bool Cell(U army,U mask,int x,int z) const {
        return sight.VisibleCell(armies[army],{x,z},mask);
    }
    bool At(U army,U mask,const float* p) const {
        return sight.VisibleAt(armies[army],{p[0],p[1],p[2]},mask);
    }
    bool Area(U army,const float* r) const {
        return sight.VisibleArea(armies[army],{r[0],r[1],r[2],r[3]});
    }
    bool Cells(U army,U mask,const int* a,const int* b) const {
        return sight.VisibleCells(armies[army],{a[0],a[1],a[2],a[3]},{b[0],b[1],b[2],b[3]},mask);
    }
    bool ReleaseProp() const { return sight.ShouldReleaseProp(entity); }
    bool Hidden(U mode) const { return sight.Hidden(entity,EVisibilityMode(mode),shown); }
    bool Update(U mode,bool enabled) {
        data.mVisibility=EVisibilityMode(mode);
        data.mUnknown119=enabled;
        sight.Update(shown,entity,data,hasModel);
        return shown;
    }
};
} // namespace modelsight
int main(int argc,char** argv) { return modelsight::Run<modelsight::Native>(argc,argv); }
