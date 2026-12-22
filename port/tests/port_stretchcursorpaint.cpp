#include "worldidle_native.h"
#include "Camera.h"
#include "SpatialTree.h"
#include "StretchCursor.h"
#include "WorldViewPad.h"
#include "stretchcursorpaint_fixture.h"

namespace stretchcursor {
using namespace Moho;
static U BrushMask(const UserSelection& s) {
    U mask=0;
    for (auto& item:s) mask|=1u<<((item.second.Get()->mId.value&15)-12);
    return mask;
}

struct NativePaint : worldselect::Input {
    struct Listener final : Moho::Listener<const UserSelectionChange&> {
        void OnEvent(const UserSelectionChange& change) override {
            std::printf(" sel%u",BrushMask(change.current));
        }
    } selected;
    struct Camera final : WorldCamera {
        float distance=0;
        float Distance() const override { return distance; }
        void Orbit(float,float) override { Check(false); }
        void Adjust(float) override { Check(false); }
        void Pan(float,float) override { Check(false); }
        void Reset() override { Check(false); }
        void SetPointer(float,float) override { Check(false); }
        void Zoom(float) override { Check(false); }
        void SetStickStrength(float) override { Check(false); }
        void CapturePointer(bool) override { Check(false); }
    } camera;
    draw::Camera projection;
    SpatialTree tree;
    SpatialTreeEntry entries[3];
    UserArmyContext player{0};
    UserArmy armies[2];
    ReticleHost host;
    bool frame=false;
    UIReticleManager cursor{host};
    NativePaint(worldselect::Data& data,RRuleGameRules* rules) : Input(data,rules) {
        CameraSetup(projection);
        tree.Resize(256,256);
        input.selection.scene=&tree;
        input.selection.camera=&projection;
        input.camera=&camera;
        host.world=&input;
        orders.selectionChanged.Subscribe(selected);
        orders.endCommandMode=[] {};
        services.sound=Sound;
        orders.player=&player;
        orders.armies.clear();
        for (auto& army:armies) {
            army.mConstant.mIndex=unsigned(player.armies.size());
            player.armies.push_back(&army);
            orders.armies.push_back(&army.mVariable);
        }
        host.issueAttack=[](const UserSelection& s,const SUnitCommand& command,bool clear) {
            float data[5]{};
            std::memcpy(data,&command.mOrientation,16);
            data[4]=command.mScale;
            auto& target=command.mTarget;
            Check(!target.mPosition.x && !target.mPosition.y && !target.mPosition.z);
            Order(U(s.size()),command.mType,target.mType,target.mEntity.value,
                  command.mFormationId,data,clear);
        };
    }
    void Begin(PaintTrial t) {
        camera.distance=t.Distance();
        host.controller=t.Pad();
        host.input.right=t.Right();
        input.pad.areaMode=t.Mode();
        input.areaSelection=t.Mode()!=0;
        frame=t.Frame();
        if (frame) {
            cursor.panel.enabled=true;
            host.input.shift=true;
            input.pad.areaMode=0;
            WorldViewPad::held=int(t.Mode());
            input.areaSelection=false;
            input.selection.capturePointer=[](bool active) { if (!active) std::printf(" cancel"); };
            input.BeginSelection(MauiEvent{},WorldCursor{});
        }
        cursor.paint.radius=-1;
        cursor.paint.minRadius=5;cursor.paint.maxRadius=29;
        cursor.paint.minZoom=20;cursor.paint.maxZoom=400;
        view.cursor={t.Center(),1,24};
        view.pointerX=t.Mouse();
        view.pointerY=64;
        view.army=t.Focus();
        auto& enemies=armies[1].mVariable.mSets[ALLIANCE_Enemy];
        if (t.Enemy()) enemies.Add(0);
        else enemies.Remove(0);
        services.formationId=t.i&7;
        services.orientation={.25f,.5f,.75f,1};
        services.scale=1.25f;
        host.canAttack=[t](const UserUnit&,const UserEntity& u) { return t.Attack(u.mId.value); };
        input.selection.bounds=[t](const UserUnit& u,draw::Box3f&) {
            return t.Visual((u.mId.value&15)-12);
        };
        orders.entities.clear();
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mId={t.Id(j)};
            orders.entities[t.Id(j)]=&u;
            u.mBlueprint=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(t.Category(j)));
            u.mUnitVariable.mMovement=ERuleBPUnitMovementType(t.Movement(j));
            u.mUnitVariable.mUnknown20=std::uint64_t(t.Upgrading(j))<<37;
            u.mAttachedTo={t.Attached(j)?12u:0xf0000000u};
            u.mDead=t.Dead(j);
            u.mFlags698=t.Blocked(j)?32:0;
            if (t.Selected()&(1u<<j)) view.selected.try_emplace(j,&u);
            if (j==0 && t.Prepaint()) cursor.painted.try_emplace(&u,&u);
            float x=t.X(j);
            entries[j].Attach(tree,static_cast<UserEntity*>(&u),t.Layer(j),{{x-1,0,23},{x+1,2,25}});
        }
        gpg::fastvector_n<void*,100> hits;
        tree.Query(gpg::Sphere{view.cursor,13},hits);
        std::printf(" q%u",unsigned(hits.size()));
    }
    void Step() {
        if (frame) {
            cursor.Update(.25f);
            Check(!input.SelectionDrag());
        } else cursor.PaintArea();
        EndPaint(cursor.AreaMode(),Bits(cursor.paint.radius),
                 BrushMask(cursor.painted),BrushMask(orders.highlighted));
    }
    void End() {
        cursor.painted.clear();
        view.selected.clear();
        orders.highlighted.clear();
        for (auto& entry:entries) entry.Detach();
    }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    return RunIdle(argc,argv,stretchcursor::records,[](auto rules,unsigned n) {
        stretchcursor::TestPaint<stretchcursor::NativePaint>(rules,n);
    });
}
