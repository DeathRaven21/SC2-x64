#pragma once
#include "bvser.h"
#include "statvalues.h"
#include <cstring>
#include <string>
#include <vector>

namespace sh32 {
using bvser32::Word;
using stats32::Text;
using stats32::Vector;
using U=uint32_t;

struct Define { Text key,value; };
struct Tree { U proxy,head,size; };
struct Node { U left,parent,right; Text key; U data; uint8_t color,nil; };
struct Source {
    Text path,technique;
    Vector<Define> defines;
    U flags;
    uint8_t option,globals;
};
struct Program : Source {
    int variant;
    Text state;
    U render;
    Tree vertexSamplers,pixelSamplers;
};
struct Variant : Source {
    U digest[4];
    U vertexCode,vertex,pixelCode,pixel;
    Tree vertexSamplers,pixelSamplers;
};
struct Library {
    Text file;
    U digest[4];
    Tree files;
    Vector<Program> programs;
    Vector<Variant> variants;
    Tree vertex,pixel;
    Vector<U> entries;
    Tree samplers,renderStates,globals;
    U overrideStates;
};
static_assert(sizeof(Source)==0x50 && sizeof(Variant)==0x88 && sizeof(Program)==0x8c);
static_assert(sizeof(Library)==0xa8 && offsetof(Node,nil)==0x2d);
static Library library;

inline void TreeInit(Tree& tree,U allocator,U nil) {
    U head=Call(allocator);
    *reinterpret_cast<uint8_t*>(head+nil)=1;
    Word(head)=Word(head+4)=Word(head+8)=head;
    tree={0,head,0};
}
inline void Init() {
    library={};
    stats32::Init(library.file,"");
    TreeInit(library.files,0x46bdf0,0x39);
    TreeInit(library.vertex,0x46c170,0x2d);
    TreeInit(library.pixel,0x46c170,0x2d);
    TreeInit(library.samplers,0x46c540,0x2d);
    TreeInit(library.renderStates,0x46c540,0x2d);
    TreeInit(library.globals,0x46c5e0,0x55);
}
inline void Finish() { Call(0x460510,{},{P(&library)}); }

template<class T> inline Vector<T> View(std::vector<T>& v) {
    auto* end=v.empty()?v.data():v.data()+v.size();
    return {0,v.data(),end,end};
}
struct Temp {
    Text text{};
    explicit Temp(const std::string& name) { stats32::Init(text,name.c_str()); }
    ~Temp() { stats32::Take(text); }
    U Get() { return P(&text); }
};
struct Pairs {
    std::vector<Define> data;
    Vector<Define> view;
    explicit Pairs(const std::vector<std::pair<std::string,std::string>>& defs) : data(defs.size()) {
        for (U i=0;i<data.size();++i) {
            stats32::Init(data[i].key,defs[i].first.c_str());
            stats32::Init(data[i].value,defs[i].second.c_str());
        }
        view=View(data);
    }
    ~Pairs() { for (auto& d:data) { stats32::Take(d.key); stats32::Take(d.value); } }
};
inline int GetProgram(const std::string& path,const std::string& tech,
                      const std::vector<std::pair<std::string,std::string>>& defs,
                      const std::string& state,U flags,bool opt,bool globals) {
    Temp file(path),name(tech),key(state);
    Pairs pairs(defs);
    return int(Call(0x460900,{},{P(&library),file.Get(),name.Get(),P(&pairs.view),
                                key.Get(),flags,opt,globals}));
}
inline void SetProgram(int id) { Call(0x4612a0,{},{P(&library),U(id)}); }
inline void Recompile() { Call(0x4611b0,{0,0,0,0,0,P(&library)}); }
} // namespace sh32
