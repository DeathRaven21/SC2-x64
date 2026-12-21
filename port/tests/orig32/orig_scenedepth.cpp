#include "shader_library.h"
#include "camera.h"
#include "../scenedepth_fixture.h"

namespace depthcheck {
static U service[16],device[44],worldMethods[59],*renderer=device,*world=worldMethods;
static U output[13],view[0xd00/4],camera[0x564/4],scene[0x100/4];
static U material[2],fogToken,colorToken,depthToken,otherToken;
static sh32::Node nil,state[2];
static const Case* current;
static U& At(U offset) { return view[(offset+current->head*8)/4]; }
static U __thiscall Device(U) { return P(&renderer); }
static U __thiscall Library(U) { return P(&sh32::library); }
static U __thiscall Layer(U) { return P(scene); }
static U __thiscall Head(U,U index) { Event(6,index);return P(output); }
static U __cdecl ObjectsList() { return P(scene); }
static void __thiscall Bind(U,U* context) {
    Check(context[4]==At(0xcb0) && !context[6] && context[8]==At(0xca0));
    Check(context[10]==~0u && context[11]==~0u);
    Event(1,current->head);
}
static void __thiscall Viewport(U,const U* pos,const U* size,float a,float b) {
    Check(!pos[0] && !pos[1] && !a && b==1);
    Event(2,size[0],size[1]);
}
static void __thiscall Clear(U,U a,U b,U c,U color,float z,U stencil) {
    Check(a==1 && b==1 && c==1 && !color && z==1 && !stencil);
    Event(3);
}
static void __stdcall Depth(const gpg::Vector4* v) { Constant(*v); }
static void __stdcall Terrain(U self,U cam,U index,U water,U linear,U fog,const U* tex) {
    Check(self==P(scene) && cam==P(camera) && !index);
    Event(5,water,fog?5:(linear&255)?4:3,*tex!=0);
}
static bool __stdcall Decals(U head,const U* z) {
    Check(*z==At(0xca0));
    Event(7,head);
    return current->decals;
}
static void __stdcall Objects(U cam,const U* fog,U water,U mode) {
    Check(cam==P(camera));
    U states=sh32::library.overrideStates;
    Check(!states || states==P(material) || states==P(material+1));
    Event(8,water,mode,*fog!=0,!states?0:states==P(material)?1:2);
}

template<class Fn> U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
void Install() {
    *reinterpret_cast<uint8_t*>(0x1937314)=1;
    *reinterpret_cast<U*>(0x18f9760)=P(service);
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    service[1]=Address(Device);
    service[13]=Address(Viewport);
    service[15]=Address(Library);
    device[7]=Address(Head);
    device[40]=Address(Bind);
    device[42]=Address(Clear);
    worldMethods[56]=worldMethods[57]=Address(Layer);
    HookJump(0x45f760,reinterpret_cast<void*>(Depth));
    HookJump(0xa13760,reinterpret_cast<void*>(Terrain));
    HookJump(0xa1a630,reinterpret_cast<void*>(Decals));
    HookJump(0x9e2b20,reinterpret_cast<void*>(ObjectsList));
    HookJump(0x9e2770,reinterpret_cast<void*>(Objects));
    nil.nil=1;
    for (U i=0;i<2;++i) {
        auto& entry=state[i];
        entry.left=entry.right=entry.parent=P(&nil);
        entry.color=1;
        entry.data=P(material+i);
        stats32::Init(entry.key,i?"DepthFogOfWarOutState":"DepthOutState");
    }
}

bool Run(const Case& in) {
    struct Data { struct { gpg::Matrix4 view; } matrices; gpg::Matrix4 inverseProjection; };
    Data data{};
    in.Set(data);
    std::memcpy(camera+0x5c/4,&data.matrices.view,64);
    std::memcpy(camera+0xdc/4,&data.inverseProjection,64);
    current=&in;
    view[0x188/4]=in.width;
    view[0x18c/4]=in.height;
    view[0x190/4]=in.head;
    At(0xca0)=P(&depthToken);
    At(0xcb0)=P(&colorToken);
    At(0xcd0)=in.fog?P(&fogToken):0;
    view[0xce0/4]=P(camera);
    output[8]=in.headDepth?P(&depthToken):P(&otherToken);
    *reinterpret_cast<uint8_t*>(0x15268b7)=in.terrain;
    *reinterpret_cast<uint8_t*>(0x18ca594)=!in.objects;
    nil.left=nil.right=nil.parent=in.states?P(state+in.visibility):P(&nil);
    sh32::library.renderStates={0,P(&nil),U(in.states)};
    bool result=Call(0xa008b0,{},{P(view),P(&world),U(in.water),U(in.visibility),U(in.postprocess)})&255;
    Check(!sh32::library.overrideStates);
    return result;
}
} // namespace depthcheck

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    depthcheck::Install();
    int rc=depthcheck::Loop(argc,argv,depthcheck::Run);
    for (auto& node:depthcheck::state) stats32::Take(node.key);
    return rc;
}