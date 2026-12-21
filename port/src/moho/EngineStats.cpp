#include "EngineStats.h"
#include "ArmyStats.h"
#include "gpg/Str.h"

namespace Moho {

StatItem::StatItem(const char* name) : TDatTreeItem(this), mName(name) {}

StatItem::~StatItem() {                               // 0x41c630
    // Save the successor before each child unlinks itself.
    for (auto* child = FirstChild(); child;) {
        auto* next = child->NextSibling();
        delete child;
        child = next;
    }
}

void StatItem::SetType(int type) {                    // 0x4101c0, 0x4101f0
    int old = mType.load();
    while (!mType.compare_exchange_weak(old, type)) {}
}

template<class T> Stats<T>::Stats() : mRoot(new T("Root")) {}
template<class T> Stats<T>::~Stats() { delete mRoot; }

// 0x40ffc0, 0x410046. Matching is case-sensitive. The original looks at
// siblings in insertion order and allocates the entire suffix on a miss.
template<class T> T* Stats<T>::FindUnlocked(const char* path, bool create, bool* created) {
    std::vector<std::string> tokens;
    gpg::STR_GetTokens(path, "_", &tokens);
    T* parent = mRoot;
    // The x86 miss sets its flag even when there is no suffix to allocate.
    if (tokens.empty()) {
        if (create && created) *created = true;
        return nullptr;
    }
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        T* child = parent ? static_cast<T*>(parent->FirstChild()) : nullptr;
        while (child && child->mName != tokens[i]) child = static_cast<T*>(child->NextSibling());
        if (!child) {
            if (!create) return nullptr;
            for (; i < tokens.size(); ++i) {
                child = new T(tokens[i].c_str());
                child->SetParent(parent);
                parent = child;
            }
            if (created) *created = true;
            return child;
        }
        parent = child;
    }
    return parent;
}

template<class T> T* Stats<T>::GetItem(const char* path, bool create) {
    std::unique_lock<gpg::TimedMutex> lock(mMutex);
    bool created = false;
    auto* item = FindUnlocked(path, create, &created);
    if (created && item) item->SetType(2);
    return item;
}

template<class T> void Stats<T>::Remove(const char* path) {
    // 0x40b6e0 attempts a second acquisition inside 0x410220. Keep the
    // entire lookup and deletion in the outer critical section.
    std::unique_lock<gpg::TimedMutex> lock(mMutex);
    auto* item = FindUnlocked(path, false);
    if (item && item != mRoot) {
        ++mRemovalGeneration;
        delete item;
    }
}

template class Stats<StatItem>;
template class Stats<CArmyStatItem>;                  // 0x811880, 0x64f9a0, 0x650b60

EngineStats::EngineStats() : mLogName("stats.log") {}

EngineStats& EngineStats::Get() {
    static EngineStats instance;                       // 0x18cb204
    return instance;
}

} // namespace Moho
