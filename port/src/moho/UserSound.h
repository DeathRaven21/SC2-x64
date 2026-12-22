#pragma once
#include "gpg/DListNode.h"
#include <memory>
#include <string>

namespace Moho {
struct SSTIEntityVariableData;
class UserBounds;
struct UserMeshSight;
class CAmbientSoundImpl;

class IAmbientSoundHandle {
public:
    virtual void Release()=0;                                                 // 0xa9e0a0
protected:
    ~IAmbientSoundHandle()=default;
};

struct AmbientRelease {
    void operator()(IAmbientSoundHandle* p) const { p->Release(); }
};
using AmbientHandle=std::unique_ptr<IAmbientSoundHandle,AmbientRelease>;

class CUserSoundManagerImpl {
public:
    CUserSoundManagerImpl()=default;                                           // 0xa9d860
    ~CUserSoundManagerImpl();                                                 // 0xa9ed50
    CUserSoundManagerImpl(const CUserSoundManagerImpl&)=delete;
    CUserSoundManagerImpl& operator=(const CUserSoundManagerImpl&)=delete;
    static CUserSoundManagerImpl& Get();

    // The entity owns the handle and keeps both borrowed fields alive.
    AmbientHandle CreateAmbient(const SSTIEntityVariableData&,UserBounds&);     // 0xa9d7b0
    void TickAmbient();                                                       // 0xa9e730
    void UpdateAmbient(const UserMeshSight&,float fraction);
    void SetVolume(const std::string& category,float volume);                 // 0xa9eae0
    float GetVolume(const std::string& category) const;                       // 0xa9eb90
    void MuteEffects(bool muted);                                             // 0xa9ec30
    void Play(const std::string& event);                                      // 0xa9ec40
    void JoystickClick();                                                     // 0xa9ecd0

    static inline bool useScreenPos=true;                                     // 0x15205b6
private:
    gpg::DListNode ambient;
};
} // namespace Moho
