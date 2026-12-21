#pragma once
#include "orig32.h"
#include <cstddef>

namespace stats32 {

using U = uint32_t;
struct Text {
    U proxy;
    union { char small[16]; char* heap; };
    U size, capacity;
    const char* c_str() const { return capacity < 16 ? small : heap; }
};
template<class T> struct Vector { U proxy; T *begin, *end, *cap; };
struct Sample { int frame; float value; };
struct Node;
struct Link { Link *prev, *next; Node *parent, *item; };
struct Node {
    U* vt;
    Link sibling, children;
    int mValue;
    Text mString;
    int mPrevValue;
    Text mPrevString;
    Vector<Sample> mHistory;
    Text mName;
    int mType, mMode;
    U mMutex[4];

    Node* Parent() const { return sibling.parent; }
    Node* FirstChild() const { return children.next->item; }
    Node* NextSibling() const { return sibling.next->item; }
};
static_assert(sizeof(Node) == 0xa8 && offsetof(Node, mType) == 0x90);
struct Stats {
    U* vt;
    Node* mRoot;
    U state, event;
    Node* Root() const { return mRoot; }
};
struct Engine : Stats {
    Text mLogName, mLogPath;
    int mFrame;
    bool mLogging;
};
static_assert(sizeof(Engine) == 0x50);

inline Engine& Get() { return *reinterpret_cast<Engine*>(Call(0x40b990)); }
inline Node* Lookup(Stats& stats, const char* path, bool create = true) {
    return reinterpret_cast<Node*>(Call(0x410220, {}, {P(&stats), P(path), U(create)}));
}

} // namespace stats32
