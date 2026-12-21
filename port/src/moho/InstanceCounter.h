#pragma once
#include "EngineStats.h"

namespace Moho {

// 0x409980, 0x409ab0, 0x4fbff0 and 0x4ff250 use MSVC's demangled type_info::name spelling.
// Underscores within the type name would open extra levels in the tree.
struct InstanceCounter {
    const char* name;
    StatItem* cached = nullptr;
    std::uint64_t generation = 0;

    int Update(int delta) {
        auto& stats = EngineStats::Get();
        std::unique_lock<gpg::TimedMutex> guard(stats.mMutex);
        if (generation != stats.mRemovalGeneration || !cached) {
            std::string path("Instance Counts_");
            for (const char* p = name; *p; ++p)
                if (*p != '_') path.push_back(*p);
            bool created = false;
            cached = stats.FindUnlocked(path.c_str(), true, &created);
            if (created) cached->SetType(2);
            generation = stats.mRemovalGeneration;
        }
        if (delta) cached->Add(delta);
        return cached->mValue.load();
    }
};

} // namespace Moho
