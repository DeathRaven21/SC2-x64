#include "CameraLua.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "LuaVectors.h"
#include "HeightMap.h"
#include "STIMap.h"
#include "UserModelView.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace Moho {
CameraImpl& RequireCamera(lua_State* L,int index) {
    return *RequireScriptObject<CameraImpl>(L,index);
}
LuaFactory& CameraLuaFactory() {
    static LuaMetatableFactory factory;                                       // 0x1577eac
    return factory;
}
namespace {
using ani_lua::Invoke;
constexpr float radians=.01745329238474369f;
constexpr float degrees=57.295780181884766f;
CameraList& Cameras(lua_State* L) { return *static_cast<CameraList*>(LuaBindingContext(L)); }
CameraImpl* World(lua_State* L) { return Cameras(L).Find("WorldCamera"); }
float Number(lua_State* L,int index) { return LuaArgument(L,index).ToNumber(); }
int Result(lua_State* L,float v) { lua_pushnumber(L,v);return 1; }

int GetCamera(lua_State* L) {                                                  // 0x9c1730
    const char* name=lua_tostring(L,1);
    auto* camera=name?Cameras(L).Find(name):nullptr;
    if (!camera || !camera->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

float CellCenter(float v) {
    // The game rounds to an integer then sign-extends its low 16 bits.
    const float n=std::nearbyint(v-.5f);
    const int i=n>=-0x1p31f && n<0x1p31f ? int(n) : 0;
    return float(std::int16_t(i))+.5f;
}
int MoveToRegion(lua_State* L) {                                              // 0x9c1810
    auto& c=RequireCamera(L);
    const auto r=SCR_ReadRect(LuaObject(L,2));
    if (!c.tracking.terrain) return 0;
    const auto heights=c.tracking.terrain->Heights().View();
    auto corner=[&](float x,float z) {
        x=CellCenter(x);
        z=CellCenter(z);
        return gpg::Vector3{x,float(heights.Sample(x,z)),z};
    };
    c.FocusBounds({corner(r.x0,r.y0),corner(r.x1,r.y1)},Number(L,3));
    return 0;
}
int Reset(lua_State* L) {                                                     // 0x9c21c0
    auto& c=RequireCamera(L);
    if (c.tracking.terrain) c.ResetWorld(*c.tracking.terrain);
    return 0;
}

// The session is independent of the camera registry and can be absent.
UserEntity* Subject(lua_State* L,int slot,const UserEntityMap& db) {
    const char* text=LuaArgument(L,slot).ToString();
    if (!text) return nullptr;
    const auto it=db.find(unsigned(std::atoi(text)));
    return it==db.end()?nullptr:it->second;
}

int AimAt(lua_State* L,bool follow) {
    auto& c=RequireCamera(L);
    const auto* db=static_cast<const UserEntityMap*>(LuaBindingContext(L));
    if (!db) return 0;
    UserSelection selection;
    if (lua_istable(L,2)) {
        const int count=int(LuaLength(L,2));
        for (int i=1;i<=count;++i) {
            lua_rawgeti(L,2,i);
            if (auto* entity=Subject(L,-1,*db)) selection.try_emplace(entity,entity);
            // The original leaves fetched IDs on the stack while it reads
            // slots 3 and 4. Missing arguments can therefore inherit an ID.
            // Later slots are never read, even with a very large selection.
            if (lua_gettop(L)>4) lua_pop(L,1);
        }
    }
    c.FocusSelection(selection,follow,Number(L,3),Number(L,4));
    return 0;
}
int TrackEntities(lua_State* L) { return AimAt(L,true); }                     // 0x9c22f0
int TargetEntities(lua_State* L) { return AimAt(L,false); }                   // 0x9c2630

int NoseCam(lua_State* L) {                                                  // 0x9c2910
    auto& c=RequireCamera(L);
    const auto* db=static_cast<const UserEntityMap*>(LuaBindingContext(L));
    if (!db) return 0;
    UserSelection selection;
    int bone=-1;
    if (auto* entity=Subject(L,2,*db)) {
        selection.try_emplace(entity,entity);
        // 0x50e350 accepts numbers as strings before the integer branch.
        if (const char* name=LuaArgument(L,7).ToString()) bone=FindUserBone(entity,name);
    }
    c.FollowSelection(selection,Number(L,3),Number(L,4),Number(L,5),Number(L,6),bone);
    return 0;
}

float NearZoom(const CameraImpl& c) {
    return c.controller?c.settings.controllerNearZoom:c.settings.nearZoom;
}
int RevertToDefault(lua_State* L) {                                           // 0x9c4b10
    auto& c=RequireCamera(L);
    auto& list=Cameras(L);
    const float seconds=Number(L,2),zoom=Number(L,3);
    const char* module=LuaArgument(L,4).ToString();
    const char* table=LuaArgument(L,5).ToString();
    if (!module || !table) throw LuaRuntimeError("Expected camera defaults module and table");
    const auto heading=c.Yaw(),tilt=c.Pitch();
    list.Defaults().Load(L,c,module,table,&list);
    c.SetAngles(heading,tilt);

    // Pitch uses the old zoom, before the new requested range is clamped.
    const float low=NearZoom(c),high=c.MaxDistance();
    const float current=seconds==0?c.TargetDistance():c.Distance();
    const float lo=float(std::log(double(low))),hi=float(std::log(double(high)));
    const float d=float(std::log(double(current)));
    const float t=(std::max(lo,std::min(hi,d))-lo)/(hi-lo);
    const float pitch=(t*(c.settings.farPitch-c.settings.nearPitch)+c.settings.nearPitch)*radians;
    const float range=std::max(low,std::min(high,zoom));
    c.MoveTo(c.goal,c.targetYaw,pitch,range,c.tracking.targetFov,seconds);
    return 0;
}

int Move(lua_State* L,bool timed) {
    auto& c=RequireCamera(L);
    const auto position=SCR_ReadVector3(LuaObject(L,2));
    const auto hpr=SCR_ReadVector3(LuaObject(L,3));
    const float zoom=Number(L,4),seconds=timed?Number(L,5):0;
    const int lens=timed?6:5;
    float fov=c.tracking.targetFov;
    if (c.lockFov && !lua_isnoneornil(L,lens)) fov=Number(L,lens)*radians;
    c.MoveTo(position,hpr.x,hpr.y,zoom,fov,seconds);
    return 0;
}
int SnapTo(lua_State* L) { return Move(L,false); }                            // 0x9c1b70
int MoveTo(lua_State* L) { return Move(L,true); }                             // 0x9c1e80
int HoldRotation(lua_State* L) { RequireCamera(L).StartOrbit();return 0; }     // 0x9c2c70
int RevertRotation(lua_State* L) { RequireCamera(L).Reset();return 0; }       // 0x9c2da0
int SetZoom(lua_State* L) {                                                   // 0x9c2ed0
    auto& c=RequireCamera(L);
    c.MoveToDistance(Number(L,2),Number(L,3));
    return 0;
}
int SetTargetZoom(lua_State* L) {                                             // 0x9c30a0
    auto& c=RequireCamera(L);
    // The extra value only overrides the default for exactly three slots.
    c.SetZoomRequest(Number(L,2),lua_gettop(L)==3?Number(L,3):1.1f);
    return 0;
}
int CameraZoom(lua_State* L) { RequireCamera(L).Zoom(Number(L,2));return 0; } // 0x9c3270
int SetAccMode(lua_State* L) {                                                // 0x9c33e0
    auto& c=RequireCamera(L);
    if (auto* mode=LuaArgument(L,2).ToString()) c.SetAccMode(mode);
    return 0;
}
int GetZoom(lua_State* L) { return Result(L,RequireCamera(L).Distance()); }   // 0x9c3560
int GetFocusPosition(lua_State* L) {                                          // 0x9c36b0
    SCR_VectorObject(L,RequireCamera(L).Focus()).Push();
    return 1;
}
int SaveSettings(lua_State* L) {                                              // 0x9c3850
    auto& c=RequireCamera(L);
    lua_newtable(L);
    SCR_VectorObject(L,c.Focus()).Push();
    lua_setfield(L,-2,"Focus");
    lua_pushnumber(L,c.Distance());lua_setfield(L,-2,"Zoom");
    lua_pushnumber(L,c.Pitch());lua_setfield(L,-2,"Pitch");
    lua_pushnumber(L,c.Yaw());lua_setfield(L,-2,"Heading");
    return 1;
}
int RestoreSettings(lua_State* L) {                                           // 0x9c3ab0
    auto& c=RequireCamera(L);
    lua_getfield(L,2,"Focus");
    const LuaObject focus(L,-1);
    lua_getfield(L,2,"Zoom");
    lua_getfield(L,2,"Pitch");
    lua_getfield(L,2,"Heading");
    const float zoom=Number(L,-3),pitch=Number(L,-2),heading=Number(L,-1);
    c.MoveTo(SCR_ReadVector3(focus),heading,pitch,zoom,c.tracking.targetFov,0);
    c.StopTracking();
    c.Reset();
    return 0;
}
int GetTargetZoom(lua_State* L) { return Result(L,RequireCamera(L).TargetDistance()); } // 0x9c3de0
int GetMaxZoom(lua_State* L) { return Result(L,RequireCamera(L).MaxDistance()); }       // 0x9c3f20
int GetMinZoom(lua_State* L) {                                                // 0x9c4000
    // The original reads shared defaults even when called without self.
    auto* c=World(L);
    if (!c) return Result(L,CameraSettings{}.nearZoom);
    return Result(L,NearZoom(*c));
}
int Spin(lua_State* L) {                                                      // 0x9c4150
    auto& c=RequireCamera(L);
    c.SetOrbitRates(Number(L,2),Number(L,3));
    return 0;
}
int CameraSpin(lua_State* L) {                                                // 0x9c4360
    auto& c=RequireCamera(L);
    c.Orbit(Number(L,2),Number(L,3));
    return 0;
}
int UseGameClock(lua_State* L) { RequireCamera(L).gameClock=1;return 0; }      // 0x9c4530
int UseSystemClock(lua_State* L) { RequireCamera(L).gameClock=0;return 0; }    // 0x9c4660
int EnableEaseInOut(lua_State* L) { RequireCamera(L).tracking.customTangents=true;return 0; }
int DisableEaseInOut(lua_State* L) { RequireCamera(L).tracking.customTangents=false;return 0; }
int JoyStickDead(lua_State* L) {                                              // 0x9c49d0
    RequireCamera(L).joyStickDead=LuaArgument(L,2).ToBoolean();
    return 0;
}
int UseAbsoluteCoords(lua_State* L) {                                        // 0x9c4ff0
    RequireCamera(L).SetAbsoluteCoords(LuaArgument(L,2).ToBoolean());
    return 0;
}
int UseAbsoluteFOV(lua_State* L) {                                           // 0x9c5140
    RequireCamera(L).lockFov=LuaArgument(L,2).ToBoolean();
    return 0;
}
int SetAbsoluteFOV(lua_State* L) {                                           // 0x9c5280
    auto& c=RequireCamera(L);
    const float value=Number(L,2);
    if (c.lockFov) c.MoveToFov(value*radians,Number(L,3));
    return 0;
}

int GetCameraPositionAndZoom(lua_State* L) {                                  // 0x9c5430
    if (auto* c=World(L)) {
        const auto p=c->Target();
        lua_pushnumber(L,p.x);
        lua_pushnumber(L,p.y);
        lua_pushnumber(L,p.z);
        lua_pushnumber(L,c->Distance());
    } else {
        for (int i=0;i<4;++i) lua_pushnil(L);
    }
    return 4;
}
int GetCameraRotationAngle(lua_State* L) {                                    // 0x9c55b0
    if (auto* c=World(L)) return Result(L,c->Yaw()*degrees);
    lua_pushnil(L);
    return 1;
}
int EnableReticleDrift(lua_State* L) {                                        // 0x9c59c0
    if (auto* c=World(L)) c->reticleDrift=LuaArgument(L,1).ToBoolean();
    return 0;
}
int CameraSetMinNearClipNIS(lua_State* L) {                                   // 0x9c5a00
    CameraMinNearClipNIS=Number(L,1);
    return 0;
}

const LuaBinding lookup{"GetCamera","GetCamera(name)",Invoke<GetCamera>};
const LuaBinding methods[]{
    {"MoveToRegion","Camera:MoveTo(region[,seconds])",Invoke<MoveToRegion>},
    {"SnapTo","Camera:SnapTo(position, orientationHPR, zoom, [fov])",Invoke<SnapTo>},
    {"MoveTo","Camera:MoveTo(position, orientationHPR, zoom, seconds, [fov])",Invoke<MoveTo>},
    {"Reset","Camera:Reset()",Invoke<Reset>},
    {"HoldRotation","Camera:HoldRotation()",Invoke<HoldRotation>},
    {"RevertRotation","Camera:RevertRotation()",Invoke<RevertRotation>},
    {"SetZoom","Camera:SetZoom(zoom,seconds)",Invoke<SetZoom>},
    {"SetTargetZoom","Camera:SetTargetZoom(zoom)",Invoke<SetTargetZoom>},
    {"CameraZoom","Camera:CameraZoom(zoom)",Invoke<CameraZoom>},
    {"SetAccMode","Camera:SetAccMode(accTypeName)",Invoke<SetAccMode>},
    {"GetZoom","Camera:GetZoom()",Invoke<GetZoom>},
    {"GetFocusPosition","Camera:GetFocusPosition()",Invoke<GetFocusPosition>},
    {"SaveSettings","Camera:SaveSettings()",Invoke<SaveSettings>},
    {"RestoreSettings","Camera:RestoreSettings(settings)",Invoke<RestoreSettings>},
    {"GetTargetZoom","Camera:GetTargetZoom()",Invoke<GetTargetZoom>},
    {"GetMaxZoom","Camera:GetMaxZoom()",Invoke<GetMaxZoom>},
    {"GetMinZoom","Camera:GetMinZoom()",Invoke<GetMinZoom>},
    {"Spin","Camera:Spin(headingRate[,zoomRate])",Invoke<Spin>},
    {"CameraSpin","CameraSpin(x,y)",Invoke<CameraSpin>},
    {"UseGameClock","Camera:UseGameClock()",Invoke<UseGameClock>},
    {"UseSystemClock","Camera:UseSystemClock()",Invoke<UseSystemClock>},
    {"EnableEaseInOut","Camera:EnableEaseInOut()",Invoke<EnableEaseInOut>},
    {"DisableEaseInOut","Camera:DisableEaseInOut()",Invoke<DisableEaseInOut>},
    {"JoyStickDead","Camera:JoyStickDead(bool)",Invoke<JoyStickDead>},
    {"RevertToDefault","Camera:UpdateDefaults",Invoke<RevertToDefault>},
    {"UseAbsoluteCoords","Camera:UseAbsoluteCoords( bool )",Invoke<UseAbsoluteCoords>},
    {"UseAbsoluteFOV","Camera:UseAbsoluteFOV( bool )",Invoke<UseAbsoluteFOV>},
    {"SetAbsoluteFOV","Camera:SetAbsoluteFOV( FOV_in_degrees )",Invoke<SetAbsoluteFOV>},
};
const LuaBinding entityMethods[]{
    {"TrackEntities","Camera:TrackEntities(ents,zoom,seconds)",Invoke<TrackEntities>},
    {"TargetEntities","Camera:TargetEntities(ents,zoom,seconds)",Invoke<TargetEntities>},
    {"NoseCam","Camera:NoseCam(ent,pitchAdjust,zoom,seconds,transition,boneName)",Invoke<NoseCam>},
};
const LuaBinding queries[]{
    {"GetCameraPositionAndZoom","x,y,z,zoom = GetCameraPositionAndZoom()",Invoke<GetCameraPositionAndZoom>},
    {"GetCameraRotationAngle","angle = GetCameraRotationAngle()",Invoke<GetCameraRotationAngle>},
};
const LuaBinding core[]{
    {"EnableReticleDrift","Enable the reticle drift",Invoke<EnableReticleDrift>},
    {"CameraSetMinNearClipNIS","Set the minimum camera near clip for the NIS",Invoke<CameraSetMinNearClipNIS>},
};
} // namespace

void RegisterCameraLookup(lua_State* L,CameraList& cameras) {
    CameraImpl::RegisterReflection();
    LuaInitGroups groups;
    CScrLuaBinder form(groups.user,lookup,"<global>",nullptr,&cameras);
    groups.user.Apply(L);
}

void RegisterCameraMethods(lua_State* L,CameraList& cameras,UserEntityMap* entities) {
    CameraImpl::RegisterReflection();
    LuaInitGroups groups;
    auto& factory=CameraLuaFactory();
    CScrLuaBinder get(groups.user,lookup,"<global>",nullptr,&cameras);
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:methods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CameraImpl",&factory,&cameras));
    for (auto& fn:entityMethods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CameraImpl",&factory,entities));
    for (auto& fn:core)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.core,fn,"<global>",nullptr,&cameras));
    const int top=lua_gettop(L);
    groups.core.Apply(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}

void RegisterCameraSimQueries(lua_State* L,CameraList& cameras) {
    LuaInitGroups groups;
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:queries)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,&cameras));
    groups.sim.Apply(L);
}
} // namespace Moho
