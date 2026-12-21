#pragma once
#include "actorser_fixture.h"
#include <string>
#include <vector>

namespace wpriority {
using actorser::Check;
using actorser::Emit;
using actorser::U;
using actorser::Sample;
inline const char* categories[]={"","COMMAND","ground squad","NAVAL","UNKNOWN",
                                "HIGH PRIORITY LONG NAME","MixedCase"};
inline const char* projectiles[]={"","/Weapons/Foo.bp","a\\B\\C","MISSING","projectile","VFX/BULLET/Projectile.bp"};

template<class T> struct Cases : T {
    void Save(FILE* f,Sample s) {
        U i=s.k;
        auto name=projectiles[i%6];
        this->Projectile(name,(i/2)%2,(i/3)%2);
        this->Reset(i%11,i);
        this->Trace();
        this->Reset(i%9+1,i+4);
        this->Trace();
        this->Copy(i%13);
        this->Trace();
        if (i%3==0) this->Reserve(26);
        this->Insert((i>>2)%(this->Size()+1),1+i%4,i%this->Size());
        this->Trace();
        this->Resize((i*23)%16);
        this->Trace();
        this->Encode(f,i);
        this->Reset(3,7);
    }
    void Load(FILE* f,Sample s) {
        this->Decode(f,s.k);
        this->Trace();
        this->Clear();
        Check(!this->Size());
    }
};
} // namespace wpriority
