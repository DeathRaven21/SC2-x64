#pragma once
#include "gpg/ByteString.h"

namespace Moho {
// Owned scene request carried from the Sim to UISceneInterface. Both
// strings may have a null buffer. The original record occupies 16 bytes.
struct STISceneRequest {
    unsigned mKind=0;
    gpg::ByteString mName;
    bool mFlag=false;
    gpg::ByteString mArgument;

    STISceneRequest()=default;
    STISceneRequest(unsigned kind,const char* name,bool flag,const char* argument);
    STISceneRequest(const STISceneRequest&);                                   // 0x7db5c0
    STISceneRequest& operator=(const STISceneRequest&);                         // 0x7dba40
};
} // namespace Moho
