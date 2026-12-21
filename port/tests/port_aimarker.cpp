#include "blueprint_types.h"
#include "aimarker_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/Sim.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Archive.h"
#include <windows.h>

namespace aimarker {
using namespace Moho;
struct Native {
    ScriptState vm;
    Sim sim;
    AiMarkerUtility markers{&sim};
    Native() {
        sim.mLua=vm.Get();
        Check(markers.mMarkers.size()==11);
    }
    static void Dump(const AiMarkerUtility::List& list) {
        std::printf("[%u] ",unsigned(list.size()));
        U i=0;
        for (auto& m:list) {
            Check(&list[i++]==&m);
            Print(m.mPosition.x,m.mPosition.y,m.mPosition.z);
            std::printf("'%s' ",m.mName.c_str());
        }
    }
    void Add(U k,bool named,float x,float y,float z,const char* name) {
        if (named) markers.Add(Labels[k],{x,y,z},name);
        else markers.Add(EMarkerType(k),{x,y,z},name);
    }
    void Nearest(U k,bool named,float x,float y,float z) {
        auto v=named ? markers.Nearest(Labels[k],{x,y,z}):markers.Nearest(EMarkerType(k),{x,y,z});
        Print(v.x,v.y,v.z);
    }
    void Within(U k,float x,float y,float z,float r) {
        Dump(markers.Within(EMarkerType(k),{x,y,z},r));
    }
    void Copies(U k) {
        auto out=markers.Markers(EMarkerType(k));
        auto empty=markers.Markers(EMarkerType(14));
        if (!out.empty()) out.front().mPosition.y=-1;
        markers.Append(EMarkerType(k),out);
        markers.Append(EMarkerType(14),out);
        Dump(out);Dump(empty);
    }
};

void Register() {
    MARKER_RegisterReflection();
    MARKER_RegisterReflection();
    gpg::SER_RunHelpers();
    {
        AiMarker m;
        Check(m.mName.empty());
        m.mName="long marker cleanup test";
    }
    auto* t=static_cast<gpg::REnumType*>(bptest::Describe<EMarkerType>());
    std::puts(t->mPrefix);
    for (auto& e:t->mEnums) std::printf("%u %s\n",unsigned(e.mValue),e.mName);
    EMarkerType value{};
    auto r=gpg::REF_MakeDynamic(&value);
    Check(r.mObj==&value && r.mType==t);
    r=gpg::REF_MakeDynamic<EMarkerType>(nullptr);
    Check(!r.mObj && r.mType==t);
}
} // namespace aimarker
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    aimarker::Register();
    return aimarker::Cases<aimarker::Native>(argc,argv);
}
