#include "STISceneRequest.h"

namespace Moho {
STISceneRequest::STISceneRequest(unsigned kind,const char* name,bool flag,const char* argument)
    : mKind(kind),mFlag(flag) {
    mName.Assign(name);
    mArgument.Assign(argument);
}

STISceneRequest::STISceneRequest(const STISceneRequest& r)
    : STISceneRequest(r.mKind,r.mName.Data(),r.mFlag,r.mArgument.Data()) {}

STISceneRequest& STISceneRequest::operator=(const STISceneRequest& r) {
    mKind=r.mKind;
    mName.Assign(r.mName.Data());
    mFlag=r.mFlag;
    mArgument.Assign(r.mArgument.Data());
    return *this;
}
} // namespace Moho
