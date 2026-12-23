#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <vector>

namespace pageheap {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Out(U v) { std::printf(" %u",v); }
inline void* base=nullptr;
inline U Offset(void* p) { return p?U(std::uintptr_t(p)-std::uintptr_t(base)):~U(0); }
inline U events=0,signature=0;
inline void Note(bool releasing,U n,void* p) {
    ++events;
    signature=signature*7919u+U(releasing);
    signature=signature*7919u+n;
    signature=signature*7919u+Offset(p);
}
inline void ShowEvents() { Out(events);Out(signature); }

template<class Heap> int Cases(int argc,char** argv) {
    Heap h;
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (int code:{0,8,1455,-1,2147483647}) {
        wchar_t text[256]{};
        int length=h.Format(text,code);
        Check(length>0 && length<256 && unsigned(length)==std::wcslen(text));
        Out(length);
        for (int i=0;i<length;++i) Out(text[i]);
    }
    for (U i=0;i<320;++i) {
        U bytes=i<45?i:i<88?(i-44)*64:i<96?i*179:16384+i;
        U c=h.Index(bytes);
        Out(c);Out(h.Bin(i));
        if (c<44) Out(h.BlockSize(c));
    }
    for (U i=0;i<44;++i) {
        U sz=h.BlockSize(i);
        Out(h.Index(sz-1));Out(h.Index(sz));Out(h.Index(sz+1));
    }
    h.Stats();std::puts("");
    base=h.Allocate(0);
    Check(base!=nullptr);
    Out(std::uintptr_t(base)%4096);Out(h.Size(base));h.Free(base);
    h.Observe();
    auto show=[&](void* p) {
        Check(p);Out(Offset(p));auto size=h.Size(p);Out(size);
        Out(h.Size(static_cast<char*>(p)+1));
        return size;
    };
    auto finish=[&] { ShowEvents();h.Stats();std::puts(""); };
    for (U i=0;i<44;++i) {
        U size=h.BlockSize(i);
        void* p=h.Allocate(size);Check(show(p)==size);std::memset(p,0xee,size);h.Free(p);
        for (U j=0;j<2;++j) {
            p=h.Zero(size/4,4,j);Check(show(p)==size);
            for (U k=0;k<size;++k) Check(!static_cast<unsigned char*>(p)[k]);
            std::memset(p,0x53,size);
            void* q=h.Resize(p,size/2+1);Check(q==p);
            Check(h.InPlace(q,size)==p && h.InPlace(q,size+1)==nullptr);
            q=h.Resize(p,size/2);show(q);Check(q!=p);
            for (U k=0;k<size/2;++k) Check(static_cast<unsigned char*>(q)[k]==0x53);
            auto* r=h.ResizeArray(q,size/2+1,2);show(r);
            for (U k=0;k<size/2;++k) Check(static_cast<unsigned char*>(r)[k]==0x53);
            Check(!h.Resize(r,0));
        }
        finish();
    }
    Check(!h.InPlace(h.InPlace(nullptr,53),0));
    h.Free(h.Resize(nullptr,52));h.Free(nullptr);finish();
    // Force a second provision and exercise sorted runs above 255 pages.
    std::vector<void*> huge;
    for (auto bytes:{4u,7u,5u,3u,11u,9u,13u,12u}) {
        void* p=h.Allocate(bytes*1024*1024+123);show(p);huge.push_back(p);
    }
    finish();
    for (unsigned i:{0u,2u,4u,6u}) h.Free(huge[i]);
    finish();
    for (unsigned i:{4u,6u,2u,0u}) { huge[i]=h.Allocate((i+2)*1024*1024);show(huge[i]); }
    finish();
    for (unsigned i:{3u,1u,7u,5u,4u,6u,2u,0u}) h.Free(huge[i]);
    finish();
    // Span descriptor rollover and the cache's partial-return path.
    std::vector<void*> busy;
    for (U i=0;i<360;++i) {
        auto p=h.Allocate(20000+i*151);show(p);busy.push_back(p);
    }
    finish();
    for (U k=0;k<3;++k) for (U i=k;i<busy.size();i+=3) h.Free(busy[i]);
    finish();
    struct Record { void* p;U capacity,tag; };
    std::array<Record,96> slots{};
    U seed=0xbbb770;
    auto next=[&] { seed=seed*1664525u+1013904223;return seed>>8; };
    for (U i=0;i<n;++i) {
        Out(i);
        auto& s=slots[next()%slots.size()];
        U bytes=i%5 ? next()%16386:next()%360000;
        if (s.p) {
            auto old=s.capacity;
            Check(static_cast<U*>(s.p)[0]==s.tag);
            if (i%3==0) { h.Free(s.p);s={};finish();continue; }
            s.p=h.Resize(s.p,std::max(4u,bytes));s.capacity=show(s.p);
            Check(old>=4 && static_cast<U*>(s.p)[0]==s.tag);
        } else {
            s.p=h.Allocate(bytes);s.capacity=show(s.p);
        }
        s.tag=next();static_cast<U*>(s.p)[0]=s.tag;
        finish();
    }
    for (auto& s:slots) if (s.p) h.Free(s.p);
    finish();
    h.Detach();finish();
    for (U i=0;i<44;++i) {
        void* p=h.Allocate(h.BlockSize(i));show(p);h.Free(p);finish();
    }
    return 0;
}
} // namespace pageheap
