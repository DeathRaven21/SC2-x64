#include "frontend_scene.h"
#include "gsm_game.h"
#include "../browsersort_fixture.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace browsersort {
using frontend32::Word;
using frontend32::Byte;
constexpr U owner=0x18f6158;
constexpr U stride=0x1d0;
static std::string image;
static U __cdecl Exit(U fn) { Check(fn==0x10c0850 || fn==0x10c07f0 || fn==0x10c0820);return 0; }
static std::int64_t __cdecl Ticks() { return 0; }
static void __stdcall Image(const char* name) { image=name; }
static void Assign(U field,const char* text) { Call(0x405770,{0,field},{P(text),U(std::strlen(text))}); }
struct Entry {
    std::int64_t ticks=0;
    gsmgame::Record game;
    U flags[2]{};
    std::uint64_t id=0;
};
static_assert(sizeof(Entry)==stride);
struct Original {
    U list[4]{};
    frontend32::Control arrows[4];
    Original() {
        std::memset(reinterpret_cast<void*>(owner),0,0x2d4);
        Call(0x10931e0);
        Word(owner+0x58)=Tab();
        Word(owner+0x294)=Previous();
        Call(0xc4fb70,{0,Column()});
        Check(Word(owner+0x294)==Column() && Word(owner+0x298)==Previous());
        image.clear();
        for (U i=0;i<4;++i) {
            Byte(owner+0x290+i)=Up(i);
            arrows[i].Flag(0x78)=Method()==0;
            Word(owner+0x29c+4*i)=arrows[i].Address();
        }
        for (U i=0;i<5;++i) {
            reftest::Text key;
            key.assign(keys[i],std::strlen(keys[i]));
            U field=Call(0x7632d0,{0,P(&key)},{0x18f6420});
            Assign(field,labels[i]);
        }
    }
    ~Original() {
        if (list[1]!=list[2]) {
            alignas(8) U copy[stride/4]{};
            Call(0xc54f40,{0,list[1]},{P(copy)});
            Call(trial&1?0xc54f90:0xc54930,{},{P(copy)});
        }
        Call(0xc52ad0,{0,0,0,0,P(list)});
        Check(!list[1] && !list[2] && !list[3]);
        Call(0x10c0850);
    }
    void Add(U i) {
        Entry value;
        value.id=i;
        U game=P(&value.game);
        Word(game+0x38)=i;
        Word(game+0x3c)=0;
        Assign(game+0x84,Name(i).c_str());
        Assign(game+0x48,Map(i));
        Assign(game+0xa0,Victory(i));
        Byte(game+0x25)=Players(i);
        Word(game+0x1b0)=Bits(i);
        if (Method()==0) Call(Tab()==1?0xc4e6a0:0xc4e3b0,{0,game});
        else if (Method()==4) {
            U offset=(Seed(i)%(i+1))*stride,out=0;
            Call(0xc53280,{0,0,0,0,0,P(list)},{P(&out),list[1]+offset,P(&value)});
            Check(out==list[1]+offset);
        } else Call(0xc52b30,{P(list)},{P(&value)});
    }
    void Sort() {
        constexpr U compare[]{0xc4ee20,0xc4f210,0xc4f960,0xc4f600};
        if (Method()==0) {
            Call(0xc4fb90,{0,P(list)},{owner});
            U end=Word(Tab()==1?0x18f63e0:0x18f63d4),first=Word(end);
            if (first!=end) {
                alignas(8) U copy[0x1f0/4]{};
                Call(0xc541c0,{},{P(copy)+0x10,first+0x10});
                Check(copy[4]==Word(P(copy)+0x1e0));
                Call(0xc54360,{},{P(copy)});
            }
        }
        else if (Method()==1 || Method()==4) Call(0xc4fd20,{owner,Column(),0,0,P(list)});
        else if (Method()==5) Call(0xc542f0,{compare[Column()]},{list[1],list[2]});
        else Call(0xc54580,{},{list[1],list[2],Method()==2?0u:1u,compare[Column()]});
    }
    void Show() {
        U visible=0;
        for (U i=0;i<4;++i) if (arrows[i].Flag(0x78)) visible|=1u<<i;
        U first=0,last=0;
        Call(0xc52b10,{P(&first),P(list)});
        Call(0xc52b20,{P(&last),P(list)});
        Check(first==list[1] && last==list[2]);
        View(visible,image,(last-first)/stride,(list[3]-first)/stride);
        for (U p=first;p!=last;p+=stride) {
            U game=p+8;
            Check(Word(p+0x1c8)==Word(game+0x38));
            auto text=[&](U n) { return reinterpret_cast<stats32::Text*>(game+n)->c_str(); };
            Item(Word(p+0x1c8),text(0x84),text(0x48),text(0xa0),Byte(game+0x25),Word(game+0x1b0));
        }
    }
    void Shift() {
        U result=0;
        Call(0xc559e0,{0,0,0,0,P(&result)},{list[1],list[2]-stride,list[2]});
        Check(result==list[1]+stride);
    }
};
// These catch-all descriptors carry a zero flag in this translation unit.
static void Cleanup(U operation,std::initializer_list<U> handlers) {
    U thunk=Word(operation+6),info=Word(thunk+1);
    Check(Byte(thunk)==0xb8 && Word(info)==0x19930522 && Word(info+12)==handlers.size());
    U block=Word(info+16);
    for (U handler:handlers) {
        U entry=Word(block+16);
        Check(Word(block+12)==1 && !Word(entry) && !Word(entry+4) && !Word(entry+8));
        Check(Word(entry+12)==handler);
        bool found=false;
        for (U pc=handler;pc<handler+96;++pc)
            if (Byte(pc)==0xe8 && pc+5+Word(pc+1)==0xf0dc2a) found=true;
        Check(found);
        block+=20;
    }
}
void Setup() {
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xb17f00,reinterpret_cast<void*>(Image));
    HookJump(0xefdfec,reinterpret_cast<void*>(Exit));
    Cleanup(0xc535f0,{0xc53669});
    Cleanup(0xc53fd0,{0xc54060});
    Cleanup(0xc537a0,{0xc53939,0xc53a46});
    Cleanup(0xc546e0,{0xc5475d});
    Cleanup(0xc55a20,{0xc55a9b});
    Check(!std::strcmp(reinterpret_cast<const char*>(Word(0xc53b0b)),"vector<T> too long"));
    Check(Word(0xc53b44)==0x1443214 && 0xc53b52+Word(0xc53b4e)==0xf0dc2a);
    Call(0x10931a0);
    Call(0x10931c0);
}
} // namespace browsersort
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    browsersort::Setup();
    int result=browsersort::Run<browsersort::Original>(argc,argv);
    Call(0x10c0820);
    Call(0x10c07f0);
    return result;
}