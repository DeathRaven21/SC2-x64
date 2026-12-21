#pragma once
#include "client32.h"

namespace local32 {
using clients::U;
// Command driver with the same command-lock and marshaller offsets as a live
// local match. Timestamps and the worker wake event stay inside the test.
struct Driver {
    U memory[0x108/4]{};
    explicit Driver(U marshaller,U event) {
        memory[0]=0x13808a4;
        memory[0x28/4]=marshaller;
        memory[0x48/4]=event;
    }
    U Address() { return P(memory); }
    void Set(U beat,std::int64_t epoch,std::int64_t pending) {
        memory[0x24/4]=beat;
        std::memcpy(memory+0x40/4,&epoch,8);
        std::memcpy(memory+0x60/4,&pending,8);
    }
    std::int64_t Pending() const {
        std::int64_t t;
        std::memcpy(&t,memory+0x60/4,8);
        return t;
    }
};
} // namespace local32
