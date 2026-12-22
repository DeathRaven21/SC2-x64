#include "mauiframe_native.h"
#include <exception>

int main(int argc,char** argv) {
    using namespace mauitest;
    FrameRoot host;
    host.Run(frameSetup);
    host.Run("unowned={}");
    CMauiFrame frame(host.Global("unowned"));
    const unsigned n=argc>1?std::atoi(argv[1]):256;
    for (unsigned i=0;i<n;++i) {
        std::exception_ptr saved;
        try { frame.OnFrame(float(i));Check(false); }
        catch (const std::bad_weak_ptr& e) {
            Check(!std::strcmp(e.what(),"tr1::bad_weak_ptr"));
            saved=std::current_exception();
        }
        auto copy=saved;
        saved={};
        try { std::rethrow_exception(copy); }
        catch (const std::bad_weak_ptr& e) { std::puts(e.what()); }
    }
}
