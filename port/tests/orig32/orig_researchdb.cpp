#include "research_db.h"
#include "../researchdb_fixture.h"

namespace researchdb {
using bvser32::Word;
using research32::World;
static script32::State* vm;
static U commandType;

struct Observer {
    U* vt;
    research32::Ring link;
    U index;
    static void __thiscall Receive(Observer* self,U event) {
        Show(self->index);Show(event);
        if (self->index==1) self->link.Unsubscribe();
    }
};
void Signal(U c) {
    U vt[]{P(reinterpret_cast<void*>(Observer::Receive))};
    Observer observers[]{{vt,{},0},{vt,{},1},{vt,{},2}};
    auto& event=*reinterpret_cast<research32::Ring*>(c+0x34);
    for (auto& observer:observers) observer.link.Subscribe(event);
    for (int i=0;i<2;++i) Call(0x8b7ac0,{c});
}

struct Original : World {
    research32::List lists[2];
    U ids[maxEntries]{};
    Original() : World(*vm) {}
    ~Original() {
        for (auto& list:lists) if (list.first) Call(0xbbc8a0,{},{list.first});
    }
    void Create(U j,U id,U army,U tech,U boost,U type) {
        U c=World::Create(id,army,tech,boost,type);
        Check(c && Word(c+0x3c)==sim && Word(c+0x20));
        bptest::CheckObject(c,commandType);
        U key=0;
        Call(0x8b7350,{P(&key),c});
        ids[j]=key;
        Check(Find(key)==c && Call(0x8b7340,{c})==type);
        Show(key);
        if (!j) Signal(c);
    }
    void Attach(U j,U army,int index) {
        Call(0x8b7900,{0,U(index),P(lists+army)},{Find(ids[j]),entries[army]});
    }
    void Change(U j,U x) {
        auto p=Find(ids[j]);
        Word(p+0x54)=x;
        *reinterpret_cast<unsigned char*>(p+0x5d)=1;
    }
    void Detach(U j,U army) { Call(0x8b79c0,{Find(ids[j]),P(lists+army)}); }
    void Blank() {
        U blank[24]{},c=P(blank);
        Check(Call(0x8b75c0,{},{c})==c);
        bptest::CheckObject(c,commandType);
        for (U offset:{0x40,0x4c,0x50,0x54,0x58}) Show(Word(c+offset));
        Show(Word(c+0x5c)&65535);
        // Supply the archive-owned identity before running the destructor.
        U entry[]{0x40000000,c},inserted[2]{};
        Word(c+0x40)=entry[0];
        Word(c+0x3c)=sim;
        Call(0x8bcba0,{db+4},{P(inserted),P(entry)});
        Check(Find(entry[0])==c);
        Call(0x8b7840,{},{c});
        Check(!Find(entry[0]));
    }
    void Drain() {
        for (auto& list:lists)
            while (list.Size()) Call(0x8b79c0,{list.Get(0),P(&list)});
    }
    void Cancel(U id) { Call(0x8bc4e0,{},{db,id}); }
    void Status() {
        Show(taskcounts32::Count(0x8b8960));
        for (auto& list:lists) {
            Check(Call(0x8b7f80,{0,P(&list)})==list.Size());
            Check(Call(0x8b8570,{0,bvser32::Lookup(0x155fbd8)+100},{P(&list)})==list.Size());
            Show(list.Size());Show((list.cap-list.first)/8);
            for (U i=0;i<list.Size();++i) {
                U c=list.Get(i);
                Check(Call(0x8b83a0,{},{list.first+8*i})==1);
                Show(Word(c+0x40));Show(Word(c+0x58)==entries[0]);Show(Word(c+0x5c)&65535);
            }
        }
    }
    void Update(bool force,bool show=true) {
        research32::Frame frame;
        Advance(frame,force);
        if (!show) return;
        Show(Word(db+12));
        for (U offset:{0xe4,0xf4,0x104,0x114}) {
            auto vector=frame.Obj()+offset;
            auto start=Word(vector+4),end=Word(vector+8);
            Show((end-start)/4);Show((Word(vector+12)-start)/4);
            for (;start!=end;start+=4) Show(Word(start));
        }
    }
    void End() {
        U counter=0;
        Check(Call(0x8b7f20,{},{P(&counter)})==P(&counter));
        Show(taskcounts32::Count(0x8b8960));
        Call(0x8b7f40);
        // Exercise the standalone map teardown on borrowed values. The
        // database itself is drained before its normal destructor runs.
        U head=Call(0x8bd840);
        Word(head)=Word(head+4)=Word(head+8)=head;
        *reinterpret_cast<unsigned char*>(head+21)=1;
        U map[]{0,head,0};
        for (U j=0;j<9;++j) {
            U entry[]{ids[j%3],j?P(map):0},result[2]{};
            Call(0x8bcba0,{P(map)},{P(result),P(entry)});
            Show(result[1]&255);
        }
        Show(map[2]);
        Call(0x8bc1f0,{P(map)});
        Check(!map[1] && !map[2]);
        U digest[4]{};
        Digest(digest);
        for (U w:digest) Show(w);
        Show(vm->Top());
        Check(!taskcounts32::Count(0x8b8960));
    }
};
} // namespace researchdb
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    research32::Prepare();
    bptest::Describe(0x155fb10,4);
    bptest::Describe(0x155fb98,8);
    researchdb::commandType=bptest::Describe(0x155fb3c,0x60);
    unsigned weak=bptest::Describe(0x155fb60,8);
    researchdb::Check(Call(0x8b8390,{0,weak})==weak+100);
    researchdb::Check(Call(0x8b7f60)==researchdb::commandType);
    bptest::Describe(0x155fbd8,16);
    researchdb::Check(Call(0x8b72e0)==researchdb::commandType);
    int status;
    {
        script32::State state;
        researchdb::vm=&state;
        status=researchdb::Cases<researchdb::Original>(argc>1 ? std::atoi(argv[1]):256);
    }
    for (unsigned id:{0x155fb98,0x155fb60,0x155fbd8})
        bptest::ReleaseType(bvser32::Lookup(id));
    bptest::ReleaseType(researchdb::commandType);
    unsigned scratch[30]{};
    Call(0x41f430,{},{P(scratch)});
    scratch[0]=bvser32::Word(0x18e66f8);
    Call(0x8b73e0,{0,P(scratch)},{0});
    for (unsigned f:{0x10b3620,0x10b3680,0x10b36e0,0x10b34d0,0x10b34a0,0x10b3490}) Call(f);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return status;
}
