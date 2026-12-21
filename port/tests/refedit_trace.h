#pragma once
#include <cstdio>
#include <cstdlib>

namespace reftest {
inline void Check(bool b) { if (!b) std::abort(); }

struct Trace {
    unsigned count=0;
    static void Wide(const wchar_t* p) {
        while (*p) std::printf("%04x",unsigned(*p++));
    }
    static void Window(int id,const char* title,int x,int y,int width,int height,
                       int style,const wchar_t* name) {
        std::printf("w%d[%s]%d,%d,%d,%d,%x:",id,title,x,y,width,height,unsigned(style));
        Wide(name);
    }
    static void Column(const wchar_t* name,int image,int selected,int width,int show,int main,int align) {
        std::printf("c%d,%d,%d,%d,%d,%d:",image,selected,width,show,main,align);
        Wide(name);
    }
    unsigned Item(unsigned parent,const char* text) {
        std::printf("a%u[%s]",parent,text);
        return ++count;
    }
    static void Data(unsigned id,bool editable,const char* text,bool populated) {
        std::printf("d%u%d[%s]%d",id,int(editable),text,int(populated));
    }
    static void Layout(int dir,int prop,int flags,int border) {
        std::printf("l%d,%d,%x,%d",dir,prop,flags,border);
    }
    static void TextAt(unsigned item,int col,const char* s) { std::printf("t%u,%d[%s]",item,col,s); }
    static void Children(unsigned item,bool value) { std::printf("h%u,%d",item,int(value)); }
    static void ExpandItem(unsigned item) { std::printf("x%u",item); }
    static void Edit(unsigned item,int col) { std::printf("e%u,%d",item,col); }
    static void Lookup(unsigned item) { std::printf("g%u",item); }
    static void Visible(bool shown) { std::printf("v%d",int(shown)); }
    static void Finish() { std::printf("z"); }
    static void Destroy() { std::printf("!"); }
};
} // namespace reftest
