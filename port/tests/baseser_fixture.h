#pragma once
#include "simarmy_fixture.h"
#include <map>

namespace baseser {
using simarmy::U;
using simarmy::Require;
struct Case {
    U i;
    U Mode() const { return i%7; }
    bool Owned() const { return !Mode(); }
    bool Extra() const { return Mode()==6; }
    bool ChangeTail() const { return Mode()==5; }
    bool Brain() const { return i%3!=1; }
    bool Active() const { return i&1; }
    bool Naval() const { return i&2; }
    bool Need() const { return i&16; }
    bool Present(U j) const { return i%19!=0 && (i+3*j)%5!=1; }
    bool Blueprint() const { return i%5!=2; }
    std::string Name() const { return simarmy::Name(i*7)+std::string("\0base",5); }
    int Engineers() const { return int(i%17)-4; }
    int Limit() const { return int(i%5)+1; }
    float Coordinate(U j) const { return float(int(i+j*7)-892)*0.125f; }
    U Slots() const { return i%11; }
    U Resources() const { return (i/2)%8; }
    U Points(U n,U j) const { return i+37*n-12*j; }
    U Built() const { return i*317+8; }
    U Allied() const { return 0xffffffe0u+i; }
    std::map<std::string,int> Counts(bool read) const {
        std::map<std::string,int> values;
        for (U n=0;n<i%6;++n) values[simarmy::Name(n*5)]=int(i)-77*int(n);
        if (ChangeTail()) values["zzz"]=read ? -35:42;
        return values;
    }
    void Alter(FILE* f) const {
        if (!ChangeTail()) return;
        // The last raw pair wins when a diagnostic stream disagrees with
        // the typed count map. This mode has no enclosing end marker.
        int old=0,now=-35;
        long length=std::ftell(f);
        Require(length>4 && !std::fseek(f,length-4,SEEK_SET));
        Require(std::fread(&old,4,1,f)==1 && old==42);
        Require(!std::fseek(f,length-4,SEEK_SET) && std::fwrite(&now,4,1,f)==1);
    }
};
} // namespace baseser