#pragma once
#include "DiskWatchListener.h"
#include "Task.h"

struct lua_State;
namespace Moho {

struct CVirtualFileSystem;

// Vtable 0x1347f08. The task and all callbacks borrow a live Lua VM.
// The listener is unfiltered, even when the Lua handler table is absent.
class ScrDiskWatcherTask final : public CTask {
    struct Counter { Counter(); ~Counter(); };
public:
    explicit ScrDiskWatcherTask(lua_State*);                                   // 0x4f5160
    ScrDiskWatcherTask(lua_State*,CDiskWatchHost&,CVirtualFileSystem* = nullptr);
    ~ScrDiskWatcherTask() override = default;                                   // 0x4f5220, 0x4f5240
    int Execute() override;                                                     // 0x4f52a0
    lua_State* State() const { return mState; }
    static int InstanceCount();                                                 // 0x4f5660
    static void RegisterReflection();
private:
    Counter mCount;
    lua_State* mState;                                                          // +0x1c
    CDiskWatchListener mListener;                                               // +0x20
    CVirtualFileSystem* mFiles;
};

} // namespace Moho
