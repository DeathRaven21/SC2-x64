#pragma once
#include "STIStates.h"
#include "gpg/Geometry.h"
#include <cstddef>
#include <string>
#include <vector>

namespace Moho {

// The same records are queued by sim-side sound events and reverb changes.
struct STISoundRequest {
    explicit STISoundRequest(const char* name);                                   // 0x781220
    STISoundRequest(const STISoundRequest&);                                      // 0x620600
    STISoundRequest& operator=(const STISoundRequest&);                           // 0x780c90

    std::string mName;
    int mKind=0;
    gpg::Vector3 mPosition{}; // Set by positional callers. x86 leaves these words alone.
    float mUnknown2C=-1.0f;
    unsigned mArmy=0;
    bool mHero=false;
    bool mFlag35=false;
    EntId mEntity{0xf0000000u};
};

using STISoundRequests=std::vector<STISoundRequest>;
void ReserveSoundRequests(STISoundRequests&,std::size_t count);                   // 0x61c430
STISoundRequests::iterator InsertSoundRequest(STISoundRequests&,std::size_t index,
                                              const STISoundRequest&);           // 0x7810f0
void AppendSoundRequest(STISoundRequests&,const STISoundRequest&);               // 0x781160, 0x781200
} // namespace Moho
