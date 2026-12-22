#include "world_idle.h"
#include "camera.h"
#include "spatialtree.h"
#include "../stretchcursorpaint_fixture.h"

namespace stretchcursor {
using bvser32::Word;
constexpr U self=0x18f4898;
static U Mask(U selection) {
    U head=Word(selection+4),result=0;
    for (U it=Word(head);it!=head;Call(0x74dd60,{0,0,P(&it)}))
        result|=1u<<((Word(Word(it+16)+0x1a0)&15)-12);
    return result;
}
static PaintTrial trial{};
static U camera[2]{};
static U __cdecl CameraManager() { return 1; }
static U __stdcall Find(U manager,const char* name) {
    Check(manager==1 && !std::strcmp(name,"WorldCamera"));
    return P(camera);
}
static U __thiscall Projection(U* cam) { Check(cam==camera);return cam[1]; }
static float __thiscall Distance(U* cam) { Check(cam==camera);return trial.Distance(); }
static short __stdcall Right(U key) { Check(key==2);return trial.Right()?short(-32768):0; }
static U __cdecl Shift(U key) { Check(key==306);return 1; }
static void __thiscall Cancel(U) { std::printf(" cancel"); }
static void __stdcall Selected(U owner,U set,U end) {
    Check(owner==Word(0x18ca63c) && end==1);
    std::printf(" sel%u",Mask(set));
}
static U __stdcall Allowed(U target,U range) {
    Check(!range);
    return trial.Attack(Word(target+0x1a8));
}
static void __cdecl Issue(U players,const U* order,U clear,U immediate) {
    Check(!immediate && !order[6] && !order[7] && !order[8]);
    Order(Word(players+8),order[3],order[4],order[5],order[14],order+15,clear!=0);
}
static void __thiscall Cue(U owner,U text) {
    Check(owner==0x18f0c20 && Word(text+24)>=16);
    Sound(reinterpret_cast<const char*>(Word(text+4)));
}

struct OriginalPaint : worldselect::Input {
    U armies[2][0x220/4]{},list[2]{P(armies[0]),P(armies[1])},enemies=0;
    U vt[21]{},sound[8]{},cursor[9]{},entries[3][2]{};
    U dragSlots[5]{},drag[2]{P(dragSlots)};
    camera32::Camera draw;
    OriginalPaint(worldselect::Data& data,U rules) : Input(data,rules) {
        vt[2]=P(reinterpret_cast<void*>(Projection));
        vt[20]=P(reinterpret_cast<void*>(Distance));
        camera[0]=P(vt);camera[1]=P(&draw);
        CameraSetup(draw);
        sound[7]=P(reinterpret_cast<void*>(Cue));Word(0x18f0c20)=P(sound);
        Word(view.Address()+0x408)=P(list);Word(view.Address()+0x40c)=P(list+2);
        armies[1][0]=1;
        armies[1][0x120/4]=P(&enemies);
        armies[1][0x124/4]=P(&enemies)+4;
        U db=view.Address()+0x68;
        Call(0x532a30,{},{db});
        Call(0x532bf0,{0,256,0,0,db},{256});
        for (U pos=Word(db+4);pos!=Word(db+8);pos+=4)
            if (Word(pos)) tree::Original::InitMasks(tree::Ptr(Word(pos)));
        HookJump(0x9c12a0,reinterpret_cast<void*>(CameraManager));
        HookJump(0x9c11a0,reinterpret_cast<void*>(Find));
        HookJump(0x9a5820,reinterpret_cast<void*>(Shift));
        dragSlots[4]=P(reinterpret_cast<void*>(Cancel));
        SetImport(0x10c589c,reinterpret_cast<void*>(Right));
        HookJump(0xa8c3f0,reinterpret_cast<void*>(stretchcursor::Selected));
        HookJump(0xab74b0,reinterpret_cast<void*>(Allowed));
        HookJump(0xaa1290,reinterpret_cast<void*>(Issue));
    }
    ~OriginalPaint() { Call(0x532ae0,{},{view.Address()+0x68}); }
    void Begin(PaintTrial t) {
        trial=t;
        Byte(0x18ca540)=t.Pad();
        std::memset(reinterpret_cast<void*>(self),0,0x108);
        Check(Call(0xc04400)==self);
        Word(self+0x100)=t.Mode();
        Word(0x151df2c)=Bits(5);Word(0x151df30)=Bits(29);
        Word(0x151df34)=Bits(20);Word(0x151df38)=Bits(400);
        Word(view.Address()+0x4c0)=t.Focus();
        Word(view.Address()+0x4f8)=Bits(-1);
        cursor[1]=Bits(t.Center());cursor[2]=Bits(1);cursor[3]=Bits(24);
        cursor[7]=Bits(t.Mouse());cursor[8]=Bits(64);
        if (t.Frame()) {
            std::memcpy(view.data+0x50c/4,cursor,sizeof cursor);
            Byte(self+4)=1;
            Word(self+0x100)=0;
            Word(self+0x104)=t.Mode();
            Byte(view.Address()+0x4f4)=0;
            drag[1]=P(controller)+0x8ac;
            Word(drag[1])=P(drag)+4;
            Word(drag[1]+4)=0;
        }
        enemies=t.Enemy();
        formation[14]=t.i&7;
        for (U i=0;i<5;++i) formation[17+i]=Bits(.25f*float(i+1));
        U out[3]{};
        for (U j=0;j<3;++j) {
            U u=units[j].Address();
            Word(u+0x1a8)=t.Id(j);
            Word(u+0x180)=t.Army(j)<2?list[t.Army(j)]:0;
            Word(u+0x1ac)=Call(0x5b6f60,{0,view.data[0x30/4]},{t.Category(j)});
            Word(u+0x288)=t.Movement(j);
            Word(u+0x24c)=t.Upgrading(j)?32:0;
            Word(u+0x2c)=t.Visual(j)?u:0;
            Word(u+0xb0)=t.Attached(j)?12:0xf0000000u;
            Byte(u+0x15d)=t.Dead(j);
            Word(u+0x698)=t.Blocked(j)?32:0;
            if (t.Selected()&(1u<<j)) Call(0x9c5d70,{0,0,0,0,P(out)},{Selection(),u});
            if (j==0 && t.Prepaint()) Call(0x9c5d70,{0,0,0,0,P(out)},{self+0xf4,u});
            float x=t.X(j);
            tree::Box bounds{{x-1,0,23},{x+1,2,25}};
            Call(0x532830,{t.Layer(j),u,0,0,P(entries[j])},{view.Address()+0x68,P(&bounds)});
        }
        U hits[104]{},sphere[]{cursor[1],cursor[2],cursor[3],Bits(13)};
        Call(0xa35d20,{P(hits)});
        Call(0xc073f0,{P(sphere),view.Address()+0x68,0,0,0,P(hits)});
        std::printf(" q%u",(hits[1]-hits[0])/4);
        Call(0xa35d40,{0,0,0,0,P(hits)});
    }
    void Step() {
        if (trial.Frame()) {
            Call(0xc051d0,{0,self},{Bits(.25f)});
            Check(!drag[1] && !Word(P(controller)+0x8ac));
        } else Call(0xc05830,{},{P(cursor)});
        EndPaint(Word(self+0x100),Word(view.Address()+0x4f8),
                 stretchcursor::Mask(self+0xf4),stretchcursor::Mask(view.Address()+0x4e4));
    }
    void End() {
        Call(0xc04570);
        for (U off:{0x4cc,0x4e4}) {
            Call(0x9c2560,{view.Address()+off});
            Call(0x9c5d40,{0,0,0,0,view.Address()+off});
        }
        for (auto& e:entries) Call(0x5328a0,{P(e)});
    }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    return RunIdle(argc,argv,stretchcursor::records,[](auto rules,unsigned n) {
        // Camera math only, as in orig_camera. No device or window.
        auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
        auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
        stretchcursor::Check(multiply && inverse);
        SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
        SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
        camera32::Camera::defaultLOD=1;
        camera32::Camera::fpsFov=75;
        stretchcursor::TestPaint<stretchcursor::OriginalPaint>(rules,n);
        FreeLibrary(dll);
    });
}
