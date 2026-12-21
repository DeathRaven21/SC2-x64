#include "client32.h"
#include "../clientreplay_fixture.h"
namespace clients {
struct Stream {
    U slots[10]{P((void*)Drop),0,0,P((void*)Read),P((void*)Read),P((void*)Unget),P((void*)End)};
    struct Input {
        U vt,fields[6];
        Tape* tape;
    } input;
    explicit Stream(Tape& tape) : input{P(slots),{},&tape} {}
    static void __thiscall Drop(Input* input,U flags) {
        Check(flags==1 && !input->tape->destroyed);
        input->tape->destroyed=true;
    }
    static U __thiscall Read(Input* input,char* dest,U count) { return input->tape->Read(dest,count); }
    static void __thiscall Unget(Input* input,int value) { input->tape->Unget(value); }
    static int __thiscall End(Input* input) { return input->tape->End(); }
};
struct ReplayDriver : Stream,Host {
    static U WordAt(const U* p) { return Call(0x5e04a0,{P(p)}); }
    static unsigned Before(const U* a,const U* b) { return Call(0x5e0cf0,{},{P(a),P(b)})&255; }
    U replay=0;
    U table[1]{P((void*)Receive)};
    U sink[3]{P(table),P(sink+1),P(sink+1)};
    static inline U worker=0,signals=0;
    static int __stdcall Wake(U event) {
        Check(event==1 && worker);
        Byte(worker+0x179)=1;
        ++signals;
        return 1;
    }
    static U __stdcall Rest(U ms,U alertable) {
        Check(ms==100 && alertable==1 && worker);
        Byte(worker+0x179)=1;
        return 0;
    }
    static void __thiscall Receive(U,U msg,U) { Message(msg); }
    explicit ReplayDriver(Tape& t) : Stream(t),Host(2,0,false) {}
    ~ReplayDriver() { Call(0x4a44c0,{},{P(sink)}); }
    void Install() {
        U valid[8]{},out[3]{};
        Call(0x402ec0,{0,P(valid)});
        for (U id:{2,67,187}) Call(0x404650,{0,0,0,0,id,P(out)},{P(valid)});
        U ptr=P(&input);
        replay=Call(0x5de290,{0,m},{P(&ptr),P(valid)});
        Check(!ptr && replay==C(0) && W(replay)==0x135f5dc);
        Check(std::string(String(replay+4))=="Replay" && !W(replay+0x20) && !W(replay+0x24));
        Check(!CallF(0x5db5d0,{0,replay}) && !CallF(0x5db5e0,{0,replay}) && !Call(0x5db5f0,{0,replay}));
        Call(0x402df0,{0,P(valid)});
        Call(0x5ddf70,{0,m},{P("observer"),1,84,201});
        Call(0x4a4330,{m+4},{0,50,P(sink)});
    }
    void Partial(U limit) {
        // Step the original worker body synchronously. End each iteration in
        // SleepEx or SetEvent, keeping the original nonblocking read and unget.
        auto& tape=*input.tape;
        tape.limit=limit;
        SetImport(0x10c55b4,(void*)Wake);
        SetImport(0x10c54f4,(void*)Rest);
        worker=replay;
        signals=0;
        W(m+0x4a4)=1;
        W(replay+0x150)=1;
        Call(0x5dcf60,{0,replay});
        Check(Byte(replay+0x178) && tape.pos==limit);
        Call(0x5dd300,{0,replay});
        Check(!signals && Byte(replay+0x178));
        Byte(replay+0x179)=0;
        tape.limit=U(tape.data.size());
        Call(0x5dd300,{0,replay});
        Check(signals==1 && !Byte(replay+0x178) && tape.pos==limit);
        W(m+0x4a4)=W(replay+0x150)=0;
        Byte(replay+0x179)=0;
        worker=0;
        Trace();
    }
    void Ready() { Call(0x5de340,{0,m}); }
    void Send(U fn,U self,U type,const std::string& data) {
        U msg[21]{};
        Call(0x4a93a0,{},{P(msg),type,U(data.size())});
        std::memcpy(reinterpret_cast<void*>(msg[0]+3),data.data(),data.size());
        Call(fn,{0,self},{P(msg)});
        Call(0x4a9440,{0,0,0,0,P(msg)});
    }
    void SendReplay(U type,const std::string& data) { Send(0x5dd4d0,replay,type,data); }
    void Advance() { Send(0x5de830,m,0,WordString(1)); }
    void PollOnce() { ++ticks; Call(0x5deaf0,{0,m}); }
    void Step(U beat) { Check(W(m+0x488)>=beat); Call(0x5df390,{0,m},{beat}); }
    void DumpReplay() { Call(0x5dd7d0,{0,replay},{0}); }
    void Trace() {
        U r=replay,ack=W(r+0xbc);
        std::printf(" r%u%u%u%u-%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",Byte(r+0x54),Byte(r+0x14c),
            Byte(r+0xcc),Byte(r+0xcd),input.tape->pos,W(r+0x140),W(r+0x50),W(r+0xac),W(r+0xb0),
            W(r+0xb4),W(r+0xc8),W(ack),W(ack+4),W(m+0x484),W(m+0x488),W(m+0x48c),W(m+0x490));
    }
};
} // namespace clients
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    clients::Init();
    return clients::Replays<clients::ReplayDriver>(argc>1?std::atoi(argv[1]):128);
}
