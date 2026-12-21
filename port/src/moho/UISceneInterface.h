#pragma once
#include "STISceneRequest.h"

namespace Moho {
// Registered UI receivers, in construction order. The simulation queues
// only names and values. No interface pointer crosses the frame boundary.
class UISceneInterface {
public:
    explicit UISceneInterface(const char* name);                               // 0xb22660
    virtual ~UISceneInterface();                                               // 0xb226c0, 0xb226e0
    virtual void OnRequest(const STISceneRequest&)=0;                          // +0x04
    UISceneInterface(const UISceneInterface&)=delete;
    UISceneInterface& operator=(const UISceneInterface&)=delete;

    static UISceneInterface* Find(const char* name);                           // 0xb26d50
private:
    gpg::ByteString mName;
};
} // namespace Moho
