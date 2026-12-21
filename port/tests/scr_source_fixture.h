#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace scrtabs {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline int active=-1,size=0;
inline std::string content="needle\nb\nc\nneedle\ntext\n";
inline std::string Narrow(const wchar_t* s) {
    std::string result;
    while (*s) result+=char(*s++);
    return result;
}
inline void Create(int id,int x,int y,int width,int height,U flags,const wchar_t* name) {
    std::printf("Book%d:%d,%d,%d,%d,%x,%s",id,x,y,width,height,flags,Narrow(name).c_str());
    active=-1;
    size=0;
}
inline void Add(const wchar_t* title,bool select,int icon) {
    std::printf(" +%s,%d,%d",Narrow(title).c_str(),int(select),icon);
    if (select) active=size;
    ++size;
}
inline void Select(int index) {
    Check(index>=0 && index<size);
    std::printf(" >%d",index);
    active=index;
}
inline void Remove(int index) {
    Check(index>=0 && index<size);
    std::printf(" -%d",index);
    --size;
    if (active>index || active>=size) --active;
}
inline void Count(int n) { std::printf(" n%d",n); }
inline void Pick(int row,int state,int mask) {
    Check(state==6 && mask==6);
    std::printf(" s%d",row);
}
inline void Refresh(int row) { std::printf(" r%d",row); }
inline void Visible(int row) { std::printf(" v%d",row); }
inline void Release() { std::putchar('x'); }
} // namespace scrtabs
