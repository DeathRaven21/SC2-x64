#include "base_archive.h"
#include "strategy_maps.h"
#include "../baseindex_fixture.h"

namespace baseindex {
using namespace strategy32;
struct Original {
    static inline U indexType=0,ptr=0;
    U first=bases::New(),second=bases::New();
    Tree index;
    Original() { index.Init(0x15643d8,0x924100,0x9244e0); }
    ~Original() {
        index.Destroy();
        bases::Destroy(second);
        bases::Destroy(first);
    }
    static void Register() {
        condition32::RegisterTasks();
        strategy::Register();
        bases::Register();
        Call(0x1083fc0);
        Call(0x922960);
        Call(0xb661b0);
        indexType=bptest::Describe(0x15643d8,12);
        ptr=bptest::Describe(0x1564348,4);
        Require(indexType==0x193b7b8 && ptr==Call(0x922960));
        bptest::ReleaseType(indexType);
        bptest::ReleaseType(ptr);
    }
    static void Finish() {
        Call(0x10b6bd0);
        Call(0x10b6ae0);
        bases::Finish();
        strategy::Finish();
        condition32::FinishTasks();
    }
    void Pointer(U value) {
        U idx=Call(Slot(ptr,6),{0,ptr});
        Require(idx==ptr+0x64 && idx==Call(Slot(ptr,7),{0,ptr}));
        U slot=0,ref[2]{},src[]{P(&value),ptr},info[]{value,bases::type,0,0,1};
        Require(Call(0x925090,{P(&value),0,0,0,P(ref)})==P(ref));
        Require(ref[0]==src[0] && ref[1]==src[1]);
        Require(Call(0x925c80,{},{P(src)})==P(&value));
        Call(Slot(idx,3),{0,idx},{P(&slot),P(info)});
        Require(slot==value && Call(Slot(idx,1),{0,idx},{P(&slot)})==U(value!=0));
        Call(Slot(idx,0),{0,idx},{P(ref),P(&slot),0});
        Require(ref[0]==value && ref[1]==bases::type);
        stats32::Text label{};
        Call(Slot(ptr,4),{0,ptr},{P(&label),P(src)});
        Lexical(label.c_str(),value!=0);
        Call(0x9229e0,{0,0,0,0,P(&label)});
        Require(!label.size && label.capacity==15 && !label.small[0]);
        Call(Word(ptr+0x54),{},{P(ref),P(&slot)});
        Require(ref[0]==P(&slot) && ref[1]==ptr && slot==value);
        slot=0;
        Call(Word(ptr+0x58),{},{P(ref),P(&slot),P(src)});
        Require(ref[0]==P(&slot) && ref[1]==ptr && slot==value);
        Call(Word(ptr+0x48),{},{P(ref)});
        Require(ref[0] && ref[1]==ptr);
        Call(Word(ptr+0x50),{},{ref[0]});
        Call(Word(ptr+0x4c),{},{P(ref),P(src)});
        Require(ref[0] && ref[1]==ptr && Word(ref[0])==value);
        Call(Word(ptr+0x50),{},{ref[0]});
    }
    void Put(const std::string& key,U p) {
        stats32::Text text{};
        stats32::Init(text,"");
        squad32::Text(P(&text),key);
        Word(Call(0x972590,{0,P(&text)},{index.Address()}))=p;
        stats32::Take(text);
    }
    void Write(FILE* f,U i) {
        Pointer(i%2 ? first : 0);
        Writer a(f);
        cmdlist32::Bind(a,false,first,bases::type);
        cmdlist32::Bind(a,false,second,bases::type);
        auto data=Entries(i,first,second,false);
        for (auto& pair:data) Put(pair.first,pair.second);
        index.Check(data);
        if (!data.empty()) {
            U head=index.words[1],root=Word(head+4);
            Require(Call(0x9246d0,{root})==Word(head));
            Require(Call(0x924b00,{root})==Word(head+8));
        }
        a.Write(indexType,index.words);
        Call(Slot(P(&a),8),{0,P(&a)},{6});
        U values[]{first,second,0,first,second,0};
        for (U j=0;j<6;++j) {
            auto name=DuplicateKey(j);
            reftest::Text text;
            text.assign(name.data(),name.size());
            Call(Slot(P(&a),2),{0,P(&a)},{P(&text)});
            U ref[]{values[j],bases::type};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,0});
        }
    }
    void Read(FILE* f,U i) {
        Reader a(f);
        cmdlist32::Bind(a,true,first,bases::type);
        cmdlist32::Bind(a,true,second,bases::type);
        Put("obsolete",second);
        a.Read(indexType,index.words);
        index.Check(Entries(i,first,second,false));
        Call(0x9225a0,{},{P(&a),index.Address(),1,0});
        index.Check(Entries(i,first,second,true));
    }
};
} // namespace baseindex
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<baseindex::Original>(argc>1?std::atoi(argv[1]):512,"baseindex32.tmp");
}
