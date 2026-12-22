#include "vector_length.h"
#include "vector_unwind.h"
#include "statvalues.h"
#include "../conditionslots_fixture.h"

namespace conditionslots {
struct Slots {
    U proxy=0;
    U *first=nullptr,*last=nullptr,*end=nullptr;
    U Addr() { return P(this); }
    void Snapshot(Trace& out) {
        U stop=0;
        Check(Call(0x92d890,{P(&stop),Addr()})==P(&stop) && stop==P(last));
        out.Add(first ? U(end-first):0);
        out.Add(first ? U(last-first):0);
        for (auto* it=first;it!=last;++it) out.Add(*it);
    }
    void Assign(Slots& other) {
        Check(Call(0x92d790,{},{Addr(),other.Addr()})==Addr());
    }
    ~Slots() {
        Call(0x92ba90,{0,0,0,0,Addr()});
        Check(!first && !last && !end);
    }
};
struct Original {
    Slots slots;
    void Reserve(U n) { Call(0x92bed0,{0,slots.Addr()},{n}); }
    void Insert(U pos,U n,U from,U value) {
        U ptr=slots.first && slots.first+from!=slots.last ? P(slots.first+from):P(&value);
        Call(0x92c050,{n},{slots.Addr(),P(slots.first)+4*pos,ptr});
    }
    void Snapshot(Trace& out) { slots.Snapshot(out); }
    void Copy(Trace& out,U mode) {
        Slots copy,b,empty;
        Check(Call(0x92d6d0,{},{copy.Addr(),slots.Addr()})==copy.Addr());
        Check(copy.first!=slots.first && copy.last==copy.end);
        copy.Snapshot(out);
        if (mode) {
            Call(0x92bed0,{0,b.Addr()},{64});
            Call(0x92c050,{mode==1 ? 1u:61u},{b.Addr(),P(b.first),P(copy.first)});
        }
        b.Assign(copy);
        b.Assign(b);
        b.Snapshot(out);
        Check(Call(0x92dd10,{P(b.first),0,P(b.last)},{P(copy.first)})==P(b.last));
        b.Snapshot(out);
        b.Assign(empty);
        b.Snapshot(out);
        copy.Snapshot(out);
    }
    static void Tokens(Trace& out,const std::string& ids) {
        using stats32::Text;
        struct {
            U pad[4]{};
            Text separators{},dropped{};
            U flags=0,first[2]{},last[2]{},active=0;
            Text token{};
        } state;
        auto& it=state.separators;
        Check(P(&state.token)==P(&it)+0x50);
        stats32::Init(it,"");
        stats32::Init(state.dropped,"");
        stats32::Init(state.token,"");
        Text s{};
        stats32::Init(s,ids.c_str());
        Check(Call(0x92ec20,{0,P(&s)},{P(state.last)})==P(state.last));
        Check(state.last[0]==0xfffffffcu && state.last[1]==P(s.c_str())+s.size);
        state.first[0]=state.last[0];state.first[1]=P(s.c_str());
        do {
            Call(0x92d610,{P(&it)});
            out.Token(std::string(state.token.c_str(),state.token.size),state.first[1]-P(s.c_str()));
        } while (state.active);
        stats32::Take(s);
        stats32::Take(state.token);
        Call(0x92b010,{P(&state)});
        Check(it.capacity==15 && state.dropped.capacity==15);
    }
    static void Limits() {
        vector32::Cleanup(0x92bed0,{0x92bf9b});
        vector32::Cleanup(0x92d6d0,{0x92d779});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x92c230);
        Check(vector32::captured);
    }
};
} // namespace conditionslots

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return conditionslots::Cases<conditionslots::Original>(argc,argv);
}
