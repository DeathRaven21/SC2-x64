// gpg logging: literal 64-bit port of exe 0xb7ca30 .. 0xb7d470 (the log object, its targets, the per-thread
// context stack and the formatted entry points). Class names LogTarget and ContextStack come from the exe's RTTI;
// the other names are descriptive. Each comment gives the original address and how the function took its arguments.
//
// What replaces what: the lock at +8 -> std::recursive_mutex; boost::thread_specific_ptr<ContextStack> -> a thread_local
// pointer (there is exactly one log object, 0x18ca788); the once-flag 0x18ca784 / 0x47b920 -> a function-local
// static.
#pragma once
#include <iosfwd>
#include <mutex>
#include <string>
#include <vector>

namespace gpg {

class LogBuffer;
struct LogTargetNode;
struct ContextStack;
struct LogContextEntry;

// Receives every line that is logged (vtable 0x13a6a80: destructor, then the pure OnMessage).
class LogTarget {
public:
    LogTarget() {}
    virtual ~LogTarget();                                // 0xb7d420 / 0xb7d470: leaves the log if still attached
    // category: the number given to LOG_Printf. context: the names of the scopes open on the logging thread,
    // outermost first. previousDepth: how many of them this thread had already reported with its previous line
    // (0 for a target's first line and after another thread logged).
    virtual void OnMessage(int category, const std::string& text, const std::vector<std::string>& context, int previousDepth) = 0;
    LogTargetNode* mNode = nullptr;                      // +4
};

// Stream target (vtable 0x13a6ad8). The lifetime flags are independent.
class StreamLogTarget : public LogTarget {
public:
    enum Flags : unsigned { Attach = 1, OwnStream = 2 };
    StreamLogTarget(std::ostream* stream, unsigned flags);
    ~StreamLogTarget() override;
    StreamLogTarget(const StreamLogTarget&) = delete;
    StreamLogTarget& operator=(const StreamLogTarget&) = delete;
    void OnMessage(int category, const std::string& text,
                   const std::vector<std::string>& context, int previousDepth) override;

private:
    std::ostream* mStream;
    bool mOwnsStream;
};

// The log object: 0x24 bytes in the original.
class LogBuffer {
public:
    LogBuffer();                                         // 0xb7cae0 (esi = this)
    // 0xb7cc40 (stack = this, category, text; callee pops). A target that logs from inside OnMessage makes the
    // original spin forever (it meets its own busy entry and does not step past it); so does this port.
    void Write(int category, const char* text);
    void AddTarget(LogTarget* target);                   // 0xb7d040 (ecx = target, edi = this)
    void RemoveTarget(LogTarget* target);                // 0xb7d100 (eax = this, esi = target)
    // 0xb7ce90 (ecx = this, stack = owner, name; callee pops): opens a scope on the calling thread.
    LogContextEntry* PushContext(LogContextEntry** owner, const char* name);
    // 0xb7cff0 (eax = this, ecx = entry): closes it (scopes may close in any order).
    void PopContext(LogContextEntry* entry);

private:
    std::recursive_mutex mMutex;                         // +8 (the original's lock can be taken again by its owner)
    LogTargetNode* mHead;                                // +0x18: ring of attached targets, oldest first
    ContextStack* mLastWriter = nullptr;                 // +0x20
};

// 0xb7ca30 through the once-flag: the one log object (0x18ca788).
LogBuffer* GetLogBuffer();
// 0xb7cc40 as the older ported code calls it.
inline void LogBufferWrite(LogBuffer* buffer, int category, const char* text) { buffer->Write(category, text); }

// A named scope: lines logged while it is open carry its name. One pointer in the original.
class LogContext {
public:
    explicit LogContext(const char* name);               // 0xb7d170 (esi = this, stack = name)
    ~LogContext();                                       // 0xb7d1b0 (esi = this)
    LogContextEntry* mEntry;
};

void LOG_StartHistory();                        // start or restore the 100-message limit
bool LOG_ReplayHistory(LogTarget& target);       // false until first start
std::string LOG_HistoryText();

void LOG_Write(int category, const char* text);          // 0xb7d1e0 (stack = category, text)
void LOG_Printf(int category, const char* format, ...);  // 0xb7d210
void LOG_Printf(const char* format, ...);                // 0xb7d2b0: category 1

} // namespace gpg
