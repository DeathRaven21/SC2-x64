#pragma once
#include "sti_strings.h"

namespace ambientmap {
using bvser32::Word;
using U=std::uint32_t;

struct Tree {
    U proxy=0,head=0,count=0;
    U Next(U p) const { Call(0xaa0a00,{0,0,P(&p)});return p; }
    U Prev(U p) const { Call(0xaa09a0,{0,0,P(&p)});return p; }
    U At(U n) const {
        U p=Word(head);
        while (n--) p=Next(p);
        return p;
    }
    U Insert(U hint,const std::string& key,const std::string& value,U event=0) {
        reftest::Text tag;
        tag.assign(key.data(),U(key.size()));
        struct Sound {
            U event;
            reftest::Text text;
        } sound{};
        sound.event=event;
        sound.text.assign(value.data(),U(value.size()));
        U pair[15]{},result=0;
        if (Call(0xaa0040,{0,0,0,0,0,P(&sound)},{P(pair),P(&tag)})!=P(pair)) std::abort();
        if (Call(0xa9fb10,{P(this),0,0,0,P(&result)},{hint,P(pair)})!=P(&result)) std::abort();
        Call(0xa9df00,{0,0,0,0,P(pair)});
        return result;
    }
    U Erase(U first,U last) {
        U result=0;
        if (Call(0xaa07b0,{0,0,0,0,P(this),P(&result)},{first,last})!=P(&result)) std::abort();
        return result;
    }
};
} // namespace ambientmap
