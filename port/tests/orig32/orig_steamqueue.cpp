#include "game_finder.h"
#include "../steamqueue_fixture.h"

namespace steamqueue {
using gamefinder32::Word;
using gamefinder32::Func;
inline U platform=0,queue=0;
inline Trial* trial=nullptr;
inline void Launch(Id lobby) { Call(0xb000f0,{},{platform,U(lobby),U(lobby>>32)}); }
inline void Notify(char type,Id lobby,Id data) {
    trial->Notify(type,lobby,data,Word(queue+0x1c));
    if (trial->echo) {
        trial->echo=false;
        Launch(lobby+1);
    }
}
inline void __thiscall Started(U accepter) {
    Check(accepter==platform+0x31c && gamefinder32::B(accepter+0x3a)==1);
    Notify('L',gamefinder32::WideAt(accepter+0x2a),0);
}
inline void __stdcall Accepted(Id sender,Id lobby) { Notify('A',lobby,sender); }
inline void __stdcall Entered(U failure,Id lobby) { Notify('E',lobby,failure); }
inline void __stdcall Created(U host,U result,Id lobby) {
    Check(host==platform);
    Notify('C',lobby,result);
}
struct Original {
    alignas(8) U raw[0x370/4]{},slots[7]{};
    explicit Original(Trial& t) {
        trial=&t;
        Word(0x18f207c)=platform=P(raw);
        queue=platform+0x22c;
        Word(queue)=P(&queue);
        Word(platform+0x31c)=P(slots);
        slots[6]=Func(Started);
    }
    ~Original() {
        Check(!Word(queue+0x1c));
        U map=Word(queue+0x10);
        for (U i=0;i<Word(queue+0x14);++i) std::free(reinterpret_cast<void*>(Word(map+4*i)));
        std::free(reinterpret_cast<void*>(map));
        if (U event=Word(queue+0x2c)) asyncnetwork32::CloseEvent(event);
        Word(0x18f207c)=0;
    }
    void Launch(Id lobby) {
        if (lobby&1) { steamqueue::Launch(lobby);return; }
        U record=Call(0xefe00e,{},{12});
        Check(record);
        Word(record)=0x13a4dc0;
        Word(record+4)=U(lobby);
        Word(record+8)=U(lobby>>32);
        Call(0xb064d0,{record,platform});
    }
    void Accept(Id lobby,Id sender) {
        Id event[2]={lobby,sender};
        Call(0xb00140,{0,platform},{P(event)});
    }
    void Enter(Id lobby,U response,bool ioFailure) {
        U event[5]={U(lobby),U(lobby>>32),0,0,response};
        Call(0xb001a0,{0,platform},{P(event),U(ioFailure)});
    }
    void Create(Id lobby,U result,bool ioFailure) {
        U event[4]={result,0,U(lobby),U(lobby>>32)};
        Call(0xb027a0,{0,platform},{P(event),U(ioFailure)});
    }
    void CheckQueue(U count) {
        Check(Word(queue+0x1c)==count);
        if (count) {
            U begin=Call(0xafe630,{queue});
            Check(Word(begin) && begin==Call(0xafe6b0,{queue}));
        }
    }
    void Dispatch() {
        if (Word(queue+0x1c)&1) Call(0xafe380,{0,0,0,0,queue});
        else Call(0xb064b0,{platform});
    }
};
void Prepare() {
    asyncnetwork32::Prepare();
    // Stack ownership exercises the non-deleting base destructor after
    // installing the same base table as the concrete callback bodies.
    U base=0;
    Call(0xafe560,{P(&base)});
    Check(base==0x13a2868 && Word(base)==0xafe570);
    Check(Call(Word(base),{0,P(&base)},{0})==P(&base) && base==0x13a2868);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gamefinder32::Log));
    HookJump(0xb02290,reinterpret_cast<void*>(Accepted));
    HookJump(0xaffe60,reinterpret_cast<void*>(Entered));
    HookJump(0xb023c0,reinterpret_cast<void*>(Created));
}
} // namespace steamqueue
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    steamqueue::Prepare();
    return steamqueue::Run<steamqueue::Original>(argc,argv);
}
