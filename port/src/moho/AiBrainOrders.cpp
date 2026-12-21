#include "AiBrainLuaInternal.h"
#include "CreationSite.h"
#include "GameRules.h"
#include "IssueCommand.h"
#include "LuaVectorMath.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <climits>

namespace Moho {
CUnitCommand* CAiBrain::BuildStructure(Unit& builder,const char* name,
    const gpg::Vector3& position,const gpg::Vector3& secondary,float degrees,
    const CommandLine* args) {
    const float half=float(double(degrees)*draw::RadiansPerDegree*-.5);
    const float s=float(draw::Sine(half));
    const Quaternionf orientation{float(draw::Cosine(half)),s*0.f,s,s*0.f};
    if (!mSim || !mSim->mRules || !mSim->mMap || !builder.mArmy) return nullptr;
    auto* bp=mSim->mRules->FindUnit(RResId(name));
    if (!bp) return nullptr;
    auto& fp=bp->mFootprint;
    int step=std::max({8,int(fp.mSizeX),int(fp.mSizeZ)});
    SCoordsVec2 center{position.x,position.z};
    if (!FindCreationSite(*mSim,*bp,fp,center,step,builder.mArmy->Flag194(),false,false,args))
        return nullptr;
    auto y=float(mSim->mMap->TerrainHeight(center.x,center.z));
    CommandUnits units;
    units.Insert(&builder);
    auto cell=SOCellPos::FromCenter(center,fp.mSizeX,fp.mSizeZ);
    SUnitCommand order(UNITCOMMAND_BuildMobile);
    order.mTarget={STITARGET_Position,{0xf0000000u},{center.x,y,center.z}};
    order.mSecondaryTarget={STITARGET_Position,{0xf0000000u},secondary};
    order.mBlueprint=bp;
    order.mOrientation=orientation;
    order.mCells.InsertRange(order.mCells.end(),&cell,&cell+1);
    return UNIT_IssueCommand(*mSim,order,units,false,UNIT_CanIssueCommand);
}

bool CAiBrain::BuildUnit(Unit& builder,RUnitBlueprint* bp,int count) {
    if (!builder.mBuilder || !bp || !mSim) return false;
    auto issue=builder.mAlternateQueue ? UNIT_IssueAlternateCommand : UNIT_IssueCommand;
    CommandUnits units;
    units.Insert(&builder);
    for (int i=0;i<count;++i) {
        SUnitCommand order(UNITCOMMAND_BuildFactory);
        order.mBlueprint=bp;
        issue(*mSim,order,units,false,UNIT_CanIssueCommand);
    }
    // The status only describes builder and blueprint eligibility. Individual
    // orders can be refused, or the caller can ask for zero repetitions.
    return true;
}

bool CAiBrain::BuildUnit(Unit& builder,const char* name,int count) {
    auto* bp=mSim && mSim->mRules ? mSim->mRules->FindUnit(RResId(name)) : nullptr;
    return bp && BuildUnit(builder,bp,count);
}

namespace ai_lua {
namespace {
int Truncate(float x) {
    return x>=-0x1p31f && x<0x1p31f ? int(x) : INT_MIN;
}

int BuildStructure(lua_State* L,CAiBrain& brain,AiBrainLuaHost& host) {
    auto* builder=Unit::Require(L,2);
    if (!lua_istable(L,4)) throw LuaRuntimeError("expected location table");
    auto component=[L](int index) {
        lua_rawgeti(L,4,index);
        float result=LuaArgument(L,-1).ToNumber();
        lua_pop(L,1);
        return result;
    };
    gpg::Vector3 position{component(1),0,component(2)},secondary{};
    float angle=component(3);
    if (lua_objlen(L,4)>3) secondary={component(4),0,component(5)};
    if (LuaArgument(L,5).ToBoolean()) {
        auto start=Army(brain).GetStartPosition();
        position.x+=start.x;
        position.z+=start.y;
    }
    auto* order=brain.BuildStructure(*builder,String(L,3),position,secondary,angle,&host.Arguments());
    // The reservation uses the requested coordinates, before site snapping.
    brain.ReserveBuild(builder,order,{Truncate(position.x),Truncate(position.z)});
    return 1;
}

int BuildUnit(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    auto* builder=Unit::Require(L,2);
    if (lua_type(L,3)==LUA_TSTRING)
        brain.BuildUnit(*builder,String(L,3),LuaArgument(L,4).ToInteger());
    // Both methods return one existing stack slot without pushing a result.
    return 1;
}
} // namespace

const LuaBinding buildStructure[]{
    {"BuildStructure","brain:BuildStructure(builder, structureName, locationInfo)",Method<BuildStructure>}
};
const LuaBinding buildUnit[]{
    {"BuildUnit","brain:BuildUnit()",Method<BuildUnit>}
};
} // namespace ai_lua
} // namespace Moho
