#include "mauicontrol_native.h"
#include "stock_maui_layers.h"
#include "../src/moho/PrimitiveBatch.h"

namespace {
using namespace Moho;
using mauitest::Check;
using stockplay::MauiLayers;

void Quad(PrimitiveBatch& batch,char id) {
    batch.DrawQuad({0,0,0},{0,1,0},{1,1,0},{1,0,0},unsigned(id));
}
struct Recorder : PrimitiveBatch {
    std::string order;
    int selections=0,submissions=0;
    void Select(const char* name) {
        Check(!std::strcmp(name,"TAlphaBlendLinearSampleNoDepth"));
        ++selections;
    }
    void Submit() override {
        ++submissions;
        Check(!(Vertices().size()%4));
        for (std::size_t i=0;i<Vertices().size();i+=4)
            order.push_back(char(Vertices()[i].color));
    }
};
struct Control : CMauiControl {
    char id;
    Control(CMauiControl& parent,const LuaObject& table,char tag,unsigned pass,float depth)
        : CMauiControl(table,&parent),id(tag) {
        mRenderPass=pass;
        mDepth.Set(depth);
    }
    void Draw(PrimitiveBatch& batch,unsigned) override { Quad(batch,id); }
};
template<unsigned Tag> struct Group {
    static constexpr unsigned pass=Tag;
    bool active=true;
    bool Active() const { return active; }
};
} // namespace

int main() {
    maui64::State state;
    state.Run("frame={} fade={} ping={} label={} mixed={} hidden={} transparent={}");
    CMauiControl frame(state.Global("frame"));
    frame.mRootFrame=&frame;
    Group<2> labels;
    Group<8> pings;
    auto check=[&](bool cinematic,bool world,const char* expected) {
        Recorder batch;
        int top=lua_gettop(state.vm.Get());
        MauiLayers::Draw(frame,batch,1280,720,cinematic,world,labels,pings);
        Check(lua_gettop(state.vm.Get())==top);
        Check(batch.Empty() && batch.order==expected);
        Check(batch.selections==int(*expected!=0) && batch.submissions==batch.selections);
    };
    check(true,true,"");
    Control fade(frame,state.Global("fade"),'C',MauiLayers::campaign,10);
    Control ring(frame,state.Global("ping"),'P',pings.pass,4);
    Control label(frame,state.Global("label"),'T',labels.pass,6);
    Control mixed(frame,state.Global("mixed"),'M',labels.pass|pings.pass,5);
    Control hidden(frame,state.Global("hidden"),'H',labels.pass,7);
    Control transparent(frame,state.Global("transparent"),'A',pings.pass,8);
    hidden.mHidden=true;
    transparent.mAlpha=0;
    check(true,true,"PMTC");
    check(false,true,"PMT");
    check(true,false,"C");
    check(false,false,"");
    labels.active=false;
    check(true,true,"PMC");
    pings.active=false;
    check(false,true,"");
    labels.active=true;
    check(false,true,"MT");
    pings.active=true;
    // Re-sample depth, preserving insertion order on ties.
    fade.mDepth.Set(3);
    label.mDepth.Set(4);
    check(true,true,"CPTM");
    ring.mHidden=true;
    check(true,true,"CTM");
    std::puts("stock MAUI depth, visibility, stable ties and single submission passed");
}
