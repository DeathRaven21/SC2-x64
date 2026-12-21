#pragma once
#include "freshscript.h"
#include "scm_fixture.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/UnitMesh.h"

namespace freshscript {
struct Model {
    std::shared_ptr<RScmResource> mesh;
    explicit Model(const std::string& path) {
        auto& bytes=scmtest::file;
        mesh=RScmResource::Create(path.c_str(),gpg::CopyMemBuffer(bytes.data(),U(bytes.size())));
        Verify(bool(mesh));
    }
    Model(Unit* unit,const std::string& path) : Model(path) {
        Install(unit);
        SetUnitMesh(*unit,RResId("missing"),nullptr,true,1);
    }
    void Install(Entity* e) { e->mVariable.mScmResource=mesh; }
};
} // namespace freshscript
