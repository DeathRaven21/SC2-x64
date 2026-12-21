#pragma once
#include "aniresource_native.h"
#include "animarchive_fixture.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmFactory.h"

namespace animarchive {
using namespace gpg;
inline MemBuffer<char> ReadMesh(const char* name) {
    input=&scmtest::file;
    return Copy(name);
}
inline MemBuffer<char> ReadClip(const char* name) {
    input=&scatest::file;
    return Copy(name);
}
inline auto File(FILE* f) { return std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f); }

struct NativeRegistry {
    Files files;
    ResourceManager manager{nullptr,Hooks()};
    CScmResourceFactory models{&manager,ReadMesh};
    CScaResourceFactory clips{&manager,ReadClip};
    NativeRegistry() {
        ANIMCONTROL_RegisterReflection();
        SER_RunHelpers();
        manager.Initialize();
    }
    ~NativeRegistry() { manager.Shutdown(); }
    std::shared_ptr<RScmResource> LoadMesh() {
        auto result=GetScmResource(manager,Name(".scm").c_str());
        Check(result && result->mName==Resolve(Name(".scm").c_str()));
        return result;
    }
    std::shared_ptr<RScaResource> LoadClip() {
        auto result=GetScaResource(manager,Name(".sca").c_str());
        Check(result && result->mName==Resolve(Name(".sca").c_str()));
        return result;
    }
};
} // namespace animarchive
