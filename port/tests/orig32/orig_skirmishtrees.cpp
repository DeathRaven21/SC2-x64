#include "custom_ai_options.h"
#include "vector_length.h"
#include "../skirmishtrees_fixture.h"

namespace skirmishtrees {
using bvser32::Word;
using customaioptions::Tree;
using stats32::Text;
static auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    U slots[3]{},levels[3]{},names[3]{};
    Tree flags{P(slots),0xc82430,0xc83700,0xc84990,0xc849f0,0xc84b90,0xc84b70};
    Original() {
        Check(Call(0xc81b00,{},{flags.object})==flags.object);
        Check(Call(0xc0b190,{},{P(levels)})==P(levels));
        Check(Call(0x967f10,{0,0,0,0,P(names)})==P(names));
    }
    ~Original() {
        Call(0xc81bd0,{flags.object});
        Check(!flags.End() && !flags.Size());
    }
    void Set(int key,bool set) {
        U p=Call(0xc81b60,{flags.object,P(&key)});
        Flag(key,Byte(p)!=0);
        Byte(p)=set;
    }
    void AddLevel(int key,float value) {
        U p=Call(0xc0b1f0,{P(levels),0,0,0,0,P(&key)});
        std::memcpy(reinterpret_cast<void*>(p),&value,4);
    }
    void AddName(const std::string& name,bool set) {
        Text input{};
        stats32::Init(input,name.c_str());
        Byte(Call(0x936730,{0,P(&input)},{P(names)}))=set;
        Call(0x4034a0,{0,P(&input)});
    }
    U Size() const { return flags.Size(); }
    void Insert(U pos,int key,bool set) {
        U pair[]{U(key),U(set)};
        U node=flags.Insert(pos,P(pair));
        Flag(int(Word(node+12)),Byte(node+16)!=0);
    }
    void Erase(U first,U last) {
        U at=flags.Erase(first,last);
        std::printf(" next%d",at==flags.End()?99:int(Word(at+12)));
    }
    void Dump() const {
        std::printf(" slots%u",Size());
        U at=~0u;
        Call(0xc83d10,{P(&at)});
        Check(!at);
        Call(0xc83d00,{P(&at),flags.Begin()});
        flags.Each([&](U p) {
            Check(at==p);
            Flag(int(Word(p+12)),Byte(p+16)!=0);
            at=flags.Step(at,flags.next);
        });
        Check(at==flags.End());
    }
    void Walk(U node,U end,bool strings) const {
        if (node==end) return;
        Walk(Word(node),end,strings);
        if (strings) Name(reinterpret_cast<Text*>(node+12)->c_str(),Byte(node+40)!=0);
        else {
            float value;
            std::memcpy(&value,reinterpret_cast<void*>(node+16),4);
            Level(int(Word(node+12)),value);
        }
        Walk(Word(node+8),end,strings);
    }
    void Copies(U i) {
        U snapshot[3]{},storage[7]{};
        U pair=P(storage)+(i%2?12:0);
        Word(pair)=i;
        Check(Call(0xc81c30,{},{P(snapshot),P(levels)})==P(snapshot));
        Check(Call(0xc82900,{},{pair+4,P(names)})==pair+4);
        Call(0xc079f0,{},{P(levels)});
        Call(0x95f720,{P(names)});
        std::printf(" levels%u",snapshot[2]);
        Walk(Word(snapshot[1]+4),snapshot[1],false);
        std::printf(" names%d/%u",int(Word(pair)),Word(pair+12));
        U end=Word(pair+8);
        Walk(Word(end+4),end,true);
        Call(0xc079f0,{},{P(snapshot)});
        Call(i%2?0xc850f0:0xc81da0,{},{P(storage)});
        Check(!Word(pair+8) && !Word(pair+12));
    }
};
} // namespace skirmishtrees

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    // The neighboring folded accessors have callers using pairs of
    // doubles at 0xdae220. They do not perform a tree traversal.
    double pair[]={-1.25,4.25};
    skirmishtrees::Check(Call(0xc84d30,{0,P(pair)})==P(pair));
    skirmishtrees::Check(Call(0xc84d40,{0,P(pair)})==P(pair+1));
    customaioptions::MapCleanup(0xc81c30,0xc81ca6,0xc0b970);
    customaioptions::MapCleanup(0xc83a20,0xc83ab7,0xc0dbd0);
    customaioptions::MapCleanup(0xc846e0,0xc84767);
    customaioptions::MapCleanup(0xc84780,0xc847f8);
    int result=skirmishtrees::Run<skirmishtrees::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    unsigned full[]{0,0,0x1ffffffeu};
    Call(0xc837f0,{0,0,0,0,0,P(full)},{0,1,0});
    skirmishtrees::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}
