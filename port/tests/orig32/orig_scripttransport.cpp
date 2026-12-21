#include "fresh_script.h"
#include "../scripttransport_fixture.h"

namespace scripttransport {
struct Recorder {
    U vt=P(methods),methods[16]{};
    U calls=0,bits=0,head[2]{P(head),P(head)};
    static U __thiscall DetachAll(Recorder* r,U dst,bool dying) {
        r->bits|=U(dying)<<r->calls++;
        Verify(r->head[0]==P(r->head) && r->head[1]==P(r->head));
        r->head[0]=r->head[1]=dst;
        Word(dst)=Word(dst+4)=P(r->head);
        Word(dst+8)=Word(dst+12)=Word(dst+20)=dst+24;
        Word(dst+16)=dst+40;
        return dst;
    }
    Recorder() { methods[15]=P(reinterpret_cast<void*>(DetachAll)); }
};

static void Play(U sim,const Trial& d) {
    Verify(Word(Word(0x1577d24))==0x6a8930);
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.create);
    U unit=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0})-8;
    U saved=Word(unit+0x864);
    Verify(bool(saved)==d.carrier);
    Run(d.probe);
    Recorder r;
    Word(unit+0x864)=P(&r);
    Run(d.probe);
    Word(unit+0x864)=saved;
    Verify(r.head[0]==P(r.head) && r.head[1]==P(r.head));
    Show(r.calls);
    Show(r.bits);
}
} // namespace scripttransport

int main(int argc,char** argv) {
    return freshscript::Cases<scripttransport::Trial>(argc,argv,
        {0x10701b0,0x81e2b0,0x81ec70,0x81f320,0x81f5f0,0x81f750,0x81f8a0,0x81f990,
         0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},scripttransport::Play);
}