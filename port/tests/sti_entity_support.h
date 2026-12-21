#pragma once
#include "aniresource_native.h"
#include "sca_fixture.h"
#include "../src/moho/STIEntityInfo.h"
#include "../src/moho/EntityBlueprint.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ScaResource.h"

namespace sti64 {
using namespace Moho;
using anires::Check;
using anires::U;

struct EntitySetup {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    struct Entity : REntityBlueprint {
        using REntityBlueprint::REntityBlueprint;
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REntityBlueprint>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } entity{"entity",&spec};
    RMeshBlueprint mesh{"mesh",&spec};
    anires::Files files;
    ResourceManager manager{nullptr,anires::Hooks()};
    CScaResourceFactory factory{&manager,anires::Copy};
    gpg::RType* types[6]{};
    EntitySetup() {
        anires::input=&scatest::file;
        anires::sequence=1;
        scatest::Generate(1);
        STI_RegisterEntityInfo();
        STI_RegisterEntityInfo();
        gpg::SER_RunHelpers();
        gpg::RTYPE_Register(&typeid(Entity),entity.GetClass(),".?AVREntityBlueprint@Moho@@");
        manager.Initialize();
        Type<SSTIEntityConstantData>(0);
        Type<SSTIEntityAttachInfo>(1);
        Type<SSTIEntityOrnamentInfo>(2);
        Type<SSTIUVManipulatorInfo>(3);
        Type<SSTIUserThreadAnimationInfo>(4);
        Type<EntityAttributes>(5);
    }
    template<class T> void Type(int i) {
        auto* t=types[i]=gpg::RTYPE_Of<T>();
        Check(t && t->mSize==sizeof(T) && t->mSerSave && t->mSerLoad);
        std::printf("%s %u\n",t->GetName(),unsigned(t->mVersion));
    }
    ~EntitySetup() { manager.Shutdown(); }
    std::shared_ptr<RScaResource> Animation() {
        auto resource=GetScaResource(manager,anires::Name(".sca").c_str());
        Check(resource!=nullptr);
        return resource;
    }
    void Bind(gpg::WriteArchive& a) {
        a.PreRegisterOwned(entity.GetDerivedObjectRef());
        a.PreRegisterOwned(mesh.GetDerivedObjectRef());
    }
    void Bind(gpg::ReadArchive& a) {
        a.PreRegister(entity.GetDerivedObjectRef());
        a.PreRegister(mesh.GetDerivedObjectRef());
    }
};
} // namespace sti64
