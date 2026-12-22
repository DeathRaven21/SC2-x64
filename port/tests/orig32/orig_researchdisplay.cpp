#include "frontend_scene.h"
#include "../researchdisplay_fixture.h"

namespace researchdisplay {
using bvser32::Word;
using frontend32::Byte;
using frontend32::Check;
static std::string labelText;
static void __stdcall Set(U target,const stats32::Text* value,U wrap,U lines) {
    Check(target && !wrap && !lines);
    labelText.assign(value->c_str(),value->size);
}
static void __fastcall Refresh(U item,U,U init) {
    Check(!init);
    Draw(item?int(Word(item+0x34)):-1);
}
struct Original {
    U session[0x500/4]{},army[0x300/4]{},focus=0,controls[6]{};
    frontend32::Scene tree;
    frontend32::Control label,items[6];
    explicit Original(int i) {
        Word(0x18ca63c)=P(session);
        session[0x4c0/4]=(i%3==0)?~0u:0;
        session[0x408/4]=P(&focus);
        focus=P(army);
        tree.Reset(true,true);
        label.Init("label_research_points");
        labelText="old";
        if (!(i&1)) tree.Add(label);
        Word(0x18f458c)=tree.Address();
        for (unsigned j=0;j<6;++j) {
            U p=controls[j]=items[j].Address();
            Word(p+0x50)=ids[j];
            Word(p+0x54)=buttons[j]?7:3;
            Word(p+0x34)=j;
        }
        Word(0x18f4714)=P(controls);
        Word(0x18f4718)=P(controls+i%7);
        Byte(0x18f4706)=0;
        Call(0xbf8050,{P(army)});
        Check(army[0x2b0/4]==0xc02b30);
    }
    void Label(float value) {
        std::memcpy(army+0xa0/4,&value,sizeof value);
        Call(0xbfe960);
        State(labelText,Byte(0x18f4706));
    }
    void Change(U id,float value) {
        std::memcpy(army+0xa0/4,&value,sizeof value);
        Call(army[0x2b0/4],{},{id});
        State(labelText,Byte(0x18f4706));
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xbfe220,reinterpret_cast<void*>(researchdisplay::Refresh));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(researchdisplay::Set));
    return researchdisplay::Run<researchdisplay::Original>(argc,argv);
}
