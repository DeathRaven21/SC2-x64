#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/Disk.h"
#include "meshbp_fixture.h"

namespace meshbp {
using namespace Moho;
struct Spec final : ISpec {
    int ordinal=0;
    int NextBlueprintOrdinal() override { return ++ordinal; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    bool ResolveName(std::string& s) override {
        auto previous=s;
        s=meshbp::ResolveName(s);
        return s!=previous;
    }
} spec;
struct Search final : CVirtualFileSystem {
    std::string Resolve(const char* name,DiskFileInfo* info) override {
        Check(!info);
        return meshbp::Resolve(name);
    }
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
void Setup() {
    MESH_RegisterReflection();
    MESH_RegisterReflection();
    gpg::SER_RunHelpers();
    DISK_SetFileSystem(std::make_unique<Search>());
    if (binary) return;
    using bptest::Describe;
    Describe<RMeshMaterialBlueprint>();
    Describe<RMaterialSetBlueprint>();
    Describe<RMeshBlueprintLOD>();
    Describe<RMeshBlueprint>();
    Describe<std::vector<RMeshMaterialBlueprint>>();
    Describe<std::vector<RMaterialSetBlueprint>>();
    Describe<std::vector<RMeshBlueprintLOD>>();
}
std::string Apply(bptest::Environment& env,const std::string& source) {
    RMeshBlueprint mesh("~/mesh_ref",&spec);
    mesh.mSource=source;
    bptest::CheckObject(&mesh,gpg::RTYPE_Of<RMeshBlueprint>());
    auto ref=gpg::REF_MakeDynamic(&mesh);
    auto ok=env.Apply(ref);
    trace.clear();
    mesh.PostLoad();
    auto result=bpdata::U32(ok)+env.Snapshot(ref)+bpdata::U32(mesh.mUnknown84);
    for (auto& lod:mesh.mLODs) {
        result+=bpdata::U32(lod.mOrdinal)+char(lod.mLODReduceImmune);
        for (auto& set:lod.mMaterialSets) {
            result+=bpdata::U32(set.mOrdinal);
            for (auto& material:set.mMaterials) result+=bpdata::U32(material.mSetOrdinal);
        }
    }
    return result+trace;
}
void Archive(int n) {
    catalogtest::Driver<RMeshBlueprint> driver;
    catalogtest::Run(driver,n,false,"meshbp64.tmp");
}
void Finish() {
    Check(!RBlueprint::InstanceCount());
    DISK_SetFileSystem({});
}
}
int main(int argc,char** argv) { return meshbp::Run(argc,argv); }
