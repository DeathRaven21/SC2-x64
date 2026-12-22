#pragma once
#include "display_fixture.h"
#include <array>
#include <string>

namespace device_test {
static U phase, status;
static bool mutate, failFactory;
static float texWidth, texHeight;
static constexpr const char* args[]{"engine","/SoFtWaReInStAnCiNg"};
static constexpr const char* declarations[]{
    "graphics_Fidelity","graphics_FidelitySupported","shadow_Fidelity","shadow_FidelitySupported",
    "water_Fidelity","water_FidelitySupported","d3d_UseRefRast","d3d_ForceSoftwareVP",
    "d3d_NoPureDevice","d3d_ForceDirect3DDebugEnabled","d3d_WindowsCursor",
    "d3d_AntiAliasingSamples","d3d_SetAnisotropicFiltering"
};

template<class Execute,class Read> static void CheckVariables(Execute execute,Read get) {
    U defaults[11];
    for (U i=0;i<11;++i) defaults[i]=get(i);
    auto report=[&] {
        for (U j=0;j<11;++j) std::printf(" %08x",get(j));
        std::puts("");
    };
    report();
    for (U i=0;i<11;++i) {
        std::string key=std::string(declarations[i])+" ";
        const char* levels[]{"1","0","-4","17"};
        const char* flags[]{"on","tog","true","off"};
        for (U j=0;j<4;++j) {
            execute((key+(i<6?levels[j]:flags[j])).c_str());
            report();
        }
        execute((key+std::to_string(defaults[i])).c_str());
        Check(get(i)==defaults[i]);
    }
}

template<class C> static void TraceReset(const C& c, bool same) {
    Trace('r',same,c.api,c.adapter,c.option08,c.vsync,c.supportsInstancing,c.supportsFloat16,
          c.vertexProfile,c.pixelProfile,c.maxPrimitiveCount,c.maxVertexIndex,c.heads.size());
    for (auto& h : c.heads) {
        Trace('h',Pointer(h.deviceWindow),h.deviceId,h.mode.width,h.sampleType,h.sampleQuality);
        Check(!std::strcmp(h.adapterName.c_str(),"test adapter with a long name"));
        Check(h.samples.size()==1 && !std::strcmp(h.samples.begin()->description.c_str(),"sample"));
        Check(h.modes.size()==2 && h.textureFormats.size()==2 && h.targetFormats.size()==1);
    }
}
static DeviceContext MakeContext(floats::Random& rnd, U count) {
    DeviceContext c(DeviceContext::D3D9);
    c.option08 = rnd.Next()&1;
    c.adapter = rnd.Next();
    c.vsync = rnd.Next()&1;
    c.supportsInstancing = rnd.Next()&1;
    c.supportsFloat16 = rnd.Next()&1;
    c.vertexProfile = rnd.Next();
    c.pixelProfile = rnd.Next();
    c.maxPrimitiveCount = rnd.Next();
    c.maxVertexIndex = rnd.Next();
    for (U i=0; i<count; ++i) {
        Head h;
        h.deviceWindow = reinterpret_cast<void*>(uintptr_t(rnd.Next()));
        h.deviceId = rnd.Next();
        h.mode.width = rnd.Next();
        h.sampleType = rnd.Next();
        h.sampleQuality = rnd.Next();
        h.adapterName = "test adapter with a long name";
        h.samples = {{2,0,"sample"}};
        h.modes = {{1366,768,60},{1920,1080,60}};
        h.textureFormats = {1,2};
        h.targetFormats = {3};
        if (phase%7) h.depthFormats = {1,2,rnd.Next()%9,0};
        if ((phase & 7) == 0) h.depthFormats = {6};
        c.AddHead(h);
    }
    return c;
}
static void ListenerEvent(U id, U type, bool flag, bool ready, bool paint) {
    Trace('e',id,type,flag,ready,paint);
}
static void ShaderPath(const char* path) {
    Check(!std::strcmp(path,"/effects/global_constants.hlsl"));
    Trace('s');
}
} // namespace device_test
