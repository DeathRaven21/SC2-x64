#include "camera_script.h"
#include "camera.h"
#include "height_map.h"
#include <windows.h>
#include <cstdio>
#include "../cameracreate_fixture.h"

namespace camcreate {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    U objects[7]{},links[7][2]{};
    script32::State state;
    U registry=Call(0x9c12a0);
    terrain32::Map heights{256,256};
    U map[0x1578/4]{P(&heights),0,0,0,256,256},session[0x600/4]{},army[0x200/4]{},owner=P(army);
    U vtable[10]{},settingsObject=P(vtable);
    static int __thiscall Preference(U*,U,int fallback) { return fallback; }
    Original() {
        vtable[4]=vtable[9]=P(reinterpret_cast<void*>(Preference));
        Word(0x18f1c90)=P(&settingsObject);
        Word(0x18ca63c)=P(session);
        session[0x28/4]=P(state.wrapper);
        session[0x408/4]=P(&owner);
        Call(Slot(0x18ecdac,0),{0,0x18ecdac},{P(state.wrapper)});
        Check(!state.Top());
        Check(Call(0x9c0fd0)==registry);
        CheckHelpers();
    }
    ~Original() {
        Call(0x9c0ff0);
        Word(0x18f1c90)=Word(0x18ca63c)=0;
    }
    void Script(const std::string& s) { Check(!state.Run(s.c_str())); }
    void Create(U j,const char* name,bool script,int tick) {
        session[0x474/4]=U(tick);
        session[0x47c/4]=floats::Bits(.125f);
        U statePtr=script?P(state.wrapper):0;
        U c=tick%2 ? Call(0x9c1370,{statePtr,P(map)},{P(name)})
                   : Call(0x9c1090,{0,0,0,0,0,registry},{P(name),P(map),statePtr});
        objects[j]=c;
        Check(c && Word(c)==0x1393e24 && Word(c+12)==0x1393f08 && Word(c+28)==0x1393f10);
        Check(Word(c+4)==c+4 && Word(c+8)==c+4 && Word(c+0x5e4)==P(map));
        Check(Word(Word(c+0xc40))==0x1393e14 && Word(Word(c+0xc44))==0x1394008);
        Check(!Word(c+0xc48) && !Word(c+0xc28) && Word(c+0xc30)==~0u);
        U head=Word(c+0xc24);
        Check(Word(head)==head && Word(head+4)==head);
        Check(Word(registry+8)==Word(registry+4)+4*(j+1) && Word(Word(registry+4)+4*j)==c);
        if (script) Check(Call(0x4ff940,{0,0,0,0,0,c+28+32})==c+12);
        for (U offset:{0xce8,0xe38,0xf88}) {
            U base=c+offset;
            Check(Word(base)==base+16 && Word(base+4)==base+16 &&
                  Word(base+8)==base+16+40*8 && Word(base+12)==base+16);
        }
        Word(c+4)=Word(c+8)=P(links[j]);
        links[j][0]=links[j][1]=c+4;
        std::printf("%s ",reinterpret_cast<const char*>(Call(0x9b9bb0,{0,c})));
        for (U off:{0x10,0xb54,0xb55,0xc01,0xc4c,0x10e4,0x10e5,0x10e6}) Print(Word(c+off)&255);
        for (U off:{0xb58,0xb60,0xb64,0xb68,0xb6c,0xb70,0xb74,0xb78,0xbb0,
                    0xbb4,0xbb8,0xbbc,0xb94,0xb98,0xb9c,0xc3c,0xcd4,0x10e8}) Print(Word(c+off));
        auto& view=*reinterpret_cast<camera32::Camera*>(c+0x5e8);
        Print(view.origin); Print(view.size);
        Print(float(CallF(0x9b97b0,{0,Word(c+0xc44)})));
        for (U address:{0x15269d0,0x15269d4,0x15269dc,0x15269e4,0x1526a14}) Print(Word(address));
        Print(U(state.Top()));
    }
    void Reset(U count) {
        Call(0x9c1550);
        for (U i=0;i<count;++i)
            for (U offset:{0xb58,0xb60,0xb68,0xb70}) Print(Word(objects[i]+offset));
    }
    void Destroy(U j,U route) {
        U c=objects[j],offset=route==1?12:route==2?28:0;
        if (route==3) Call(0x9c1390,{0,c});
        else Check(Call(Slot(c+offset,offset==28?2:0),{0,c+offset},{1})==c);
        Check(links[j][0]==P(links[j]));
    }
    void Finish(U count) {
        Call(0x9c0ff0);
        Check(!Word(registry+4) && !Word(registry+8) && !Word(registry+12));
        for (U j=0;j<count;++j) {
            bool retired=links[j][0]==P(links[j]);
            Print(U(retired));
            // 9c0ff0 increments the index after erasing a slot.
            if (!retired) Destroy(j,0);
            Check(links[j][1]==P(links[j]));
        }
        Call(0x9c1390,{0,0});
        Call(0x9c1560,{},{floats::Bits(.375f),floats::Bits(.125f)});
        Script("assert(not GetCamera('WorldCamera') and not GetCamera('MiniMap'))");
        Print(U(state.Top()));
    }
    void CheckHelpers() {
        for (U fn:{0x9bbfd0,0x9bc040}) {
            U link[2]{},sentinel[]{P(link),P(link)};
            link[0]=link[1]=P(sentinel);
            Call(fn,{P(link)});
            Check(link[0]==P(link) && link[1]==P(link));
            Check(sentinel[0]==P(sentinel) && sentinel[1]==P(sentinel));
        }
        U base[3]{};
        Call(0x9bbf60,{P(base)});
        Check(Call(0x9bbfa0,{0,P(base)},{0})==P(base));
        for (const char* value:{"", "a long camera name requiring a separate allocation"}) {
            U name[7]{0,0,0,0,0,0,15};
            Call(0x405770,{0,P(name)},{P(value),U(std::strlen(value))});
            Call(0x9bb970,{0,0,0,0,P(name)});
            Check(!name[5] && name[6]==15 && !(name[1]&255));
        }
    }

};
} // namespace camcreate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    for (unsigned f:{0x10671e0,0x10647a0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x1088210,0x10881f0}) Call(f);
    bvser32::Word(0x18ca540)=bvser32::Word(0x18ca54c)=0;
    script32::Runtime runtime;
    camerascript32::Setup();
    Call(0x5046e0);
    Call(0x1066630);
    camref::Check(Call(0x9c8f60)==0x1577eac);
    Call(0x10881c0);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    camcreate::Cases<camcreate::Original>(argc,argv);
    camerascript32::Finish();
    FreeLibrary(dll);
    return 0;
}