#include "frontend_scene.h"
#include "../strategicmarker_fixture.h"

namespace strategicmarker {
using frontend32::Byte;
using frontend32::Word;
static std::string labelText;
static void __stdcall Label(U,const stats32::Text* text,U localized,U truncate) {
    Check(!localized && !truncate);
    labelText.assign(text->c_str(),text->size);
}
static void __thiscall Event(U item,U* event) {
    Check(!Byte(item+0x84) && event[0]==23);
    ++events;
}
static void __cdecl RefreshTexture() {}
static U __thiscall Camera(U* object) { return object[1]; }
static U __thiscall Pointer(U* object,U* out) {
    ++polls;
    out[0]=object[1];out[1]=object[2];
    return P(out);
}
static U __thiscall Building(U item) { return Byte(item+0x15c); }
static U __thiscall Dead(U state) { return Byte(state-0x1c0+0x15d); }
template<class T> U Address(T fn) { return P(reinterpret_cast<void*>(fn)); }
struct Original {
    Trial t;
    U group[16]{},session[0x4d8/4]{},raw[units][0x1c4/4]{};
    U unitOps[18]{},stateOps[12]{},camera[0x564/4]{};
    U cameraOps[3]{0,0,Address(Camera)},proxy[2]{P(cameraOps),P(camera)};
    U inputOps[17]{},input[3]{P(inputOps)};
    frontend32::Control box,label;
    U child=label.Address();
    U Selection() { return P(session)+0x4cc; }
    explicit Original(Trial t):t(t) {
        labelText.clear();
        Word(0x18ca63c)=P(session);
        Word(0x18ca5d0)=P(input);
        Byte(0x18ca540)=t.Pad();
        Byte(0x18cad3f)=t.Freeze();
        Byte(0x151de63)=t.Scale();
        Word(0x151dec4)=t.Min();
        Word(0x151ded0)=t.Small();
        Word(0x151ded4)=t.Large();
        inputOps[16]=Address(Pointer);
        input[1]=Bits(t.PointerX());input[2]=Bits(t.PointerY());
        for (U i=0;i<4;++i) camera[0x9c/4+5*i]=Bits(1);
        camera[0x554/4]=Bits(101);camera[0x558/4]=Bits(73);
        camera[0x55c/4]=Bits(853);camera[0x560/4]=Bits(719);
        unitOps[17]=Address(Building);
        stateOps[11]=Address(Dead);
        Call(0x9c5d40,{0,0,0,0,P(group)});
        Call(0x9c5d40,{0,0,0,0,Selection()});
        for (U i=0;i<t.Count();++i) {
            U p=P(raw[i]),out[3]{};
            Word(p)=P(unitOps);
            Word(p+0x1c0)=P(stateOps);
            Word(p+0x80)=Bits(t.X(i));Word(p+0x84)=Bits(t.Y(i));
            Byte(p+0x15c)=t.Building(i);
            Byte(p+0x15d)=t.Dead(i);
            Call(0x9c5d70,{0,0,0,0,P(out)},{P(group),p});
            if (t.Selected(i)) Call(0x9c5d70,{0,0,0,0,P(out)},{Selection(),p});
            if (t.Expire(i)) {
                auto& head=raw[i][2];
                while (head) {
                    U link=head;
                    head=Word(link+4);
                    Word(link)=Word(link+4)=0;
                }
            }
        }
        group[3]=!t.Hide();
        group[4]=box.Address();group[5]=label.Address();
        group[10]=U(-23);group[11]=91;group[12]=t.Hide();
        group[14]=t.Height();group[15]=t.Width();
        Rect a=t.Box(),b=t.Label();
        std::memcpy(box.data+2,&a,sizeof a);
        std::memcpy(label.data+2,&b,sizeof b);
        box.data[10]=P(&child);box.data[11]=P(&child)+4;
        label.data[16]=box.Address();
        box.Flag(0x78)=label.Flag(0x78)=!t.Hide();
        box.Flag(0x84)=t.Checked();
        box.data[0x9c/4]=t.State();
        box.data[0x80/4]=Bits(.25f);
    }
    ~Original() {
        Call(0x9c2560,{P(group)});
        Call(0x9c2560,{Selection()});
        for (auto& item:raw) Check(!item[2]);
        Word(0x18ca63c)=Word(0x18ca5d0)=0;
    }
    void Refresh() { Call(0xc15de0,{},{P(group)}); }
    void Update() { Call(0xc15990,{},{P(group),P(proxy)}); }
    void Revive() {
        for (U i=0;i<t.Count();++i) Byte(P(raw[i])+0x15c)=Byte(P(raw[i])+0x15d)=0;
        Word(0x151dec4)=1;
    }
    void Dump() {
        Rect a,b;
        std::memcpy(&a,box.data+2,sizeof a);
        std::memcpy(&b,label.data+2,sizeof b);
        State(int(group[10]),int(group[11]),group[3],group[12],int(group[13]),a,b,
              box.Flag(0x78),label.Flag(0x78),box.Flag(0x84),box.data[0x80/4],labelText);
    }
};
} // namespace strategicmarker
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    bvser32::Word(0x193d3cc)=1;
    HookJump(0xefff41,reinterpret_cast<void*>(strategicmarker::Draw));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(strategicmarker::Label));
    HookJump(0xb10f60,reinterpret_cast<void*>(strategicmarker::RefreshTexture));
    HookJump(0xb11c10,reinterpret_cast<void*>(strategicmarker::Event));
    return strategicmarker::Run<strategicmarker::Original>(argc,argv);
}
