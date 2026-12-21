#include "shader_library.h"
#include "../markerunit_fixture.h"

namespace markerunit {
using sh32::U;
using sh32::Text;
// Capture the material arguments where the original requests the renderer.
// The command feedback caller passes an empty second texture.
static U* __cdecl Surface(U* result,Text* file,Text* prefix,sh32::Vector<sh32::Define>* defs,
                          Text* state,Text* diffuse,Text* sampler,Text* normal,Text* normalSampler,
                          Text* p0,Text* p1,Text* p2,Text* p3,Text* p4,Text* p5,
                          Text* p6,Text* p7,Text* p8,Text* p9,U watcher,U index) {
    if (defs->begin!=defs->end || watcher || index) std::abort();
    for (auto* p:{p0,p1,p2,p3,p4,p5,p6,p7,p8,p9}) if (p->size) std::abort();
    std::printf("%s|%s|%s|%s|%s|%s|%s\n",file->c_str(),prefix->c_str(),state->c_str(),
                diffuse->c_str(),sampler->c_str(),normal->c_str(),normalSampler->c_str());
    *result=0x9db490;
    return result;
}
static void Record(const std::string& diffuse,const std::string& normal) {
    sh32::Temp a(diffuse),b(normal);
    U out[2]{};
    auto result=Call(0x9db490,{},{P(out),a.Get(),b.Get()});
    if (result!=P(out) || out[0]!=0x9db490) std::abort();
}
} // namespace markerunit

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x9da820,(void*)markerunit::Surface);
    return markerunit::Run(argc>1?std::atoi(argv[1]):512,markerunit::Record);
}
