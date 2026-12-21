#include "army_console.h"
#include "classic_locale.h"
#include "debug_draw.h"
#include "log_fixture.h"
#include "../debugcmdqueue_fixture.h"

static bool ScriptLine(int,int category,const std::string& text,const std::vector<std::string>&,int) {
    std::printf("%d %s\n",category,text.c_str());
    return false;
}

namespace debugcmdqueue {
using bvser32::Word;
struct Original {
    U table[9]{},unit[0x860/4]{},agent[12]{},motion[8]{},queue[12]{};
    U bp[0xc0/4]{},navigator[2]{},navTable[16]{};
    U commands[7][0x144/4]{},entries[7][2]{};
    U sim[0xa08/4]{},s=P(sim),u=P(unit);
    armyconsole32::Slots slots{s};
    static U __thiscall BP(U* self) { return self[1]; }
    static U __thiscall Pos(U* self) { return P(self)+0xb0; }
    static U __thiscall State(U* self) { return self[1]; }
    explicit Original(const Case& c) {
        Word(0x18def0c+12)=0;
        slots[0]=c.ground;
        table[6]=P(reinterpret_cast<void*>(Pos));
        table[8]=P(reinterpret_cast<void*>(BP));
        unit[0]=P(table);
        unit[1]=P(bp);
        stats32::Init(*reinterpret_cast<stats32::Text*>(bp+2),c.name);
        Word(P(bp)+0xb0)=floats::Bits(c.sizeX);
        Word(P(bp)+0xb8)=floats::Bits(c.sizeZ);
        Word(u+0x1ac)=s;
        Word(u+0x75c)=P(queue);
        Word(u+0x758)=P(motion);
        Word(u+0x768)=c.agent ? P(agent):0;
        Word(P(agent)+0x28)=U(c.move);
        Word(u+0x858)=P(navigator);
        navigator[0]=P(navTable);
        navigator[1]=U(c.status);
        navTable[15]=P(reinterpret_cast<void*>(State));
        std::memcpy(motion+3,&c.normal,sizeof(Vec));
        std::memcpy(unit+0xa0/4,c.rotation,16);
        std::memcpy(unit+0xb0/4,&c.position,sizeof(Vec));
        queue[4]=P(entries);
        queue[5]=P(entries+c.count);
        for (U j=0;j<c.count;++j) {
            U p=P(commands[j]);
            entries[j][0]=p+4;
            Word(p+0x98)=c.type[j];
            Word(p+0x124)=2;
            std::memcpy(commands[j]+0x130/4,&c.targets[j],sizeof(Vec));
        }
    }
    ~Original() {
        Call(0x4034a0,{0,P(bp+2)});
        armyconsole32::FreeCanvas(s);
    }
    void Draw() {
        Call(0x7a06c0,{},{u});
        auto* q=reinterpret_cast<debugdraw::Queue*>(Word(s+0x9bc));
        Check(q!=nullptr);
        for (auto p=q->screen.begin;p!=q->screen.end;++p)
            Screen(p->origin,p->text.c_str(),p->height,p->color);
        for (auto p=q->lines.begin;p!=q->lines.end;++p) floats::Print(*p);
        std::puts("");
    }
};
} // namespace debugcmdqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    InitLog();
    L_attach(0);
    std::uint32_t unit[0x760/4]{};
    Call(0x7a06c0,{},{P(unit)});
    L_detach(0);
    return debugcmdqueue::Run<debugcmdqueue::Original>(argc,argv);
}
