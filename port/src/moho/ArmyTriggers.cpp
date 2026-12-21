#include "ArmyTriggers.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include <algorithm>
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct OwnerGuard : WeakPtr<CScriptObject> {
    explicit OwnerGuard(CScriptObject* owner) { Set(owner); }
    ~OwnerGuard() { UnlinkFromChain(); }
};

void Notify(OwnerGuard& owner,const std::string& name) {                       // 0x70a350
    if (!owner.Get()) return;
    auto method=owner.Get()->Get("OnStatsTrigger");
    auto* state=method.State();
    if (!owner.Get() || !state) return;
    const int top=lua_gettop(state);
    if (method.Push() && !lua_isnil(state,-1) && owner.Get()->Table().Push()) {
        lua_pushstring(state,name.c_str());                                   // 0x70a890
        lua_pcall(state,2,0,0);
    }
    lua_settop(state,top);
}

bool Contains(const StatItem& root,const CArmyStatItem* target) {
    if (&root==target) return true;
    for (auto* p=root.FirstChild();p;p=p->NextSibling())
        if (Contains(*p,target)) return true;
    return false;
}
} // namespace

bool STrigger::Satisfied() const {                                              // 0x822b24
    bool result=false;
    for (auto& condition:mConditions) {
        if (!condition.mItem) return false;
        auto& item=*condition.mItem;
        float value=condition.mCategory.mHelper.mRules
            ? item.GetBlueprintStat(condition.mCategory) : StatFloat(item);
        // An unknown operator leaves the preceding comparison unchanged.
        switch (condition.mOperator) {
        case TRIGGER_GreaterThan: result=value>condition.mValue; break;
        case TRIGGER_GreaterThanOrEqual: result=value>=condition.mValue; break;
        case TRIGGER_LessThan: result=value<condition.mValue; break;
        case TRIGGER_LessThanOrEqual: result=value<=condition.mValue; break;
        }
        if (!result) return false;
    }
    return result;
}

CArmyStats::CArmyStats(CAiBrain* owner) { mOwner.Set(owner); }
CAiBrain* CArmyStats::Owner() const { return static_cast<CAiBrain*>(mOwner.Get()); }
CArmyStats::~CArmyStats() { mOwner.UnlinkFromChain(); }

std::shared_ptr<STrigger> CArmyStats::FindTrigger(const char* name) const {
    ValidateCache();
    for (auto& entry:mTriggers)
        if (entry && !_stricmp(entry->mName.c_str(),name)) return entry;
    return {};
}

void CArmyStats::EnsureTrigger(const char* name) {
    if (FindTrigger(name)) return;
    auto trigger=std::make_shared<STrigger>();
    trigger->mName=name;
    mTriggers.push_front(std::move(trigger));
}

void CArmyStats::AddTriggerCondition(const char* name,const char* path,ETriggerOperator op,
                                     float value,const EntityCategory& category) {
    auto trigger=FindTrigger(name);
    if (!trigger) return;
    auto* item=Find(path);
    if (!item) return;
    SCondition condition{item,op,category,value};
    auto& list=trigger->mConditions;
    list.InsertRange(list.end(),&condition,&condition+1);                       // 0x825d50
}

void CArmyStats::RemoveTrigger(const char* name) {
    ValidateCache();
    for (auto it=mTriggers.begin();it!=mTriggers.end();++it)
        if (*it && !_stricmp((*it)->mName.c_str(),name)) {
            mTriggers.erase(it);
            return;
        }
}

void CArmyStats::Remove(const char* path) {
    // 0x822510 also evicts unrelated cache keys containing the path.
    // Keep both phases under one lock. 0x817630 re-enters its own
    // nonrecursive timed mutex in GetItem.
    std::unique_lock<gpg::TimedMutex> lock(mMutex);
    auto* item=FindUnlocked(path,false);
    if (item==mRoot) item=nullptr;
    ValidateCache();
    for (auto it=mCache.begin();it!=mCache.end();) {
        if (it->first.find(path)!=std::string::npos || (item && Contains(*item,it->second)))
            it=mCache.erase(it);
        else ++it;
    }
    if (item) {
        // Watched nodes are borrowed. Drop a whole trigger rather than
        // firing the remaining conditions after deletion of a subtree.
        mTriggers.remove_if([&](auto& trigger) {
            if (!trigger) return true;
            for (auto& condition:trigger->mConditions)
                if (Contains(*item,condition.mItem)) return true;
            return false;
        });
        ++mRemovalGeneration;
        delete item;
    }
    mCachedGeneration=mRemovalGeneration;
}

void CArmyStats::PollTriggers() {
    ValidateCache();
    std::list<std::shared_ptr<STrigger>> completed;
    for (auto it=mTriggers.begin();it!=mTriggers.end();) {
        auto current=it++;
        if (*current && (*current)->Satisfied()) completed.splice(completed.begin(),mTriggers,current);
    }
    // All matches leave the active list before Lua runs. A callback can
    // register the same name for a later tick or release the script owner.
    OwnerGuard owner(mOwner.Get());
    for (auto& trigger:completed) Notify(owner,trigger->mName);
}
} // namespace Moho
