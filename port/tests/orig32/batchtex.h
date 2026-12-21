#pragma once
#include "orig32.h"

namespace batch32 {
using U = uint32_t;
struct Control { U table, strong, weak; };
template<class T> struct Shared { T* ptr; Control* control; };
struct Data { U width, height, proxy; unsigned char *first, *last, *end; };
struct Node { Node *prev, *next; };
struct Raw {
    U table;
    Node link;
    U width, height, border;
    Shared<void> sheet;
    Shared<Data> data;
};
static_assert(sizeof(Raw) == 0x28 && sizeof(Data) == 0x18);
} // namespace batch32
