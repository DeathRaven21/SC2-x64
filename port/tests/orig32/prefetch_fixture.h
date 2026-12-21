#pragma once
#include "bvser.h"
#include "ref_view.h"
#include "../prefetch_trace.h"

namespace prefetchtest {
using bvser32::U;
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;

struct Record {
    reftest::Text name;
    U type;
};
struct Entry {
    Record* record;
    U loaded[2],preloaded[2];
    unsigned id;
};
struct Counter {
    U* vtable;
    int strong,weak;
    Entry* entry;
    static void __thiscall Dispose(Counter* self) {
        Release(self->entry->id);
        delete self->entry->record;
        delete self->entry;
        self->entry=nullptr;
    }
    static void __thiscall Destroy(Counter* self) { Check(!self->entry); delete self; }
};
struct Handle { Entry* entry; Counter* owner; };
struct Handles { U proxy; Handle *begin,*end,*capacity; };
static_assert(sizeof(Handle)==8 && sizeof(Handles)==16 && sizeof(Record)==0x20);

extern "C" __attribute__((used)) Handle* __cdecl PrefetchStub(Handle* out,const char* name,U type) {
    static U slots[]={0,P(reinterpret_cast<void*>(Counter::Dispose)),P(reinterpret_cast<void*>(Counter::Destroy))};
    const char* resource=reinterpret_cast<const char*>(Call(Slot(type,3),{0,type}));
    auto serial=Request(resource,name);
    *out={};
    if (serial) {
        auto* record=new Record;
        record->name.assign(name,std::strlen(name));
        record->type=type;
        out->entry=new Entry{record,{},{},serial};
        out->owner=new Counter{slots,1,1,out->entry};
    }
    return out;
}
static __attribute__((naked)) void RequestView() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %esi\n\t"
                 "call _PrefetchStub\n\taddl $12,%esp\n\tret");
}
inline void Register() {
    bvser32::Redirect();
    HookJump(0x4d8710,reinterpret_cast<void*>(RequestView));
    Call(0x441eb0);
    Call(0x441fe0);
    Call(0x442d40);
    Call(0x44d660);
    Call(0x1063d90);
    Call(0x1063de0);
    Call(0x1063f80);
    Call(0x10654f0);
}
} // namespace prefetchtest
