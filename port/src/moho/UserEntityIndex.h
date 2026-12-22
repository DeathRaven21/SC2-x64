#pragma once
#include "UserEntityInsert.h"
#include "UserSelectionInsert.h"

namespace Moho {
// A retired prop may still be visible after a different entity has taken
// its ID. Both follow-up passes therefore key their weak links by address.
struct UserEntityIndex {
    explicit UserEntityIndex(UserEntityMap& visible) : visible(visible) {}
    UserEntityMap& visible;                                                    // +0x5c
    UserSelection killed,intel;                                                // +0x448,+0x454

    void Show(UserEntity& entity) {                                            // 0xa89a70
        InsertUserEntity(visible,entity.mId.value,&entity);
    }
    void Hide(const UserEntity& entity) {                                      // 0xa89aa0
        visible.erase(entity.mId.value);
    }
    void Kill(UserEntity& entity) {                                            // 0xa89ae0
        Hide(entity);
        entity.mHidden=true;
        InsertUserSelection(killed,&entity,&entity);
    }
    void Track(UserEntity& entity) {                                           // 0xa89b40
        InsertUserSelection(intel,&entity,&entity);
    }
    void Untrack(const UserEntity& entity) {                                   // 0xa89b60
        auto pos=intel.find(&entity);
        if (pos!=intel.end()) SkipExpired(intel,intel.erase(pos));
    }

    // 0x74d300. Iteration drops expired entries when advancing to the
    // next live one. The retired-prop callback can also invalidate the
    // current weak link. Do not retain its key across address reuse.
    template<class F>
    static void Visit(UserSelection& entries,F visit) {
        for (auto it=entries.begin();it!=entries.end();) {
            if (auto* entity=it->second.Get()) visit(*entity);
            if (it->second.Get()) ++it;
            else it=entries.erase(it);
        }
    }
private:
    static UserSelection::iterator SkipExpired(UserSelection& entries,UserSelection::iterator it) {
        while (it!=entries.end() && !it->second.Get()) it=entries.erase(it);
        return it;
    }
};
} // namespace Moho
