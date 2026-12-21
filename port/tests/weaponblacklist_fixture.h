#pragma once
#include "actorser_fixture.h"

namespace wbtest {
using actorser::Sample;
using actorser::Check;
using actorser::Emit;
using actorser::U;
constexpr U slots=6;
template<class T> struct Cases : T {
    void Save(FILE* f,Sample s) {
        U k=s.k;
        this->Clear(k);
        this->Resize(0);
        this->Copies(k);
        this->Trace();
        for (U i=0;i<slots+1;++i) {
            this->Move(i%slots,0);
            this->Add((i*3+k)%(slots+1));
        }
        this->Trace();
        this->Tick();
        this->Add(k%(slots+1));
        this->Add(k%(slots+1));
        this->Trace();
        // Exercise insertion from an aliased source, with and without growth,
        // including the case where the inserted run extends past the old end.
        this->Reserve(k%3==0?25:0);
        this->Insert((k>>1)%(this->Count()+1),k%5+1,k%this->Count());
        this->Trace();
        this->Erase(k%this->Count());
        this->Resize(3+k%7);
        this->Copies(k);
        this->Trace();
        this->Add((k*3)%slots);
        this->Encode(f,k);
    }
    void Load(FILE* f,Sample s) {
        this->Decode(f,s.k);
        this->Trace();
        this->Move(s.k%slots,s.k%2?0x80000000u:0x41200000u);
        this->Expire((s.k+2)%slots);
        this->Tick();
        this->Trace();
        for (U j=0;j<11;++j) {
            if (j==1) this->Add((s.k+1)%slots);
            this->Tick();
            Emit(this->Count());
        }
        Check(!this->Count());
        for (U i=0;i<slots;++i) this->Add(i);
        this->Clear(s.k+1);
        this->Trace();
    }
};
} // namespace wbtest
