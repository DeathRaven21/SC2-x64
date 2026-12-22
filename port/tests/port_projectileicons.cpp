#include "../src/moho/ProjectileIcons.h"
#include "../src/moho/UserMeshSight.h"
#include "projectileview_native.h"
#include "projectileicons_fixture.h"

namespace projectileview {
struct Host : Scene {
    STIMap map{mapSize,mapSize};
    void Draw(const IconView& v) {
        Apply(v);
        camera.inverseView={};
        for (U j=0;j<6;++j) camera.world.planes[j]=v.planes[j];
        camera.world.Rebuild();
        frame->fogOfWar=v.fog;
        frame->localArmy=1;
        orders.view.army=v.focus;
        for (U j=0;j<3;++j) {
            auto& a=*frame->Player().Army(j);
            a.mVariable.mArmyColor=v.colors[j];
            for (U k=0;k<3;++k)
                if (v.allies[j]&(1u<<k)) a.mVariable.mSets[ALLIANCE_Ally].Add(k);
            for (U k=0;k<2;++k) {
                auto& grid=a.mConstant.mGrids[k];
                grid=std::make_shared<CIntelGrid>(map,2<<k);
                for (int z=0;z<grid->Height();++z) for (int x=0;x<grid->Width();++x)
                    grid->Cell(x,z)=v.Cell(j,k,z*grid->Width()+x);
            }
        }
        for (U j=0;j<v.count;++j) {
            auto& bp=*blueprints[j];
            if (v.mask&(1u<<j)) rules.projectiles.Add(bp);
            bp.mDisplay.mStrategicIconSize=v.sizes[j];
            bp.mDisplay.mStrategicIconIgnoreIntel=v.ignore[j];
            frame->Entries().at(v.objects[j].id).object->mLayer=ELayer(v.layers[j]);
        }
        auto texture=target.cache.Solid(~0u);
        texture->width=v.w;
        texture->height=v.h;
        draw::ProjectileIndicatorSettings settings;
        settings.icons=v.enabled;
        settings.yellow=v.yellow;
        settings.glow=v.glow;
        settings.lod=v.lod;
        settings.glowMin=v.glowMin;
        settings.glowMax=v.glowMax;
        settings.glowPeriod=v.period;
        draw::ProjectileIcons markers;
        for (int t=0;t<3;++t) {
            markers.Draw(target,*frame,orders,camera,v.distance,v.fraction,v.elapsed,settings);
            Print(Bits(markers.GlowTime()));
        }
    }
};
} // namespace projectileview

int main(int argc,char** argv) {
    return projectileview::Run<projectileview::Host>(argc,argv);
}
