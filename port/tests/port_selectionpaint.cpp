#include "../src/moho/SelectionBrush.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitBlueprint.h"
#include "scm_fixture.h"
#include "selectionpaint_fixture.h"

namespace paint {
using namespace Moho;
struct Batch final : PrimitiveBatch {
    void Select(const char* technique) { Technique(technique); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) { Bind(bool(texture)); }
    void Submit() override {
        Print(mView);
        Print(mProjection);
        Result(Topology(),Vertices().data(),U(Vertices().size()),Indices().data(),U(Indices().size()),0);
    }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Host {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    ScriptState vm;
    Batch batch;
    static std::shared_ptr<RScmResource> Model(const gpg::AxisAlignedBox& bounds) {
        using namespace scmtest;
        Generate(3);
        auto* vertices=file.data()+Get(file.data()+16);
        for (U i=0;i<Get(file.data()+24);++i)
            std::memcpy(vertices+sizeof(ScmVertex)*i,i%2 ? &bounds.low:&bounds.high,12);
        return RScmResource::Create("bracket.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
    }
    void Paint(const Sample& t,U i,const std::string& script) {
        using S=draw::SceneRenderSettings;
        Require(!vm.Run(script,"@paint"));
        S::selectionLoaded=false;
        S::selectBrackets=true;
        bp.mSelectionSizeX=t.dimensions.x;
        bp.mSelectionSizeY=t.dimensions.y;
        bp.mSelectionSizeZ=t.dimensions.z;
        bp.mSelectionCenterOffsetX=t.offset.x;
        bp.mSelectionCenterOffsetY=t.offset.y;
        bp.mSelectionCenterOffsetZ=t.offset.z;
        bp.mSelectionThickness=t.thickness;
        auto pose=[](brackets::Pose p) { return VTransform{{p.w,p.x,p.y,p.z},p.p}; };
        std::map<unsigned,UserFrameReceiver::Record> records;
        auto& r=records[1];
        if (t.unit) r.object=std::make_unique<UserUnit>();
        else r.object=std::make_unique<UserEntity>();
        auto* e=r.object.get();
        e->mId={1};
        e->mBlueprint=&bp;
        auto& data=r.data;
        data.mTransform28=pose(t.current);
        data.mTransform44=pose(t.previous);
        data.mUnknown0C=t.scale;
        data.mUnknown60=t.rate;
        data.mScmResource=Model(t.mesh);
        Require(bool(data.mScmResource));
        r.pose.SetScale(data,nullptr);
        draw::Camera camera;
        camera.pixel=t.pixel;
        camera.matrices.projection={};
        camera.matrices.view={};
        camera.matrices.projection.row[0][0]=t.scale.x;
        camera.matrices.view.row[0][0]=t.scale.z;
        Print(camera.PixelSize(t.current.p));
        draw::SelectionPass pass;
        auto load=[i](const char* file,U border) {
            return Load(file,border,i%4) ? BatchTextureCache::Get().Solid(~0u):nullptr;
        };
        draw::SelectionBrush brush(batch,load,records,pass,vm.Get());
        for (int round=0;round<2;++round) {
            if (round || i%3) {
                if (i%2) pass.AddAdditional(e);
                else view.selected[1].Set(e);
            }
            pass.highlighted[1].Set(e);
            pass.DrawConfigured(brush,camera,orders,t.fraction,0);
            Print(U(S::selectionLoaded));
        }
        Require(!vm.Run("assert(calls==1)","@paint"));
        UserEntity stale;
        stale.mId={1};
        stale.mBlueprint=&bp;
        brush.Emit(stale,t.fraction,1);
        Require(batch.Empty());
        view.selected.clear();
    }
};
} // namespace paint

int main(int argc,char** argv) { return paint::Cases<paint::Host>(argc,argv); }
