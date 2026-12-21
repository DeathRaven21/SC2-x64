#include "gpg/Log.h"
#include "streamlog_result.h"
#include <sstream>

struct Capture : std::stringbuf {
    Result& result;
    bool fail;
    Capture(Result& r, bool f) : result(r), fail(f) {}
    int sync() override { ++result.syncs; return fail ? -1 : 0; }
};
struct Output : std::ostream {
    Result& result;
    Output(Capture& buf) : std::ostream(&buf), result(buf.result) {}
    ~Output() override { ++result.deleted; }
};
static Result Render(unsigned category, const std::string& text, const std::vector<std::string>& scopes,
                     unsigned prev, unsigned flags, bool failSync) {
    Result result;
    Capture buf(result, failSync);
    auto* out = new Output(buf);
    {
        gpg::StreamLogTarget target(out, flags);
        result.attached = target.mNode != nullptr;
        target.OnMessage(category, text, scopes, prev);
        result.bad = out->bad();
    }
    result.bytes = buf.str();
    if (!(flags & gpg::StreamLogTarget::OwnStream)) {
        const int during = result.deleted;
        if (!during) delete out;
        result.deleted = during;
    }
    return result;
}
#include "streamlog_script.inc"
int main(int argc, char** argv) { return RunScript(argc > 1 ? atoi(argv[1]) : 10000); }
