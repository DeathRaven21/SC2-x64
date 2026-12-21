// 0xb7fda0..0xb80220, vtable 0x13a6ad8
#include "gpg/Log.h"
#include <cstring>
#include <ostream>

namespace gpg {

// 0xb7fda0, also inlined in OnMessage.
static void Indent(std::ostream& out, int spaces) {
    for (int n = 0; n < spaces; ++n) out.put(' ');
}

// 0xb7fdd0
StreamLogTarget::StreamLogTarget(std::ostream* stream, unsigned flags)
    : mStream(stream), mOwnsStream((flags & OwnStream) != 0) {
    if (flags & Attach) {
        if (auto* log = GetLogBuffer()) log->AddTarget(this);
    }
}

// 0xb7fe30 / 0xb7fe50. The base destructor handles detachment.
StreamLogTarget::~StreamLogTarget() {
    if (mOwnsStream) delete mStream;
}

// 0xb7fee0. Only the newly opened scopes print. A final LF terminates the last
// line, whereas an empty message still prints its category and one CRLF.
void StreamLogTarget::OnMessage(int category, const std::string& text,
                                const std::vector<std::string>& context, int previousDepth) {
    static constexpr const char* names[] = {"debug", "info", "warning", "error"}; // 0x1574bfc
    if (static_cast<unsigned>(category) >= 4) return; // outside the original table
    auto& out = *mStream;
    int spaces = previousDepth * 4;
    for (size_t i = previousDepth; i < context.size(); ++i) {
        Indent(out, spaces);
        out << context[i] << ":\r\n";
        spaces += 4;
    }
    Indent(out, spaces);
    const char* name = names[category];
    out << name << ": ";
    spaces += static_cast<int>(std::strlen(name)) + 2;
    size_t start = 0;
    for (;;) {
        const auto end = text.find('\n', start);
        if (end == std::string::npos && !start) out << text;
        else out << text.substr(start, end - start);
        out << "\r\n";
        if (end == std::string::npos || end + 1 == text.size()) break;
        start = end + 1;
        Indent(out, spaces);
    }
    if (!out.fail() && out.rdbuf()->pubsync() == -1) out.setstate(std::ios::badbit);
}

} // namespace gpg
