#include "shape_batch.h"
#include "../src/moho/BuildOrderOverlay.h"
#include "../src/moho/Camera.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"
#include "buildoverlay_fixture.h"

namespace buildoverlay {
using namespace Moho;
struct Target final : draw::BuildOrderTarget {
    struct Rules final : RRuleGameRules {
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    RUnitBlueprint bp[2]{{"first",&rules},{"second",&rules}};
    Terrain terrain;
    STIMap map{256,256};
    shapes::Session batch;
    PrimitiveBatch& Queue() override { return batch; }
    void Select(const char* name) override { std::printf("%s ",name); }
    void White() override { std::putchar('w'); }
    static gpg::Vector3 Point3(Point p) { return {p.x,p.y,p.z}; }

    void Check(const Sample& s) {
        draw::Camera camera;
        std::memcpy(&camera.pixel,s.pixel,sizeof s.pixel);
        std::memcpy(&camera.matrices.projection,s.projection,sizeof s.projection);
        std::memcpy(&camera.matrices.view,s.view,sizeof s.view);
        map.SetWater(s.water,s.level);
        for (unsigned i=0;i<2;++i) {
            const auto& v=s.bp[i];
            auto& p=bp[i].mPhysics;
            bp[i].mFootprint.mSizeX=v.width;
            bp[i].mFootprint.mSizeZ=v.depth;
            p.mSkirtOffsetX=v.x;p.mSkirtOffsetZ=v.z;
            p.mSkirtSizeX=v.skirtWidth;p.mSkirtSizeZ=v.skirtDepth;
            p.mMaxGroundVariation=v.limit;
        }
        draw::HeightField field{terrain.data.data(),257,257};
        draw::DrawBuildFootprint(batch,camera,bp[0],Point3(s.point[0]),s.color,&field,map,s.minimum);
        batch.Flush();
        UserCommandDB db{0};
        for (U i=0;i<s.count;++i) {
            SSTICommandConstantData constant;
            constant.mId=ids[i];
            constant.mBlueprint=bp+(i&1);
            auto& c=db.Create(constant,false,1);
            c.mVariable.mType=(i&1)?UNITCOMMAND_Move:UNITCOMMAND_BuildMobile;
            c.mVariable.mTarget={STITARGET_Position,{0xf0000000u},Point3(s.point[i])};
            if ((s.changeType>>i)&1) c.SetType(2,(i&1)?UNITCOMMAND_BuildMobile:UNITCOMMAND_Move);
            if ((s.move>>i)&1) {
                UserCommandTarget target;
                target.type=STITARGET_Position;
                target.position=Point3(s.point[i+1]);
                c.SetTarget(3,target);
            }
        }
        UserEntityMap entities;
        draw::DrawBuildOrders(*this,camera,db,entities,map,s.minimum);
    }
};
} // namespace buildoverlay

int main(int argc,char** argv) {
    buildoverlay::Target target;
    return buildoverlay::Run(argc,argv,[&](const auto& t){ target.Check(t); });
}
