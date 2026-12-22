#pragma once
#include "UserCommand.h"
#include "gpg/managed_fastvector.h"

namespace Moho {

// A simulation snapshot can arrive after more orders were already sent.
// Keep the received queue and the changes awaiting confirmation separate.
class UserCommandQueue {
public:
    using Entries=gpg::managed_fastvector_n<ScopedWeakPtr<UserCommand>,2>;
    explicit UserCommandQueue(UserEntity& owner,UserCommandDB& db)
        : mOwner(owner),mDatabase(db) {}                                       // 0xaa9550
    void Apply(const gpg::fastvector<int>& ids);                               // 0xaa9660
    void Apply(const gpg::fastvector<EntId>& ids);                          // 0xaa9660 for STIUnitIds
    void Add(UserCommand&,unsigned beat,unsigned reference=~0u);                // 0xaa97d0
    void Clear(unsigned beat);                                                 // 0xaa9860
    void Remove(UserCommand&,unsigned beat);                                   // 0xaa98e0
    const Entries& Commands();                                                 // 0xaa9970
    unsigned Count() { return unsigned(Commands().size()); }                    // 0xa1db00
    // The raw tail can expire even while an earlier command remains live.
    UserCommand* Back() {                                                      // 0xa1db40
        const auto& slots=Commands();
        return slots.size() ? slots.end()[-1].Get():nullptr;
    }
    UserCommand* First();                                                      // 0xaa9d00
    UserCommand* Last();                                                       // 0xaa9d40
    void Advance(unsigned beat);                                               // 0xaa9d70
    bool Contains(const UserCommand*);                                         // 0xaa9e20

private:
    struct Edit {
        enum Kind { Append,Clear,Remove };
        unsigned beat;
        Kind kind;
        ScopedWeakPtr<UserCommand> command;
        unsigned reference=~0u;
    };
    UserEntity& mOwner;
    UserCommandDB& mDatabase;
    Entries mReceived;
    std::deque<Edit> mEdits;
    Entries mResult;
    bool mDirty=false;
    void Invalidate();
};
} // namespace Moho
