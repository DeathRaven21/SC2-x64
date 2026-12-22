#include "user_pick.h"
#include "console.h"
#include "classic_locale.h"
#include "sim_unit_map.h"
#include "../navpick_fixture.h"

namespace navpick {
static void __cdecl OnDebug(const console32::Args* args) {
    Verify(args->end-args->begin==2);
    Toggle(args->begin[1].c_str());
}
struct Test : Original {
    U sim[0xb60/4]{},nav[0x64/4]{},manager=P(nav);
    U agents[4][2]{},units[4][0x770/4]{};
    unitmap32::DB<4> entities;
    U cameras=0,slot=P(&cam);
    static const char* __thiscall Name(U) { return "WorldCamera"; }
    static void* __thiscall Ray(U,void* out,const camera32::Point2* point) {
        auto ray=active->camera.ScreenRay(*point);
        std::memcpy(out,&ray,24);
        return out;
    }
    Test(const Input& p,const Case& c) : Original(c) {
        if (!p.i) {
            for (auto* name:{"gpnav_Overlay","ui_SelectTolerance"}) {
                auto* cmd=console32::FindCommand(name);
                Verify(cmd!=nullptr);
                std::printf(" %s %s",cmd->name,cmd->help);
            }
            Verify(Word(0x151de20)==Bits(4.f));
        }
        console32::ExecuteCommand(p.i&8?"ui_SelectTolerance 11":"ui_SelectTolerance 4");
        Verify(Word(0x151de20)==Bits(p.i&8?11.f:4.f));
        camV[1]=P(reinterpret_cast<void*>(Name));
        camV[6]=P(reinterpret_cast<void*>(Ray));
        cameras=Call(0x9c12a0);
        Word(cameras+4)=P(&slot);
        Word(cameras+8)=Word(cameras+12)=P(&slot+1);
        sim[0x930/4]=P(&manager);
        sim[0x9cc/4]=P(&entities);
        Word(0x18ca52c)=P(sim);
        U selection=P(session)+0x4cc;
        Call(0x9c5d40,{0,0,0,0,selection});
        for (U k=0;k<4;++k) {
            auto& node=entities.nodes[k<2?k:5-k];
            node.key=ids[k];
            node.value=p.Exists(k)?P(units[k])+8:0;
            units[k][0x768/4]=p.Agent(k)?P(agents[k]):0;
            agents[k][0]=1+k;
            agents[k][1]=Input::Marker(k);
            if (p.Select(k)) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{selection,P(objects[k].e)});
            }
        }
        if (p.Resurrectable()) objects[1].e[0x24c/4]=1u<<19;
    }
    ~Test() {
        U out[2]{},sentinel=session[0x4d0/4];
        Call(0x9c7590,{0,0,0,0,P(session)+0x4cc,P(out)},{Word(sentinel),sentinel});
        Call(0xbbc8a0,{},{sentinel});
        Word(cameras+4)=Word(cameras+8)=Word(cameras+12)=0;
        Word(0x18ca63c)=Word(0x18ca52c)=0;
    }
    void Invoke(Vector3 pos,float dx,bool valid,bool attached) {
        auto q=camera.Project(pos);
        session[0x528/4]=Bits(q.x+dx);
        session[0x52c/4]=Bits(q.y);
        session[0x50c/4]=valid;
        Word(0x18ca63c)=attached?P(session):0;
        console32::ExecuteCommand("gpnav_Overlay");
        U id=~0u;
        for (U k=0;k<4;++k) if (sim[0xb58/4]==P(units[k])+8) id=ids[k];
        U selected=nav[0x60/4];
        std::printf(":%u/%x",selected?Word(selected):0,id);
        for (auto& a:agents) std::printf(" %x",a[1]);
    }
};
} // namespace navpick

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    bvser32::Redirect();
    Call(0x10671e0);
    Call(0x10647a0);
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    ClassicLocale32 locale;
    console32::SetupCommands();
    console32::Command dbg;
    console32::MakeCommand(dbg,"dbg","",P(reinterpret_cast<void*>(navpick::OnDebug)));
    Call(0x108a590);
    Call(0x10923a0);
    unsigned dummy[16]{},line[6]{},box[15]{};
    navpick::Verify(Call(0xdabc40,{0,P(dummy)},{P(line),P(box)})==P(dummy));
    navpick::Verify(dummy[0]==0x130b574 && dummy[3]==P(line) && dummy[4]==P(box));
    Call(0xa32c10,{0,P(dummy)});
    navpick::Verify(dummy[0]==0x130b2cc);
    int rc=navpick::Run<navpick::Test>(argc>1?std::atoi(argv[1]):512);
    Call(0x10c0400);
    Call(0x10bc130);
    navpick::Verify(!console32::FindCommand("gpnav_Overlay") && !console32::FindCommand("ui_SelectTolerance"));
    console32::Destroy(dbg);
    console32::FinishCommands();
    FreeLibrary(dll);
    return rc;
}
