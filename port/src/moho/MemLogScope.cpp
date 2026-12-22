// See MemLogScope.h.
#include "MemLogScope.h"
#include "gpg/Str.h"
#include "gpg/Log.h"
#include <cstring>
#include <mutex>

namespace Moho {

namespace {
// Both rule preload workers enter memory log scopes. Only the indentation
// update is shared. Do not hold this across the load or a log callback.
std::mutex indentMutex;
}

std::string gLogIndent;
int gLogIndentDepth = 0;
int gLogIndentWidth = 4;

// 0x406120: empty string, depth 0, width 4.
std::string* LogIndentInit() {
    std::lock_guard lock(indentMutex);
    gLogIndent.assign(static_cast<size_t>(0), ' ');
    gLogIndentDepth = 0;
    gLogIndentWidth = 4;
    return &gLogIndent;
}

// 0x406170: one level deeper; the indent string becomes width * depth spaces.
std::string* LogIndentPush() {
    std::lock_guard lock(indentMutex);
    ++gLogIndentDepth;
    std::string spaces;
    spaces.assign(static_cast<size_t>(gLogIndentWidth * gLogIndentDepth), ' ');
    gLogIndent.assign(spaces, 0, std::string::npos);
    return &gLogIndent;
}

// 0x406210: one level back.
std::string* LogIndentPop() {
    std::lock_guard lock(indentMutex);
    --gLogIndentDepth;
    std::string spaces;
    spaces.assign(static_cast<size_t>(gLogIndentWidth * gLogIndentDepth), ' ');
    gLogIndent.assign(spaces, 0, std::string::npos);
    return &gLogIndent;
}

// 0x4062e0 (stack = this, &format): keeps the format, category 0, indents the log.
MemLogScope::MemLogScope(const std::string& format) : mFormat(format, 0, std::string::npos), mLogCategory(0) {
    memset(mStats, 0, sizeof mStats);          // [the original leaves these 0x34 bytes untouched, see the header]
    LogIndentPush();
}

// 0x406340 (stack = this): un-indents, takes a fresh (all zero) statistics block, formats the difference of the
// field at +0x1c of the block with the stored format and writes the line to the log buffer if there is one.
MemLogScope::~MemLogScope() {
    LogIndentPop();
    int now[13];
    memset(now, 0, sizeof now);
    std::string text = gpg::STR_Printf(mFormat.c_str(), now[7] - mStats[7]);
    int category = mLogCategory;
    gpg::LogBuffer* buffer = gpg::GetLogBuffer();
    if (buffer != nullptr) gpg::LogBufferWrite(buffer, category, text.c_str());
}

} // namespace Moho
