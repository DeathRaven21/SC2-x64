#include "command_list.h"

namespace cmdlist {
using namespace cmdlist32;

struct Original {
    Command slots32[slots];
    Immediate immediate;
    Vector& v=immediate.values;
    U idx=list+0x64;
    static void Init() {
        RegisterList();
        Call(0xb661b0);
        FindList();
        Check(list==bptest::Describe(0x1542558,16));
    }
    static void Finish() { EndList(); }
    void Push(U i) { immediate.Push(i<slots ? P(slots32+i):0); }
    void Reserve(U count) { Call(0x7f72e0,{0,P(&v)},{count}); }
    void Resize(U count) { Call(Slot(idx,2),{0,idx},{P(&v),count}); }
    void CheckList() {
        U count=v.Size();
        Check(Call(Slot(idx,1),{0,idx},{P(&v)})==count);
        bptest::Lexical(list,P(&v));
        for (U i=0;i<count;++i) {
            U ref[2]{};
            Call(Slot(idx,0),{0,idx},{P(ref),P(&v),i});
            Check(ref[0]==v.begin+i*8 && ref[1]==weak);
            auto p=v.At(i);
            Show(p ? (p-P(slots32))/sizeof(Command):slots);
        }
        for (auto& cmd:slots32) {
            std::putchar('/');
            for (U p=cmd.head;p;p=Word(p+4)) {
                Check(p>=v.begin && p<v.end);
                Show((p-v.begin)/8);
            }
        }
    }
    void Save(FILE* f) {
        Writer w(f);
        for (auto& c:slots32) Bind(w,false,P(&c),command);
        w.Write(list,&v);
    }
    void Load(FILE* f) {
        Reader r(f);
        for (auto& c:slots32) Bind(r,true,P(&c),command);
        r.Read(list,&v);
    }
};
} // namespace cmdlist

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdlist::Cases<cmdlist::Original>(argc>1?std::atoi(argv[1]):256,"cmdlist32.tmp");
}
