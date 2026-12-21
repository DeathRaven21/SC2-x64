// gpg logging: literal 64-bit port. See include/gpg/Log.h.
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cstdarg>
#include <cstring>

namespace gpg {

// One attached target: 0x10 bytes in the original {+0 previous, +4 next, +8 target, +0xc first, +0xd busy, +0xe removed}.
struct LogTargetNode {
    LogTargetNode* mPrev;
    LogTargetNode* mNext;
    LogTarget* mTarget;
    bool mFirst;
    bool mBusy;
    bool mRemoved;
};
// One open scope: 0x24 bytes in the original {+0 owner, +4 name, +0x20 stack}.
struct LogContextEntry {
    LogContextEntry** mOwner;
    std::string mName;
    ContextStack* mStack;
};
// The scopes open on one thread: 0x14 bytes in the original {+4 vector, +0x10 how many the last line reported}.
struct ContextStack {
    std::vector<LogContextEntry*> mEntries;
    int mReported = 0;
    ~ContextStack();                                     // 0xb7c990
};

namespace {

void Unlink(LogTargetNode* n) {                          // 0xb7cb30
    n->mPrev->mNext = n->mNext;
    n->mNext->mPrev = n->mPrev;
    n->mNext = n;
    n->mPrev = n;
}

// 0xb7d370 (edi = entry): takes the entry out of its stack; the caller frees it.
void Detach(LogContextEntry* entry) {
    *entry->mOwner = nullptr;
    std::vector<LogContextEntry*>& v = entry->mStack->mEntries;
    for (size_t i = v.size(); i > 0; i--) {
        if (v[i - 1] == entry) {
            int index = static_cast<int>(i - 1);
            v.erase(v.begin() + index);
            if (index < entry->mStack->mReported) entry->mStack->mReported = index;
            break;
        }
    }
    entry->mName = std::string();
}

struct StackHolder {                                     // deletes the thread's stack when the thread ends
    ContextStack* mStack = nullptr;
    ~StackHolder() { delete mStack; }
};
thread_local StackHolder tStack;

} // namespace

ContextStack::~ContextStack() {
    while (!mEntries.empty()) {
        LogContextEntry* e = mEntries.back();
        if (e) { Detach(e); delete e; }
        else mEntries.pop_back();
    }
}

LogTarget::~LogTarget() {
    if (mNode) GetLogBuffer()->RemoveTarget(this);
}

LogBuffer::LogBuffer() {
    mHead = new LogTargetNode;
    mHead->mPrev = mHead;
    mHead->mNext = mHead;
    mHead->mTarget = nullptr;
    mHead->mFirst = mHead->mBusy = mHead->mRemoved = false;
}

void LogBuffer::Write(int category, const char* text) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    ContextStack* stack = tStack.mStack;
    std::vector<std::string> context;
    int previous = 0;
    if (stack) {
        unsigned count = static_cast<unsigned>(stack->mEntries.size());
        context.resize(count);
        for (unsigned i = 0; i < count; i++) context[i] = stack->mEntries[i]->mName;
        previous = stack->mReported;
        stack->mReported = static_cast<int>(count);
    }
    if (stack != mLastWriter) {
        previous = 0;
        mLastWriter = stack;
    }
    std::string message(text, strlen(text));
    LogTargetNode* node = mHead->mNext;
    while (node != mHead) {
        if (node->mBusy) continue;                       // as in the original: no step past a busy entry
        LogTargetNode* current = node;
        bool first = current->mFirst;
        current->mBusy = true;
        current->mFirst = false;
        current->mTarget->OnMessage(category, message, context, first ? 0 : previous);
        node = current->mNext;
        current->mBusy = false;
        if (current->mRemoved) {
            Unlink(current);
            delete current;
        }
    }
}

void LogBuffer::AddTarget(LogTarget* target) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    LogTargetNode* n = new LogTargetNode;
    n->mTarget = target;
    n->mFirst = true;
    n->mBusy = false;
    n->mRemoved = false;
    target->mNode = n;
    n->mPrev = mHead->mPrev;                             // at the end of the ring
    n->mNext = mHead;
    mHead->mPrev = n;
    n->mPrev->mNext = n;
}

void LogBuffer::RemoveTarget(LogTarget* target) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    LogTargetNode* n = target->mNode;
    if (!n->mBusy) {
        Unlink(n);
        delete n;
    } else {
        n->mRemoved = true;                              // Write frees it when OnMessage returns
    }
    target->mNode = nullptr;
}

LogContextEntry* LogBuffer::PushContext(LogContextEntry** owner, const char* name) {
    // The original takes no lock here.
    ContextStack* stack = tStack.mStack;
    if (!stack) {
        stack = new ContextStack;
        tStack.mStack = stack;
    }
    LogContextEntry* entry = new LogContextEntry;
    entry->mOwner = owner;
    entry->mName = std::string(name, strlen(name));
    entry->mStack = stack;
    stack->mEntries.push_back(entry);
    return entry;
}

void LogBuffer::PopContext(LogContextEntry* entry) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    if (entry) {
        Detach(entry);
        delete entry;
    }
}

LogBuffer* GetLogBuffer() {
    static LogBuffer* sBuffer = new LogBuffer;           // 0xb7ca30; the original deletes it at exit (0xb7ca90)
    return sBuffer;
}

LogContext::LogContext(const char* name) {
    mEntry = nullptr;
    LogBuffer* log = GetLogBuffer();
    if (log) mEntry = log->PushContext(&mEntry, name);
}

LogContext::~LogContext() {
    if (mEntry) GetLogBuffer()->PopContext(mEntry);
}

void LOG_Write(int category, const char* text) {
    LogBuffer* log = GetLogBuffer();
    if (log) log->Write(category, text);
}

void LOG_Printf(int category, const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::string text = STR_VPrintf(format, args);
    va_end(args);
    LogBuffer* log = GetLogBuffer();
    if (log) log->Write(category, text.c_str());
}

void LOG_Printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::string text = STR_VPrintf(format, args);
    va_end(args);
    LogBuffer* log = GetLogBuffer();
    if (log) log->Write(1, text.c_str());
}

} // namespace gpg
