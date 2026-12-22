#pragma once
#include <cstdio>
#include <cstdlib>

struct GSMGameData;
namespace sessionexit {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Closed(bool synchronous) { Check(synchronous); std::putchar('C'); }
inline void Disconnected() { std::putchar('D'); }
inline void Reset() { std::putchar('R'); }
inline bool reenter;
inline void (*nested)();
inline void First(int reason) {
    std::printf("A%d",reason);
    if (reenter) nested();
}
inline void FirstGame(const GSMGameData&) { std::putchar('a'); }
inline void SecondGame(const GSMGameData&) { std::putchar('b'); }
inline void Second(int reason) { std::printf("B%d",reason); }

template<class Host> int Run(int argc,char** argv) {
    Host host;
    nested=Host::Nested;
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        reenter=(i%5)==1;
        host.Begin(int(i%18)-2,i&4,i&8);
        host.Subscribe(First);
        if (i&2) host.Subscribe(Second);
        if (i&16) host.Unsubscribe(First);
        if (i&32) host.Unsubscribe(Second);
        auto show=[&] {
            auto callback=host.GameCallback();
            std::putchar(callback==FirstGame?'a':callback==SecondGame?'b':'-');
            Check(!callback || callback==FirstGame || callback==SecondGame);
        };
        show();
        host.SubscribeGame(FirstGame);
        if (i%3==0) host.SubscribeGame(SecondGame);
        if (i%7==1) host.SubscribeGame(nullptr);
        show();
        host.UnsubscribeGame(i&4?FirstGame:SecondGame);
        show();
        if (i&8) host.UnsubscribeGame(nullptr);
        show();
        // Pending requests coalesce. Cross the sequence wrap in the full run.
        U sequence=0;
        for (U j=0;j<64;++j) sequence=host.Request(j+100,false);
        std::printf("%u ",sequence);
        host.Show();
        auto reason=int(i%11)-2;
        sequence=i%7==1 ? host.Default():host.Request(reason,i&1);
        std::printf(" %u ",sequence);
        host.Show();
        if (host.Pending()) host.Apply();
        host.Show();
        if (host.Pending()) host.Apply();
        host.Show();
        show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace sessionexit
