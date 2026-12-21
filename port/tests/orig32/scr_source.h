#pragma once
#include "scr_file.h"
#include "../scr_source_fixture.h"

namespace tabs32 {
using namespace scrfile32;
inline std::vector<U> pages;
inline U __thiscall Create(U self,U,int id,Point* point,Size* size,U style,String* name) {
    scrtabs::Create(id,point->x,point->y,size->width,size->height,style,name->text);
    W(self+0x144)=~0u;
    return self;
}
inline U __stdcall File(U self,U) {
    std::memset(reinterpret_cast<void*>(self),0,sizeof(List));
    W(self)=0x13480dc;
    W(self+0x170)=15;
    return self;
}
inline void __thiscall DestroyFile(U) { scrtabs::Release(); }
inline U __thiscall DeleteFile(U self) { Call(0x4f6870,{0,self},{1});return 1; }
inline void __thiscall DestroyBook(U) {
    for (U p:pages) DeleteFile(p);
    pages.clear();
    std::putchar('B');
}
inline U __thiscall Add(U self,U page,String* title,U select,int image) {
    pages.push_back(page);
    scrtabs::Add(title->text,select!=0,image);
    W(self+0x144)=U(scrtabs::active);
    return 1;
}
inline int __thiscall Select(U self,int index) {
    int old=scrtabs::active;
    scrtabs::Select(index);
    W(self+0x144)=U(scrtabs::active);
    return old;
}
inline U __thiscall Remove(U self,int index) {
    scrtabs::Remove(index);
    DeleteFile(pages.at(index));
    pages.erase(pages.begin()+index);
    W(self+0x144)=U(scrtabs::active);
    return 1;
}
inline void __thiscall Count(U self,int n) {
    W(self+4)=~0u;
    scrtabs::Count(n);
}
inline int __thiscall Next(U self,int,int,int) { return int(W(self+4)); }
inline void __thiscall Pick(U self,int row,int state,int mask) {
    W(self+4)=U(row);
    scrtabs::Pick(row,state,mask);
}
inline void __thiscall Visible(U,int row) { scrtabs::Visible(row); }
inline void __thiscall Refresh(U,int row) { scrtabs::Refresh(row); }
inline void PrepareSource() {
    PrepareFile();
    bytes=scrtabs::content;
    HookJump(0xd07640,Fn(Create));
    HookJump(0x4f60e0,Fn(File));
    HookJump(0xd05600,Fn(DestroyFile));
    HookJump(0xd07c30,Fn(DestroyBook));
    Set(0x1348304+0x250,Fn(Add));
    Set(0x1348304+0x258,Fn(Select));
    Set(0x1348304+0x244,Fn(Remove));
    Set(0x13480dc+0x2c,Fn(DeleteFile));
    HookJump(0xd037e0,Fn(Count));
    HookJump(0xd02d50,Fn(Next));
    HookJump(0xd04a40,Fn(Pick));
    HookJump(0xd031b0,Fn(Visible));
    HookJump(0xd03800,Fn(Refresh));
}
struct Source {
    U book[0x158/4]{};
    Source() { Call(0x4f7600,{},{P(book),0x881}); }
    ~Source() { Call(0x4f7720,{0,P(book)}); }
    U Self() const { return P(book); }
    U Size() const { return (book[0x150/4]-book[0x14c/4])/4; }
    std::string Name() const {
        Text result{};
        Call(0x4f7ae0,{0,0,0,0,P(&result),Self()});
        return stats32::Take(result);
    }
};
} // namespace tabs32
