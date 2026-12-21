#pragma once
#include "clientflow_fixture.h"
#include <algorithm>

namespace clients {
struct Tape {
    std::string data;
    U pos=0,limit=0;
    bool destroyed=false;
    void Add(U type,const std::string& payload) {
        U size=U(payload.size())+3;
        data+=ByteString(type)+ByteString(size)+ByteString(size>>8)+payload;
    }
    U Read(char* bytes,U count) {
        Check(!destroyed && pos<=limit && limit<=data.size());
        U n=std::min(count,limit-pos);
        std::memcpy(bytes,data.data()+pos,n);
        pos+=n;
        return n;
    }
    void Unget(int value) {
        Check(pos && !destroyed && std::uint8_t(data[pos-1])==std::uint8_t(value));
        --pos;
    }
    bool End() const { return pos==data.size(); }
    explicit Tape(U k) {
        if (k%13!=12) {
            Add(9,"ignored before source");
            Add(1,ByteString(2));
            Add(5,std::string(79+k%50,'a'));
            Add(0,WordString(1));
            Add(8,WordString(k));
            Add(0,WordString(2));
            Add(1,ByteString(15));
            Add(10,"ignored");
            Add(0,WordString(1));
            Add(1,ByteString(187));
            Add(11,ByteString(0)+ByteString(k));
            Add(0,WordString(1));
            Add(1,ByteString(67));
            if (k&1) Add(2,{});
            Add(12,Nickname(k));
            Add(0,WordString(1));
            Add(4,"final");
        }
        if (k%5==2) data.append("\x09\x08",2);
        if (k%5==3) data.append("\x09\x08\x00\x02",4);
        limit=U(data.size());
    }
};
template<class Driver> int Replays(U n) {
    for (U k=0;k<n;++k) {
        Tape tape(k);
        // Two generic operations adjacent to the replay containers. Check
        // the dereference and signed comparison independently of playback.
        U a=Base(k),b=Base(k+1);
        std::printf("\n%u %08x%u",k,Driver::WordAt(&a),Driver::Before(&a,&b));
        {
            Driver d(tape);
            d.Install();
            if (k<4) d.Partial(1+k);
            d.Ready();
            d.SendReplay(0x39,WordString(2));
            d.Trace();
            d.PollOnce();
            d.Trace();
            for (U beat=1;beat<=8;++beat) {
                d.Advance();
                d.PollOnce();
                d.Trace();
                d.Step(beat);
                d.Trace();
            }
            if (k%19==0) d.DumpReplay();
            Check(tape.destroyed && tape.End());
        }
        Check(tape.destroyed);
    }
    return 0;
}
} // namespace clients
