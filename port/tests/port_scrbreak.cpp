#include "../src/moho/ScrBreakpoint.h"
#include "float_fixture.h"

namespace scr {
inline void Print(const std::string&);
struct Frame : Moho::ScrActivation {
    using ScrActivation::ScrActivation;
    void Show() const {
        Print(mSource);
        Print(mName);
        floats::Print(mLine);
    }
};
struct Point : Moho::ScrBreakpoint {
    using ScrBreakpoint::ScrBreakpoint;
    void Show() const {
        floats::Print(unsigned(mEnabled));
        floats::Print(mLine);
        Print(mSource);
        Print(Format());
    }
};
} // namespace scr
#include "scrbreak_script.inc"

int main(int argc,char** argv) { return scr::Run(argc,argv); }
