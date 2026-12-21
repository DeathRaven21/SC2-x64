#include "ConsoleOutput.h"
#include "ThreadDispatch.h"
#include "gpg/Str.h"
#include <cstdarg>
#include <utility>
#include <vector>

namespace Moho {

static gpg::DListNode handlers; // 0x1527854

void AddConsoleOutputHandler(IConOutputHandler& handler) { // 0x420a50
    handler.MoveToTailOf(&handlers);
}
void RemoveConsoleOutputHandler(IConOutputHandler& handler) { // 0x420a90
    handler.Unlink();
}

static void Deliver(const std::string& text) { // 0x420ab0
    // Output callbacks can remove themselves or other script receivers.
    // Avoid dereferencing a removed node when walking to its successor.
    std::vector<gpg::DListNode*> targets;
    for (auto* n=handlers.mNext;n!=&handlers;n=n->mNext) targets.push_back(n);
    for (auto* target:targets) {
        for (auto* n=handlers.mNext;n!=&handlers;n=n->mNext) {
            if (n==target) {
                static_cast<IConOutputHandler*>(n)->Output(text.c_str());
                break;
            }
        }
    }
}

void ConsolePrint(const char* format,...) { // 0x420b30
    if (!format) return;
    va_list args;
    va_start(args,format);
    auto text=gpg::STR_VPrintf(format,args);
    va_end(args);
    auto& main=MainThreadDispatcher();
    if (main.IsCurrentThread()) Deliver(text);
    else main.Post([text=std::move(text)] { Deliver(text); });
}

} // namespace Moho
