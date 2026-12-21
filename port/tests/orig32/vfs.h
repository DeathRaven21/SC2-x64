#pragma once
#include "disk.h"
#include <cstddef>
#include <io.h>
#include <vector>

namespace vfs32 {
using namespace disk32;
using Mapping = std::pair<std::string,std::string>;
using Paths = std::vector<Mapping>;
using Names = std::vector<std::string>;
struct Info { U flags,size; uint64_t time; };
struct Mapping32 { Text path,prefix; };
struct Entry32 { Text physical,prefix; U archive; };
static_assert(sizeof(Mapping32)==0x38 && sizeof(Entry32)==0x3c);

using WatchFunction = void (*)(const char*);
static WatchFunction watch;
static bool __stdcall AddWatch(U object,const char* path) {
    if (object!=1 || !watch) std::abort();
    watch(path);
    return true;
}
static void Prepare(WatchFunction receiver) {
    disk32::Setup();
    static_assert(offsetof(_wfinddata64i32_t,name)==36);
    HookJump(0xf00578,reinterpret_cast<void*>(&_wfindfirst64i32));
    HookJump(0xf006a8,reinterpret_cast<void*>(&_wfindnext64i32));
    HookJump(0xf007d7,reinterpret_cast<void*>(&_findclose));
    SetImport(0x10c554c,reinterpret_cast<void*>(GetFileAttributesExW));
    SetImport(0x10c5524,reinterpret_cast<void*>(DosDateTimeToFileTime));
    static const char* argv[]{"vfs","/EnableDiskWatch"};
    Word(0x16875a0) = receiver ? 2 : 1;
    Word(0x16875a4) = P(argv);
    Word(0x18ca490) = 1;
    watch = receiver;
    HookJump(0x47f230,reinterpret_cast<void*>(&AddWatch));
}

struct Vfs {
    U self=0;
    Vfs(const Paths& paths,const char* base) { Reset(paths,base); }
    ~Vfs() { Call(0x470e80,{disk,0,0}); }
    Vfs(const Vfs&)=delete;

    void Reset(const Paths& paths,const char* root) {
        std::vector<Mapping32> input(paths.size());
        for (size_t i=0;i<paths.size();++i) {
            stats32::Init(input[i].path,paths[i].first.c_str());
            stats32::Init(input[i].prefix,paths[i].second.c_str());
        }
        auto end=input.empty() ? nullptr : input.data()+input.size();
        stats32::Vector<Mapping32> pairs{0,input.empty()?nullptr:input.data(),end,end};
        Text base{};
        Call(0x476280,{},{P(&base),P(root)});
        if (self) Call(Slot(self,1),{0,self},{P(&pairs),P(&base)});
        else {
            self=Call(0x485120,{},{P(&pairs),P(&base)});
            if (!self || Word(self)!=0x13416a8) std::abort();
            Call(0x470e80,{disk,0,self});
        }
        stats32::Take(base);
        for (auto& pair:input) {
            stats32::Take(pair.path);
            stats32::Take(pair.prefix);
        }
    }
    void Add(const char* path,const char* mount,bool directory,const char* alias="") {
        Text prefix{};
        stats32::Init(prefix,mount);
        Call(Slot(self,2),{0,self},{P(path),P(&prefix),U(directory),P(alias)});
        stats32::Take(prefix);
    }
    void Describe() {
        auto& paths=*reinterpret_cast<stats32::Vector<Entry32>*>(self+4);
        for (auto i=paths.begin;i!=paths.end;++i)
            std::printf("M[%s|%s|%u]",i->physical.c_str(),i->prefix.c_str(),unsigned(i->archive!=0));
    }
    std::string Resolve(const char* path,Info* info) {
        Text out{};
        Call(Slot(self,3),{0,self},{P(&out),P(path),P(info)});
        return stats32::Take(out);
    }
    std::string Virtual(const char* path) {
        Text out{};
        Call(Slot(self,4),{0,self},{P(&out),P(path)});
        return stats32::Take(out);
    }
    bool GetInfo(const char* path,Info* info) {
        return Call(Slot(self,5),{0,self},{P(path),P(info)})&255;
    }
    Names List(const char* root,const char* mask,bool recurse) {
        stats32::Vector<Text> out{};
        if (mask) Call(Slot(self,6),{0,self},{P(root),P(mask),U(recurse),P(&out)});
        else Call(Slot(self,7),{0,self},{P(root),P(&out)});
        Names result;
        for (auto p=out.begin;p!=out.end;++p) result.push_back(stats32::Take(*p));
        std::free(out.begin);
        return result;
    }
    auto Read(const char* path) { return Buffer(path); }
};
} // namespace vfs32
