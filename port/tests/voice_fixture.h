#pragma once
#include "gsmmsg_fixture.h"
#include <array>
#include <vector>

namespace voicetest {
using U=std::uint32_t;
using gsmplayer::Dump;
using Callback=void(*)(unsigned);
inline U trial=0,captures=0;
inline bool failed=false;
inline void Check(bool value) {
    if (!value) { std::fprintf(stderr,"voice trial %u\n",trial);std::abort(); }
}
inline U Uid(U slot) { return (trial%2?0x80100000u:1000u)+trial*37+slot*11; }
inline long long Id(U slot) { return (static_cast<long long>(slot+1)<<40)+unsigned(trial*73+15); }

template<class F> void Fill(U slot,F set) {
    set(0x40,slot==1?"Alice":std::string(20+slot,char('k'+slot)));
    set(0x78,std::string("easy"));
}
inline void Callback1(U uid) { std::printf("A%08x ",uid); }
inline void Callback2(U uid) { std::printf("B%08x ",uid); }
inline void Log(const char* text) { std::printf("L%s\n",text); }
inline void Packet(U slot,const char* p,U size) {
    std::printf("P%u ",slot);
    Dump(p,size);
}

inline int Available(U& compressed,U& raw) {
    compressed=captures?63+captures:0;
    raw=compressed*5;
    std::printf("Q%u ",compressed);
    return 0;
}
inline int Capture(void* out,U capacity,U& bytes,U raw,U& rawOut) {
    Check(captures && capacity==63+captures && raw==capacity*5);
    if (!failed && trial%5==0) { std::putchar('!');failed=true;return 3; }
    std::putchar('C');
    bytes=capacity-trial%16;
    rawOut=0;
    std::memset(out,int('A'+captures),bytes);
    --captures;
    return 0;
}
inline int Decode(const void* data,U size,void* out,U capacity,U& written) {
    Check(size==3 && !std::memcmp(data,"mic",3));
    std::printf("D%u ",capacity);
    Check(capacity==0x5800 || capacity==0x6000);
    std::memset(out,capacity==0x5800?21:22,12);
    if (trial%4==1 && capacity==0x5800) { written=0x6000;return 4; }
    written=8+(trial%4);
    return trial%4==2?2:0;
}

template<class Harness> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u ",trial);
        Harness h;
        h.Key();
        h.Start();
        Check(!h.Send());
        h.Initialize(0);
        h.Initialize(3);
        auto flags=[&] {
            for (U j=0;j<4;++j) {
                U uid=Uid(j);
                std::printf("%d%d%d ",int(h.HasVoice(uid)),int(h.Muted(uid)),int(h.RemoteMuted(uid)));
            }
            std::putchar('\n');
        };
        h.CallbackAdd(Callback1);
        h.CallbackRemove(Callback2);
        h.Register(1,0);
        h.Register(1,1);
        h.Register(2,2);
        h.Slots(1,true);
        h.Slots(2,true);
        h.Slots(3,false);
        h.SetRemote(3,true);
        h.Unregister(Uid(3));
        h.SetStatus(Uid(3),false);
        h.SetMute(Uid(3),true);
        flags();
        h.SetStatus(Uid(0),trial&1);
        h.Status(trial&2,trial&4);
        h.Signal(1,0x49);
        h.Signal(2,0x6f);
        h.SetMute(Uid(0),true);
        h.SetMute(Uid(1),true);
        h.Sound();
        h.SetMute(Uid(1),false);
        h.IncomingMute(1,true);
        h.Sound();
        Check(h.Send());
        h.IncomingMute(1,false);
        h.IncomingMute(1,false);
        h.SetRemote(2,trial&8);
        h.Sound();
        h.Drain();
        flags();
        h.Start();
        h.Start();
        h.Stop();
        h.Stop();
        h.Toggle();
        h.Key();
        h.Key();
        captures=1+trial%3;
        failed=false;
        h.Update();
        h.CallbackAdd(Callback2);
        h.CallbackRemove(Callback1);
        h.Sound();
        h.Signal(1,trial&1?0x70:0x71);
        h.Sound();
        h.Drain();
        h.Slots(1,true);
        h.SetMute(Uid(1),true);
        Check(h.Send());
        h.Signal(1,0x6f);
        h.Sound();
        h.CallbackRemove(Callback2);
        h.Register(1,1);
        h.Sound();
        flags();
        h.Unregister(Uid(2));
        h.Expire();
        h.SetMute(Uid(1),false);
        Check(h.Send());
        h.Shutdown();
        h.Key();
        h.Shutdown();
        h.Slots(1,false);
        h.Slots(2,false);
        flags();
        h.Initialize(3);
        flags();
        h.Shutdown();
    }
    return 0;
}
} // namespace voicetest
