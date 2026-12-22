#pragma once
#include "Broadcaster.h"
#include <cstddef>
#include <vector>

namespace Moho {
class UserWorldInput;
struct UserSelectionChange;

// The registry borrows each listener. Both passes visit the original count in
// registration order, even if a callback appends a listener during the pass.
struct ISessionListener {
    virtual void Attach(UserWorldInput&)=0;
    virtual void Detach(UserWorldInput&)=0;
protected:
    ~ISessionListener()=default;
};

class SessionListenerList {
    std::vector<ISessionListener*> entries;
public:
    static constexpr std::size_t Limit=0x3fffffffu;
    static std::size_t Growth(std::size_t capacity,std::size_t size);
    std::size_t Size() const { return entries.size(); }
    std::size_t Capacity() const { return entries.capacity(); }
    ISessionListener& operator[](std::size_t i) const { return *entries[i]; }
    void Insert(std::size_t index,ISessionListener& listener);                 // 0xa68a60
    void Add(ISessionListener& listener) { Insert(Size(),listener); }          // 0xa68560
    void Attach(UserWorldInput&);                                            // 0xa68480
    void Detach(UserWorldInput&);                                            // 0xa684c0
};

class SelectionListener final : public ISessionListener, public Listener<const UserSelectionChange&> {
    UserWorldInput* world=nullptr;
public:
    void Attach(UserWorldInput&) override;                                   // 0xa680b0
    void Detach(UserWorldInput&) override;                                   // 0xa680f0
    void OnEvent(const UserSelectionChange&) override;                        // 0xa677a0
};

class PauseListener final : public ISessionListener, public Listener<bool> {
    UserWorldInput* world=nullptr;
public:
    void Attach(UserWorldInput&) override;                                   // 0xa68310
    void Detach(UserWorldInput&) override;                                   // 0xa68360
    void OnEvent(bool) override;                                             // 0xa681b0
};

// The original stores one active session and two static Lua listeners.
// Each native session owns its pair so that switching VMs never reuses
// the outgoing session's Lua state.
class SessionListeners {
    UserWorldInput& world;
    SessionListenerList listeners;
    SelectionListener selection;
    PauseListener pause;
public:
    explicit SessionListeners(UserWorldInput&);
    ~SessionListeners();
};
} // namespace Moho
