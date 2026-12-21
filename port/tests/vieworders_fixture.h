#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace orders {
using U=std::uint32_t;
inline U Bits(float value) {
    U raw;
    std::memcpy(&raw,&value,4);
    return raw;
}
struct State {
    bool shift=false,force=false,secondary=false,paused=false,pending=false,pendingPause=false;
    bool localPause=false,local=false,focus=false,suppressed=false,joystick=false;
    int mode=-1;
    bool update=false,release=false;
    float fraction=0,elapsed=0;
    U context=0;
};

template<class Test>
int Run(int argc,char** argv,Test& test) {
    const U count=argc>1?std::atoi(argv[1]):16384;
    for (U n=0;n<count;++n) {
        auto flag=[&](int bit){ return bool((n>>bit)&1); };
        std::printf("%u ",n);
        State state;
        state.context=n*918273u^0xa46535b3u;
        state.fraction=((n*137u)%257u)/256.f;
        state.elapsed=(n%1024u)/64.f;
        state.shift=true;
        test.Begin();
        if ((n%3)==1) test.Pin();
        if (n%3) test.Draw(state);
        if ((n%3)==2) test.Pin();
        state.shift=flag(0);state.force=flag(1);state.secondary=flag(2);
        state.paused=flag(3);state.pending=flag(4);state.pendingPause=flag(5);
        state.localPause=flag(6);state.local=flag(7);state.focus=flag(8);
        state.suppressed=flag(9);state.joystick=flag(10);state.mode=int((n>>11)&3)-1;
        state.update=flag(13);
        test.Draw(state);
        test.Unpin();
        state.force=true;
        state.secondary=state.paused=state.local=state.pending=state.focus=false;
        state.suppressed=state.joystick=false;
        state.release=flag(1);
        test.Draw(state);
        test.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace orders
