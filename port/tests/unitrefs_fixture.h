#pragma once
#include "entityser_fixture.h"
namespace unitrefs {
using entityser::U;
using entityser::Check;
struct Data {
    U i;
    U Count() const { return i*13%29; }
    U Index(U n) const { return (i+7*n)%5; }
    U Player() const { return i%3; }
};
} // namespace unitrefs
