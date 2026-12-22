#include "custom_ai_options.h"
#include "vector_length.h"
#include "../exclusionmessages_fixture.h"

namespace exclusionmessages {
using bvser32::Word;
struct Original {
    U raw[3]{},variant;
    customaioptions::Tree lines{P(raw),0,0xc6cd30,0xc6d3b0,0xc6d410,0xc6d570,0xc6d550};
    explicit Original(U i) : variant(i%2) {
        Check(Call(0xc6c7b0,{},{P(raw)})==P(raw));
    }
    ~Original() {
        if (variant) Call(0xc6c810,{P(raw)});
        else Call(0xc6c3b0,{},{P(raw)});
        Check(!lines.End() && !lines.Size());
    }
    U Size() const { return lines.Size(); }
    const char* Text(U node) const {
        if (node==lines.End()) return nullptr;
        auto* ptr=reinterpret_cast<const char*>(Word(node+12));
        return ptr?ptr:"";
    }
    bool Add(const char* key) {
        U input=P(key),result[2]{};
        Check(Call(0xc6c870,{},{P(raw),P(result),P(&input)})==P(result));
        Check(!std::strcmp(Text(result[0]),key?key:""));
        if (key && *key) Check(Word(result[0]+12)!=input);
        return result[1]&255;
    }
    void Dump() { lines.Each([&](U node){ Item(Text(node)); }); }
    void EraseOne(U pos) {
        U next=0;
        Check(Call(0xc6cfd0,{},{P(raw),P(&next),lines.At(pos)})==P(&next));
        Next(Text(next));
    }
    void Erase(U first,U last) { Next(Text(lines.Erase(first,last))); }
};
} // namespace exclusionmessages

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc6ced0,0xc6cf46);
    customaioptions::MapCleanup(0xc6d2e0,0xc6d367);
    unsigned node[5]{};
    node[3]=Call(0xefe00e,{},{24});
    exclusionmessages::Check(Call(0xc6d660,{},{P(node)})==P(node));
    auto result=exclusionmessages::Run<exclusionmessages::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    unsigned full[]{0,0,0x3ffffffe};
    Call(0xc6ca80,{0,0,0,0,0,P(full)},{0,1,0});
    exclusionmessages::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}
