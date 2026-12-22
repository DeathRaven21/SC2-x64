#pragma once
#include "gpg/DListNode.h"
#include "STISound.h"
#include <array>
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
    void Queue(const STISoundRequests&);                                      // 0xa9e1b0
    void Process(float fraction);                                             // 0xa9e310
    void Update(const UserMeshSight&,float fraction);                          // 0xa9e7c0
    void Lock() { locked=true; }                                              // 0xa9d840
    void Unlock() { locked=false; }                                           // 0xa9d850
    bool Locked() const { return locked; }
    const STISoundRequests& Requests() const { return requests; }
    unsigned Processed() const { return processed; }
    int Average() const { return average; }
    void TickAmbient();                                                       // 0xa9e730
    void UpdateAmbient(const UserMeshSight&,float fraction);
    void SetVolume(const std::string& category,float volume);                 // 0xa9eae0
    float GetVolume(const std::string& category) const;                       // 0xa9eb90
    void MuteEffects(bool muted);                                             // 0xa9ec30
    void Play(const std::string& event);                                      // 0xa9ec40
    void JoystickClick();                                                     // 0xa9ecd0

    static inline bool logDiscarded=false;                                    // 0x18ca64d
    static inline float listenerYPosMult=1;                                   // 0x1526570
    static inline bool useScreenPos=true;                                     // 0x15205b6
private:
    STISoundRequests requests;
    std::array<int,20> samples{};
    int average=0;
    unsigned sample=0,processed=0;
    bool locked=false;
    gpg::DListNode ambient;
};
} // namespace Moho
