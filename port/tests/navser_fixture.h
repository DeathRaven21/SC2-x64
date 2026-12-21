#pragma once
#include "cmdmoveser_fixture.h"
#include "navcontrol_fixture.h"

namespace navser {
using namespace cmdmoveser;
using navcontrol::Bits;
using navcontrol::Log;
struct Case : navcontrol::Frame {
    bool live,tracked,active,direct;
    U sync,cell;
    explicit Case(U i):Frame(i) {
        air=i&1;group=false;queued=false;
        live=i&2;tracked=i&4;active=i&8;direct=i&16;
        status=i%3;
        sync=i%7?Next():~0u;cell=i%5?Next():~0u;
    }
    std::string Init() const {
        return "current={n="+std::to_string(index)+"} current.self=current";
    }
    const char* Name() const {
        return "__serialize_name_for_object={[current._c_object]='holder'} "
               "__serialize_object_for_name={holder=current._c_object}";
    }
    const char* Verify() const {
        return "assert(copy.n==current.n and copy.self==copy and copy._c_object==current._c_object "
               "and not IsDestroyed(copy))";
    }
};
} // namespace navser
