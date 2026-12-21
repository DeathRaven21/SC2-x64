#pragma once
#include "CUnitCommand.h"
#include "IdPool.h"
#include <map>
#include <vector>

namespace Moho {
struct STISnapshotVectors;

// Commands live until they lose their final participant and are collected by
// Update. Their destructors unregister them. The Sim and its Lua state must
// outlive the database and every command issued against it.
class CCommandDB {
public:
    explicit CCommandDB(Sim* sim) : mSim(sim) {}                              // 0x7eb8f0
    CCommandDB(const CCommandDB&)=delete;
    CCommandDB& operator=(const CCommandDB&)=delete;
    ~CCommandDB();                                                             // 0x7eb9a0
    CUnitCommand* Create(SUnitCommand);                                        // 0x7ebce0
    CUnitCommand* Find(int id) const;                                          // 0x7ebdc0
    // Release a cancelled ID or unlink a command already being destroyed.
    void Remove(int id);                                                       // 0x7ebdf0
    void Update(bool force,STISnapshotVectors&);                              // 0x7ebe80

    Sim* mSim;
    std::map<unsigned,CUnitCommand*> mCommands;
    IdPool mIds;
    std::vector<int> mRemoved;
};
} // namespace Moho
