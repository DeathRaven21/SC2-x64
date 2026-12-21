#include "freshmodel.h"
#include "propbones_fixture.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/Prop.h"
#include "../src/moho/PropLua.h"

namespace propbones {
using namespace Moho;
static freshscript::Model* model;
static const Trial* sample;
static U created;
static int AssignMesh(lua_State* L) {
    auto* e=Entity::Require(L,1);
    Verify(e->mConstant.mEntity.value==0x2ff00000+created);
    if (created++ ? sample->childMesh:sample->parentMesh) model->Install(e);
    return 0;
}

static void Play(Sim& s,const Trial& d) {
    using armycreate::Show;
    freshscript::Model m("/test/rock.scm");
    sample=&d;model=&m;created=0;
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    lua_register(s.mLua,"assign_mesh",AssignMesh);
    VTransform pose;
    std::memcpy(&pose,d.origin,sizeof pose);
    auto* parent=CreateProp(s,"rock",pose,1.f,true);
    Verify(parent && created==1);
    std::memcpy(&parent->mVariable.mUnknown0C,d.scale,sizeof d.scale);
    parent->mDirty.Unlink();
    int top=lua_gettop(s.mLua);
    freshscript::Probe(s.mLua,d.probe);
    Verify(lua_gettop(s.mLua)==top && created==d.expected+2);
    Show(unsigned(s.mDestroyed.size()));
    Show(ActivePropInstances());
    for (U i=0;i<created;++i) {
        auto* p=s.mEntities->Find(EntId{0x2ff00000+i});
        Verify(p && p->AsProp());
        Show(p->mConstant.mEntity.value);
        Show(p->mConstant.mUnknown0C);
        Show(p->mUnknown1A1);
        Show(!p->mDirty.Empty());
        floats::Print(p->mVariable.mUnknown0C);
        floats::Print(p->mVariable.mTransform28);
        floats::Print(p->mVariable.mTransform44);
        floats::Print(p->mPendingCoords);
        floats::Print(p->mPendingScale);
    }
    gpg::fastvector_n<Prop*,20> parts;
    Prop* refs[42];
    for (U i=0;i<std::size(refs);++i)
        refs[i]=s.mEntities->Find(EntId{0x2ff00000+i%created})->AsProp();
    for (U n:{7,2,4,1,9,42}) {
        parts.InsertRange(parts.begin()+parts.size()/2,refs,refs+n);
        Show(unsigned(parts.size()));
        Show(unsigned(parts.capacity()));
        for (auto* p:parts) Show(p->mConstant.mEntity.value);
    }
    for (int i=0;i<3;++i) {
        if (i) parts.InsertRange(parts.begin(),refs,refs+42);
        parts.ResetStorage();
        parts.ResetStorage();
        Verify(parts.begin()==parts.mInline && parts.empty() && parts.capacity()==20);
    }
    model=nullptr;sample=nullptr;
}
} // namespace propbones

int main(int argc,char** argv) {
    return freshscript::Cases<propbones::Trial,Moho::PropLuaBindings>(argc,argv,propbones::Play);
}
