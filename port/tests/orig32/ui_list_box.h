#pragma once
#include "statvalues.h"
#include "../listbox_fixture.h"

namespace listbox {
extern "C" __attribute__((used)) inline U __cdecl ListBoxWidth(const char* text) {
    return floats::Bits(Width(text));
}
[[maybe_unused]] static __attribute__((naked)) void Measure() {
    asm volatile("pushl 4(%esp); call _ListBoxWidth;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
struct Raw {
    U data[0x108/4]{},font[14]{},methods[18]{};
    U Id() { return P(data); }
    U Vector() { return P(data+48); }
    Raw() {
        methods[17]=0xb1d5c0;
        data[0]=P(methods);
    }
    Raw(const Raw&)=delete;
    Raw& operator=(const Raw&)=delete;
    ~Raw() { Call(0x40f410,{0,0,0,0,Vector()}); }
    void Metrics(float height,float leading) {
        font[5]=floats::Bits(height);
        font[9]=floats::Bits(leading);
        data[47]=P(font);
    }
};
} // namespace listbox