#include "research_db.h"
#include "../researchdb_fixture.h"

#include "../researcharchive_fixture.h"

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
    void InspectList(U target) {
        research32::List links;
        U type=bvser32::Lookup(0x155fbd8),weak=bvser32::Lookup(0x155fb60);
        Call(0x8b7900,{0,0,P(&links)},{target,entries[0]});
        for (U n:{4u,1u,3u,7u,8u,6u,8u,2u,2u,1u,0u}) {
            if (n%2) Call(0x8b8a30,{0,n,P(&links)});
            else Call(0x8b8580,{0,type+100},{P(&links),n});
            Check(links.Size()==n);
            bptest::Lexical(type,P(&links));
            Show((links.cap-links.first)/8);
            for (U i=0;i<n;++i) {
                U link=links.first+8*i,slot[2]{},ref[2]{};
                U want=i?0:target;
                Call(0x8b85b0,{0,type+100},{P(slot),P(&links),i});
                Check(slot[0]==link && slot[1]==weak);
                Call(0x8ba010,{link,0,0,0,P(ref)});
                Check(ref[0]==link && ref[1]==weak);
                Call(0x8b83d0,{0,weak+100},{P(ref),link,i});
                Check(ref[0]==want && ref[1]==commandType);
                reftest::Text result{};
                Call(0x8b8200,{0,weak},{P(&result),P(slot)});
                researcharchive::CheckText(std::string(reftest::Data(result),result.size),want);
                Call(0x4034a0,{0,P(&result)});
                Show(Call(0x8b83a0,{0,weak+100},{link}));
            }
        }
        Check(!Word(target+4));
        Call(0x8b7900,{0,0,P(&links)},{target,entries[0]});
        Call(0x8b8580,{0,type+100},{P(&links),5});
        Call(0x8b9a20,{0,P(&links)},{16});
        Check(links.cap-links.first==16*8);
        Call(0x8b8a70,{},{P(&links),links.first+8,2,links.first});
        Call(0x8b8a70,{},{P(&links),links.first+48,4,links.first});
        for (U i=0;i<links.Size();++i) Show(links.Get(i)==target);
        Call(0x8b8580,{0,type+100},{P(&links),0});
        Check(!Word(target+4));
        if (links.first) Call(0xbbc8a0,{},{links.first});
        Call(0x8b9f40,{target+0x40,sim});
    }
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
        InspectList(c);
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
    void Inserts(U insert,U size,U swap) {
        U values[4]{},other[4]{};
        for (U i=0;i<17;++i) {
            U key=ids[1]+i*0x13af82cdu;
            auto pos=i%4==0 ? i : key%(i+1);
            U words[]{key,key^0x71ef42u,i%2,key>>7};
            U value=i && i%3==1 ? values[1]+size*(key%i):P(words);
            if (size==4) Call(insert,{0,P(values)},{values[1]+pos*size,value});
            else Call(insert,{},{P(values),values[1]+pos*size,value});
            Check(values[2]-values[1]==(i+1)*size);
        }
        Call(swap,{P(values),0,P(other)});
        Check(!values[1] && other[1]);
        Show((other[2]-other[1])/4);Show((other[3]-other[1])/4);
        for (U p=other[1];p!=other[2];p+=4) Show(Word(p));
        Call(0xbbc8a0,{},{other[1]});
    }
    void End() {
        Inserts(0x8b92f0,12,0x8ba210);
        Inserts(0x8b9560,16,0x8ba530);
        Inserts(0x8b9790,4,0x8ba210);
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
